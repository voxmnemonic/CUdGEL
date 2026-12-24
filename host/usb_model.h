/* A model of USB0 as a host with one device on the cable, for the host tests:
 * what firmware/fm1_usb_host.h sees through its register calls. The device
 * checks that it is spoken to in order (reset, address, configuration). It
 * models the documented behaviour, not the chip: only two FM-1s prove that. */
#ifndef USB_MODEL_H
#define USB_MODEL_H
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static uint32_t host_ms;
static struct {
    int plugged, attached, deaf;             /* deaf: bus resets it does not answer */
    int nak, stall, err;                     /* OUT packets: NAK for so many polls, stall, no answer */
    const uint8_t *cfg; int cfg_len, mps0;
    int resets, addr, configured, alt;       /* the device */
    int faddr, index, power, devctl, frozen; /* the controller; frozen: no frames go out */
    int csr0, count0, stage, at, len; const uint8_t *data; uint8_t setup[8];
    int txcsr, txtype, pending, bad;
    uint32_t out[65536]; int outs, packets;  /* the events the device took */
} usbm;

static const uint8_t usbm_dev[8] = { 18, 1, 0, 2, 0, 0, 0, 64 };
/* audio control, MIDI streaming with OUT 3 and IN 3, both bulk 64: the FM-1's shape */
static const uint8_t usbm_midi[] = {
    9, 2, 41, 0, 2, 1, 0, 0x80, 50,
    9, 4, 0, 0, 0, 1, 1, 0, 0,
    9, 4, 1, 0, 2, 1, 3, 0, 0,
    7, 5, 0x03, 2, 64, 0, 0,
    7, 5, 0x83, 2, 64, 0, 0 };
static const uint8_t usbm_alt[] = {          /* on alternate setting 1, an interrupt endpoint of 16 */
    9, 2, 43, 0, 1, 1, 0, 0x80, 50,
    9, 4, 2, 0, 0, 1, 3, 0, 0,
    9, 4, 2, 1, 1, 1, 3, 0, 0,
    9, 5, 0x02, 3, 16, 0, 1, 0, 0,
    7, 5, 0x82, 3, 16, 0, 1 };
static const uint8_t usbm_stick[] = { 9, 2, 25, 0, 1, 1, 0, 0x80, 50, 9, 4, 0, 0, 1, 8, 6, 0x50, 0, 7, 5, 0x01, 2, 64, 0, 0 };

static uint32_t uh_line(void) { return usbm.attached && usbm.plugged ? 2u : 0u; }
static void uh_off(void) { usbm.attached = 0; usbm.devctl = 0; }
static void uh_attach(void) { usbm.attached = 1; }
static void usbm_plug(const uint8_t *cfg, int len)
{ usbm.plugged = 1; usbm.cfg = cfg; usbm.cfg_len = len; usbm.mps0 = 64; usbm.addr = -1; usbm.configured = usbm.alt = 0; usbm.resets = 0; }

static uint32_t uh_ep0[16], uh_tx[16];
static void uh_ep0_send(void) { memcpy(usbm.setup, uh_ep0, 8); }
static uint32_t usbm_tx_n;
static void uh_tx_send(uint32_t n) { usbm_tx_n = n; }
static void uh_ssync(void) {}

static int usbm_hears(void) { return usbm.plugged && usbm.resets > usbm.deaf && usbm.faddr == usbm.addr; }
static void usbm_setup(void)
{
    const uint8_t *s = usbm.setup; int len = s[6] | s[7] << 8;
    usbm.data = 0; usbm.len = usbm.at = 0;
    if (!usbm_hears()) { usbm.csr0 = 0x10; return; }
    if (s[0] == 0x80 && s[1] == 6 && s[3] == 1) { usbm.data = usbm_dev; usbm.len = 8; }
    else if (s[0] == 0x80 && s[1] == 6 && s[3] == 2) { usbm.data = usbm.cfg; usbm.len = usbm.cfg_len; }
    else if (s[0] == 0 && s[1] == 5) ;
    else if (s[0] == 0 && s[1] == 9 && usbm.addr > 0) usbm.configured = s[2];
    else if (s[0] == 1 && s[1] == 11 && usbm.configured) usbm.alt = s[2];
    else { usbm.csr0 = 4; return; }
    if (usbm.len > len) usbm.len = len;
    usbm.csr0 = 0;
}
static void sie_wr(uint32_t r, uint32_t v)
{
    if (!usbm.attached) return;
    if (r == 0) usbm.faddr = (int)v;
    else if (r == 14) usbm.index = (int)v;
    else if (r == 15) usbm.devctl = (int)v;
    else if (r == 1) {
        if (usbm.power & 8 && !(v & 8) && usbm.plugged) { ++usbm.resets; usbm.addr = 0; usbm.configured = usbm.alt = 0; }
        usbm.power = (int)v;
    } else if (r == 17 && usbm.index == 0) {
        if (v == 0x0a) usbm_setup();
        else if (v == 0x20) {                              /* a data packet */
            int n = usbm.len - usbm.at; if (n > usbm.mps0) n = usbm.mps0;
            memset(uh_ep0, 0xee, sizeof uh_ep0);
            if (n > 0) memcpy(uh_ep0, usbm.data + usbm.at, (size_t)n);
            usbm.at += n; usbm.count0 = n; usbm.csr0 = 1;
        } else if (v == 0x60) {                            /* status of a request without data */
            usbm.csr0 = 1; usbm.count0 = 0;
            if (usbm.setup[1] == 5) usbm.addr = usbm.setup[2];
        } else if (v == 0x42) usbm.csr0 = 0;
        else usbm.csr0 = 0;
    } else if (r == 17) {
        if (v & 0x48) { usbm.txcsr = 0; usbm.pending = 0; }
        if (v & 1) { usbm.pending = 1; usbm.txcsr = 1; }
    } else if (r == 24) usbm.txtype = (int)v;
}
static uint32_t sie_rd(uint32_t r)
{
    if (!usbm.attached) return 0;
    if (r == 12) return usbm.frozen ? 7u : host_ms & 0xffu;
    if (r == 22) return (uint32_t)usbm.count0;
    if (r == 17 && usbm.index == 0) return (uint32_t)usbm.csr0;
    if (r == 17 && usbm.pending) {
        if (!usbm.plugged || usbm.stall) return usbm.stall ? 0x20 : 1;
        if (usbm.err) { --usbm.err; return 4; }
        if (usbm.nak) { --usbm.nak; return 1; }
        usbm.pending = 0; usbm.txcsr = 0;
        if (!usbm.configured || (usbm.txtype & 15) == 0 || usbm_tx_n % 4u || !usbm_tx_n) usbm.bad = 1;
        for (unsigned i = 0; i < usbm_tx_n / 4u && usbm.outs < 65536; ++i) usbm.out[usbm.outs++] = uh_tx[i];
        ++usbm.packets;
    }
    return (uint32_t)usbm.txcsr;
}
#endif
