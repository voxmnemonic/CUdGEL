/* The SDK's Bluetooth MIDI calls as fm1.h describes them, with FM-1s and others
 * in the room. It shows the logic, not the radio. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "fm1.h"
static uint32_t host_ms;
static struct {
    struct fm1_ble_status s; uint32_t until; int to;      /* the state after `until` */
    int asleep, full, silent;                             /* nobody in the room; busy calls to come; the sister says nothing */
    int scans, connects, at;                              /* at: who we are connected to */
    uint32_t out[65536]; int outs;
} air = { .at = -1 };
static const char *const room[] = { "ROLI Lightpad", "FM-1_BLE", "FM-1_BLE" };   /* a stranger, another FM-1, IKLwA */
static uint8_t bl_heard;                                  /* the answer on its way */
static void air_go(int now, int then, unsigned ms) { air.s.state = (uint8_t)now; air.to = then; air.until = host_ms + ms; }
static void air_tick(void)
{
    if (air.until && (int32_t)(host_ms - air.until) >= 0) {
        air.until = 0;
        if (air.s.state == FM1_BLE_SCANNING) air.s.count = air.asleep ? 0 : 3;
        air.s.state = (uint8_t)air.to;
    }
}
int fm1_ble_set_role(enum fm1_ble_role r)
{
    if (air.full) { --air.full; return -2; }
    air.s.role = (uint8_t)r; air.s.count = 0; air.at = -1; air.until = 0;
    air.s.state = r == FM1_BLE_CENTRAL ? FM1_BLE_IDLE : FM1_BLE_ADVERTISING; return 0;
}
int fm1_ble_scan(void) { if (air.s.state != FM1_BLE_IDLE) return -3; ++air.scans; air.s.count = 0; air_go(FM1_BLE_SCANNING, FM1_BLE_IDLE, 900); return 0; }
int fm1_ble_connect(unsigned i) { if (i >= air.s.count) return -1; ++air.connects; air.at = (int)i; air_go(FM1_BLE_CONNECTING, FM1_BLE_READY, 400); return 0; }
int fm1_ble_disconnect(void) { air.at = -1; air_go(FM1_BLE_DISCONNECTING, FM1_BLE_IDLE, 50); return 0; }
void fm1_ble_get_status(struct fm1_ble_status *s) { *s = air.s; }
int fm1_ble_get_device(unsigned i, struct fm1_ble_device *d) { if (i >= air.s.count) return -1; memset(d, 0, sizeof *d); strcpy(d->name, room[i]); return 0; }
int fm1_midi_send_port(unsigned port, const uint8_t *m, size_t n)
{
    if (port != FM1_MIDI_BLE || air.s.state != FM1_BLE_READY) return -1;
    if (air.full) { --air.full; return -2; }
    if (m[0] == 0xb9 && m[1] == 107) { if (air.at == 2 && !air.silent) bl_heard = 1; return 0; }
    uint32_t e = (uint32_t)m[0] >> 4 | (uint32_t)m[0] << 8; if (n > 1) e |= (uint32_t)m[1] << 16; if (n > 2) e |= (uint32_t)m[2] << 24;
    if (air.outs < 65536) air.out[air.outs++] = e;
    return 0;
}
