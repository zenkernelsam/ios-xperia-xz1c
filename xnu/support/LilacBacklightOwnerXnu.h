/* SPDX-License-Identifier: BSD-2-Clause
 * XNU SweetFramebuffer binding for LilacBacklightOwner + AppleARMBacklight.
 */
#ifndef LILAC_BACKLIGHT_OWNER_XNU_H
#define LILAC_BACKLIGHT_OWNER_XNU_H

#include <IOKit/IOLib.h>
#include <IOKit/IOService.h>
#include "LilacBacklightService.h"
#include "LilacBacklightOwner.h"

extern "C" {
int sweet_spmi_init(void);
int sweet_spmi_read_ppid(unsigned ppid, unsigned addr, uint8_t *out);
int sweet_spmi_write_ppid(unsigned ppid, unsigned addr, uint8_t value);
}

static struct lilac_backlight_owner_state g_lilac_backlight_owner;
static IOService *g_lilac_backlight_service;

static int lilac_xnu_spmi_init(void *) { return sweet_spmi_init(); }
static int lilac_xnu_lane_snapshot(void *, unsigned ppid, struct LilacSpmiLaneSnapshot *out)
{
    return sweet_lilac_wled_lane_snapshot(ppid, out);
}
static int lilac_xnu_spmi_read(void *, unsigned ppid, unsigned addr, uint8_t *out)
{
    return sweet_spmi_read_ppid(ppid, addr, out);
}
static int lilac_xnu_spmi_write(void *, unsigned ppid, unsigned addr, uint8_t value)
{
    return sweet_spmi_write_ppid(ppid, addr, value);
}
static void lilac_xnu_delay_us(void *, uint16_t us) { IODelay(us); }

static void
lilac_backlight_owner_attach(IOService *provider)
{
    if (!provider || g_lilac_backlight_service) {
        return;
    }
    static const struct lilac_backlight_hw_ops ops = {
        lilac_xnu_spmi_init,
        lilac_xnu_lane_snapshot,
        lilac_xnu_spmi_read,
        lilac_xnu_spmi_write,
        lilac_xnu_delay_us,
    };
    struct lilac_backlight_range range = {};
    struct lilac_wled_snapshot snap = {};
    if (!lilac_backlight_owner_prepare(&g_lilac_backlight_owner, &ops, nullptr, &range, &snap)) {
        IOLog("SWEET BACKLIGHT: prepare refused state=%u fault=%u en=%u sinks=%u mod=%u duty0=%u duty1=%u\n",
            (unsigned)snap.state, (unsigned)snap.faults, (unsigned)snap.module_enabled,
            (unsigned)snap.sink_mask, (unsigned)snap.modulator_mask,
            (unsigned)snap.duty[0], (unsigned)snap.duty[1]);
        return;
    }
    uint32_t c_apid = 0, c_ee = 0, c_p = 0, s_apid = 0, s_ee = 0, s_p = 0;
    (void)lilac_backlight_lane_ee0_clean(g_lilac_backlight_owner.ctrl_lane, 0x3d8u, &c_apid, &c_ee, &c_p);
    (void)lilac_backlight_lane_ee0_clean(g_lilac_backlight_owner.sink_lane, 0x3d9u, &s_apid, &s_ee, &s_p);
    uint8_t sync_init = 0xffu;
    const int sync_rc = sweet_spmi_read_ppid(0x3d9u, 0x47u, &sync_init);
    IOLog("SWEET BACKLIGHT: lanes 0x3d8(apid=%u ee=%u poison=%u) 0x3d9(apid=%u ee=%u poison=%u) init_duty=%u sync_init=0x%02x sync_rc=%d ceiling=%u min=%u\n",
        c_apid, c_ee, c_p, s_apid, s_ee, s_p, (unsigned)snap.duty[0],
        (unsigned)sync_init, sync_rc,
        (unsigned)LILAC_BACKLIGHT_VERIFIED_CEILING, (unsigned)LILAC_BACKLIGHT_MIN_DUTY);

    struct lilac_backlight_selftest_report report = {};
    const bool ok = lilac_backlight_owner_selftest(&g_lilac_backlight_owner, range, &report);
    IOLog("SWEET BACKLIGHT: selftest reject zero=%d over=%d accept fade=%d level=%d\n",
        (int)report.reject_zero, (int)report.reject_over,
        (int)report.accept_fade, (int)report.accept_level);
    IOLog("SWEET BACKLIGHT: selftest dim target=%u res=%d duty0=%u duty1=%u fault=%u enabled=%u sinks=%u modulators=%u poison=%u\n",
        (unsigned)report.dim_target, (int)report.dim_result,
        (unsigned)report.dim_snapshot.duty[0], (unsigned)report.dim_snapshot.duty[1],
        (unsigned)report.dim_snapshot.faults, (unsigned)report.dim_snapshot.module_enabled,
        (unsigned)report.dim_snapshot.sink_mask, (unsigned)report.dim_snapshot.modulator_mask,
        report.dim_sink_poison);
    IOLog("SWEET BACKLIGHT: selftest restore target=%u res=%d duty0=%u duty1=%u fault=%u enabled=%u sinks=%u modulators=%u poison=%u\n",
        (unsigned)report.restore_target, (int)report.restore_result,
        (unsigned)report.restore_snapshot.duty[0], (unsigned)report.restore_snapshot.duty[1],
        (unsigned)report.restore_snapshot.faults, (unsigned)report.restore_snapshot.module_enabled,
        (unsigned)report.restore_snapshot.sink_mask, (unsigned)report.restore_snapshot.modulator_mask,
        report.restore_sink_poison);
    if (!ok) {
        IOLog("SWEET BACKLIGHT: selftest failed, write path locked\n");
        return;
    }
    g_lilac_backlight_service = lilac_backlight_create_service_with_duty_backend(
        provider, range, &g_lilac_backlight_owner.backend);
    IOLog("SWEET BACKLIGHT: AppleARMBacklight registered service=%p range=%u..%u value=%u ceiling=%u min=%u epoch=%llu\n",
        g_lilac_backlight_service, range.minimum, range.maximum, range.value,
        (unsigned)LILAC_BACKLIGHT_VERIFIED_CEILING, (unsigned)LILAC_BACKLIGHT_MIN_DUTY,
        (unsigned long long)g_lilac_backlight_owner.active_epoch);
}

#endif
