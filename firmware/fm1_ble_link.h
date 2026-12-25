/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * The link over Bluetooth MIDI: this FM-1 looks for the other one, connects
 * and sends what vs_link queues. All of it in the control loop, through the
 * SDK's calls, so the audio interrupt does nothing for it.
 *
 * Every FM-1 has the same Bluetooth name, so each one found is asked who it
 * is (CC 107 on channel 10). IKLwA answers with CC 108; the others are let go. */
#ifndef FM1_BLE_LINK_H
#define FM1_BLE_LINK_H

static struct { uint8_t want, on, run, seen, next; uint32_t at, asked; } bl;
static volatile uint8_t bl_sister;                      /* the answer came (MIDI task) */

/* the queue out: USB-MIDI event packets, sent as plain messages */
static void bl_send(void)
{
    uint32_t e;
    while (vs_link_peek(&e, 1)) {
        const uint8_t m[3] = { (uint8_t)(e >> 8), (uint8_t)(e >> 16), (uint8_t)(e >> 24) };
        int r = fm1_midi_send_port(FM1_MIDI_BLE, m, m[0] >= 0xf8 ? 1u : (m[0] & 0xe0u) == 0xc0u ? 2u : 3u);
        if (r == -2) return;                            /* full: the rest next time round */
        vs_link_done(1);
    }
}
static void bl_task(uint32_t now)
{
    if (bl.want != bl.on) {
        if (bl.run) { bl.run = 0; vs_link(0); }
        if (fm1_ble_set_role(bl.want ? FM1_BLE_CENTRAL : FM1_BLE_PERIPHERAL)) return;   /* busy: again next time */
        bl.on = bl.want; bl.seen = bl.next = 0; bl.at = now;
        return;
    }
    if (!bl.on) return;
    if (bl.run) bl_send();
    if (now - bl.at < 20u) return;
    bl.at = now;
    struct fm1_ble_status s;
    fm1_ble_get_status(&s);
    if (s.state != FM1_BLE_READY) {
        if (bl.run) { bl.run = 0; vs_link(0); bl.next = 0; }
        bl.seen = 0;
        if (s.pending || (s.state != FM1_BLE_IDLE && s.state != FM1_BLE_SCANNING)) return;
        /* FM-1s only: nobody else's keyboard */
        struct fm1_ble_device d;
        while (bl.next < s.count) {
            if (fm1_ble_get_device(bl.next, &d) || d.name[0] != 'F' || d.name[1] != 'M') { ++bl.next; continue; }
            if (!fm1_ble_connect(bl.next)) ++bl.next;
            return;
        }
        if (s.state == FM1_BLE_IDLE && !fm1_ble_scan()) bl.next = 0;
        return;
    }
    if (bl.run) return;
    if (!bl.seen) { bl.seen = 1; bl_sister = 0; bl.asked = now; }
    if (bl_sister) { vs_link(1); bl.run = 1; return; }
    if (now - bl.asked > 500u) {
        bl.asked = now;
        if (++bl.seen > 6u) { (void)fm1_ble_disconnect(); return; }      /* three seconds and no answer: not her */
        static const uint8_t who[3] = { 0xb9, 107, 1 };
        (void)fm1_midi_send_port(FM1_MIDI_BLE, who, 3);
    }
}
#endif
