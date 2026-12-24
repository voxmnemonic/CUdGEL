/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Adrien Tibi (Recursive Field Instruments)
 * Copyright (C) 2026 Kerem Kilic (Ellic Studio)
 * Changes for CUdGEL Copyright (C) 2026 Vox (VoXTECH)
 *
 * USB0 as a host for one USB-MIDI device: output only, no hub. Cut down from
 * felucca-bsp (https://github.com/hugelton/felucca-bsp, commit c29b169):
 * chip/fm1_usb.h, chip/usb_host.c, chip/usb_host_desc.h. Its register
 * sequences follow the public JieLi AC79 SDK. See LICENSING.md.
 *
 * The FM1 SDK starts USB0 as a device at boot and serves it from its own
 * interrupt (usb0_g_isr). uh_host_up() turns the controller off, which also
 * clears the enables of that interrupt (CON0 bits 10 and 11), and starts it
 * again as a host without them: from then on nothing in the SDK touches it.
 * The SDK has no call to set the device up again, so going back to a computer
 * takes a restart. Every boot is a device.
 *
 *   uh_task()   control loop: the switch, finding the device (EP0, blocking)
 *   uh_poll()   audio interrupt, once a block: sends the queued events. RAM only.
 * Between them uh.run says who owns the controller.
 *
 * The port gives no 5 V. A device that is on by its own battery needs none. */
#ifndef FM1_USB_HOST_H
#define FM1_USB_HOST_H

enum { S_FADDR = 0, S_POWER = 1, S_INTRTX1E = 7, S_INTRUSBE = 11, S_FRAME1 = 12, S_INDEX = 14, S_DEVCTL = 15,
       S_TXMAXP = 16, S_CSR0 = 17, S_TXCSR1 = 17, S_TXCSR2 = 18, S_COUNT0 = 22, S_TXTYPE = 24, S_TXINTERVAL = 25 };

/* ---- the controller: every register access (the host test has a model instead) ---- */
#ifndef FM1_HOST_TEST
static uint32_t uh_ep0[16] __attribute__((aligned(4))), uh_tx[16] __attribute__((aligned(4)));
#define UH_REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define UH_CON0 UH_REG(0x11800u)
#define UH_CON1 UH_REG(0x11804u)
#define UH_IO   UH_REG(0x51000u)
#define uh_csync() __asm__ volatile("csync" ::: "memory")
#define uh_ssync() __asm__ volatile("ssync" ::: "memory")
/* the SIE's registers, a byte at a time; out of line: back-to-back accesses need the spacing */
static FM1_AUDIO_CODE uint32_t sie(uint32_t con1)
{
    if (!(UH_CON0 & 4u)) return 0;
    UH_CON1 = con1;
    uh_csync();
    for (uint32_t n = 20000; n; --n) { uint32_t v = UH_CON1; if (v & 0x8000u) return v & 0xffu; }
    return 0;
}
#define sie_wr(r, v) ((void)sie((uint32_t)(r) << 8 | (v)))
#define sie_rd(r)    sie((uint32_t)(r) << 8 | 0x4000u)
#define uh_line()    (UH_CON0 >> 16 & 3u)       /* D+ / D-: a device pulls one up */
#define uh_off()     (UH_CON0 = 0, UH_IO = 0x0cu)
static void uh_attach(void)
{
    UH_REG(0x10010u) &= ~3u;                    /* USB clock: PLL48M */
    UH_REG(0x11818u) = (uint32_t)(uintptr_t)uh_ep0;
    for (uint32_t a = 0x11820u; a <= 0x11830u; a += 8u) UH_REG(a) = (uint32_t)(uintptr_t)uh_ep0;
    UH_REG(0x1183cu) = (uint32_t)(uintptr_t)uh_ep0;
    UH_CON0 = 0; UH_CON1 = 0;
    UH_IO = 0x630u;                             /* D+ and D-: digital inputs, pulled down */
    UH_CON0 = 0x25u;                            /* PHY on, out of reset, VBUS valid; no interrupts */
}
#define uh_ep0_send() do { uh_csync(); UH_REG(0x11808u) = 8u; } while (0)
#define uh_tx_send(n) do { uh_csync(); UH_REG(0x1181cu) = (uint32_t)(uintptr_t)uh_tx; UH_REG(0x1180cu) = (n); } while (0)
#endif

static struct {
    uint8_t want, on, seen, idle, tried;        /* control loop */
    volatile uint8_t run, fault;                /* run: uh_poll owns the controller */
    uint8_t miss, errors, sent, max;            /* uh_poll */
    uint16_t wait;
    uint32_t at;
} uh;

/* ---- finding the device (control loop) ---- */
/* CSR0 until bit 0 is set (get) or bit 1 is clear; < 0: stall, no answer, timeout */
static int uh_csr0(int get)
{
    uint32_t t = fm1_millis();
    for (;;) {
        uint32_t v = sie_rd(S_CSR0), d = fm1_millis() - t;
        if (v & 0x14u) { sie_wr(S_CSR0, 0); return -1; }
        if (get ? v & 1u : !(v & 2u)) return 0;
        if (d > 500u) return -1;
        if (d > 2u) fm1_device_delay(1);
    }
}
/* One control transfer: SETUP, the data stage if it reads any, the status stage. Bytes read, or < 0. */
static int uh_ctl(uint32_t addr, uint32_t req, uint32_t idx, uint32_t len, uint8_t *out, uint32_t mps)
{
    uint32_t got = 0, n;
    sie_wr(S_FADDR, addr);
    sie_wr(S_INDEX, 0);
    uh_ep0[0] = req; uh_ep0[1] = idx | len << 16;       /* req: type, request, value */
    uh_ep0_send();
    sie_wr(S_CSR0, 0x0au);                              /* SetupPkt | TxPktRdy */
    if (uh_csr0(0)) return -1;
    if (!len) {
        sie_wr(S_CSR0, 0x60u);                          /* status: an empty IN */
        if (uh_csr0(1)) return -1;
        sie_wr(S_CSR0, 0);
        return 0;
    }
    do {
        sie_wr(S_CSR0, 0x20u);                          /* ReqPkt */
        if (uh_csr0(1)) return -1;
        n = sie_rd(S_COUNT0);
        uh_ssync();
        for (uint32_t i = 0; i < n && i < 64u && got < len; ++i) out[got++] = ((uint8_t *)uh_ep0)[i];
        sie_wr(S_CSR0, 0);
    } while (n >= mps && got < len);
    sie_wr(S_CSR0, 0x42u);                              /* status: an empty OUT */
    return uh_csr0(0) ? -1 : (int)got;
}
#define UH_REQ(type, rq, val) ((uint32_t)(type) | (uint32_t)(rq) << 8 | (uint32_t)(val) << 16)
#define UH_CFG_BYTES 1024u

/* The device just reset: address it, find the OUT endpoint of its MIDI streaming interface, start it.
 * 1: running, 0: it has none, -1: it did not answer (try again). */
static int uh_probe(uint8_t *d)
{
    int r = uh_ctl(0, UH_REQ(0x80, 6, 0x100), 0, 8, d, 8);
    if (r < 8) return -1;
    uint32_t mps = d[7], len, cfg = 0, iface = 0, midi = 0;
    if (mps < 8u) mps = 8u;
    if (uh_ctl(0, UH_REQ(0, 5, 1), 0, 0, 0, mps) < 0) return -1;    /* SET_ADDRESS 1 */
    fm1_device_delay(10);
    if (uh_ctl(1, UH_REQ(0x80, 6, 0x200), 0, 9, d, mps) < 9) return -1;
    len = d[2] | (uint32_t)d[3] << 8;
    if (len > UH_CFG_BYTES) len = UH_CFG_BYTES;
    r = uh_ctl(1, UH_REQ(0x80, 6, 0x200), 0, len, d, mps);
    if (r < 9) return -1;
    cfg = d[5];
    for (const uint8_t *p = d, *e = d + r; e - p >= 2 && p[0] >= 2 && p[0] <= e - p; p += p[0]) {
        if (p[1] == 4 && p[0] >= 9) {                   /* interface */
            iface = p[2] | (uint32_t)p[3] << 8;         /* number, alternate setting */
            midi = p[5] == 1 && p[6] == 3 && !p[7];
        } else if (p[1] == 5 && p[0] >= 7 && midi && !(p[2] & 0x80) && (p[3] & 2)) {   /* bulk or interrupt OUT */
            uint32_t max = p[4] | (uint32_t)p[5] << 8;
            uint32_t intr = p[3] & 1u;
            if (max < 4u) continue;
            if (uh_ctl(1, UH_REQ(0, 9, cfg), 0, 0, 0, mps) < 0) return -1;             /* SET_CONFIGURATION */
            if (iface >> 8 && uh_ctl(1, UH_REQ(1, 11, iface >> 8), iface & 0xffu, 0, 0, mps) < 0) return -1;
            sie_wr(S_FADDR, 1);
            sie_wr(S_INDEX, 1);
            sie_wr(S_TXMAXP, 0xffu);                    /* USB0's DMA maximum */
            sie_wr(S_TXCSR1, 0x48u);                    /* toggle and FIFO cleared */
            sie_wr(S_TXCSR2, 0x20u);                    /* transmit */
            sie_wr(S_TXTYPE, (2u + intr) << 4 | (p[2] & 15u));
            sie_wr(S_TXINTERVAL, intr ? p[6] : 0u);
            uh.max = (uint8_t)(max > 64u ? 16u : max / 4u);
            uh.sent = uh.errors = uh.miss = 0;
            return 1;
        }
    }
    return 0;
}

static void uh_host_up(void)
{
    uh_off();
    fm1_device_delay(25);
    uh_attach();
    fm1_device_delay(25);
    for (uint32_t r = S_INTRTX1E; r <= S_INTRUSBE; ++r) sie_wr(r, 0);
#ifndef FM1_HOST_TEST
    UH_CON0 &= ~(0x1fu << 19);                          /* endpoint DMA on */
#endif
    sie_wr(S_DEVCTL, 3u);                               /* session, host */
    uh.seen = uh.idle = uh.tried = 0;
}

/* Control loop. buf: UH_CFG_BYTES to read descriptors into. */
static void uh_task(uint32_t now, uint8_t *buf)
{
    if (uh.want != uh.on || uh.fault) {
        uh.run = 0; uh.fault = 0;
        vs_link(0);
        uh.on = uh.want;
        if (uh.on) uh_host_up(); else uh_off();
        return;
    }
    if (!uh.on || uh.run || now - uh.at < 20u) return;
    uh.at = now;
    if (!uh_line()) {                                   /* five in a row: a packet's end looks like this too */
        uh.seen = 0;
        if (uh.idle < 5u) ++uh.idle; else uh.tried = 0;
        return;
    }
    uh.idle = 0;
    if (uh.tried || ++uh.seen < 5u) return;             /* no MIDI on it: wait for the unplug */
    uh.seen = 0;
    int ok = -1;
    /* reset for 50 ms, then 100, 200, 400 ms to recover; no frames going out: reset again */
    for (unsigned t = 0; t < 3u && ok < 0; ++t) {
        sie_wr(S_POWER, 8u);
        fm1_device_delay(50);
        sie_wr(S_POWER, 0);
        fm1_device_delay(100u << t);
        uint32_t f = sie_rd(S_FRAME1);
        fm1_device_delay(3);
        if (sie_rd(S_FRAME1) != f) ok = uh_probe(buf);
    }
    if (ok > 0) { vs_link(1); uh.run = 1; }
    else uh.tried = 1;
}

/* ---- sending (audio interrupt) ----
 * The events stay queued until the device has taken them. A NAK or an error
 * sends the same packet again; a stall, 16 errors or half a second without an
 * answer, or the cable pulled: the control loop starts over. */
FM1_AUDIO_CODE void uh_poll(void)
{
    if (!uh.run) return;
    if (!uh_line()) { if (++uh.miss >= 8u) goto fail; return; }
    uh.miss = 0;
    if (uh.sent) {
        uint32_t csr = sie_rd(S_TXCSR1);
        if ((csr & 0x20u) || ++uh.wait > 172u) goto fail;
        if (csr & 0x84u) {
            if ((csr & 4u) && ++uh.errors >= 16u) goto fail;
            sie_wr(S_TXCSR1, 1u);
            return;
        }
        if (csr & 3u) return;
        vs_link_done(uh.sent);
        uh.sent = uh.errors = 0;
    }
    unsigned n = vs_link_peek(uh_tx, uh.max);
    if (!n) return;
    uh.sent = (uint8_t)n; uh.wait = 0;
    uh_tx_send(n * 4u);
    sie_wr(S_TXCSR1, 1u);
    return;
fail:
    uh.run = 0; uh.fault = 1;
}
#endif
