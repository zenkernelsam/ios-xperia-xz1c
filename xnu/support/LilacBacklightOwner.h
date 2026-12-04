/* SPDX-License-Identifier: BSD-2-Clause
 * Static owner glue binding SweetFramebuffer -> AppleARMBacklight ->
 * LilacBacklightDutyBackend -> SPMI 0x3d8/0x3d9 (conservative ceiling 2048).
 * Host-testable with ASan/UBSan and zero frozen-subsystem dependencies.
 */
#ifndef LILAC_BACKLIGHT_OWNER_H
#define LILAC_BACKLIGHT_OWNER_H

#include <stdint.h>
#include "LilacBacklightDutyBackend.h"
#include "LilacSpmiLaneSnapshot.h"

#define LILAC_BACKLIGHT_VERIFIED_CEILING 2048u
#define LILAC_BACKLIGHT_MIN_DUTY ((4095u * 4u) / 1000u)
#define LILAC_BACKLIGHT_SELFTEST_DIM_DUTY 1024u
#define LILAC_BACKLIGHT_SELFTEST_ALT_DUTY 512u
#define LILAC_BACKLIGHT_MAX_WAIT_US 2000u

struct lilac_backlight_hw_ops {
    int (*spmi_init)(void *);
    int (*lane_snapshot)(void *, unsigned ppid, struct LilacSpmiLaneSnapshot *out);
    int (*spmi_read_ppid)(void *, unsigned ppid, unsigned addr, uint8_t *out);
    int (*spmi_write_ppid)(void *, unsigned ppid, unsigned addr, uint8_t value);
    void (*delay_us)(void *, uint16_t us);
};

struct lilac_backlight_owner_state {
    struct lilac_backlight_hw_ops ops;
    void *hw_context;
    struct lilac_backlight_duty_backend backend;
    uint64_t active_epoch;
    uint16_t initial_duty;
    bool initialized;
    struct LilacSpmiLaneSnapshot ctrl_lane;
    struct LilacSpmiLaneSnapshot sink_lane;
};

struct lilac_backlight_selftest_report {
    enum lilac_backlight_apply_result reject_zero;
    enum lilac_backlight_apply_result accept_fade;
    enum lilac_backlight_apply_result accept_level;
    enum lilac_backlight_apply_result reject_over;
    uint16_t dim_target;
    enum lilac_backlight_apply_result dim_result;
    struct lilac_wled_snapshot dim_snapshot;
    uint32_t dim_sink_poison;
    uint16_t restore_target;
    enum lilac_backlight_apply_result restore_result;
    struct lilac_wled_snapshot restore_snapshot;
    uint32_t restore_sink_poison;
    bool passed;
};

static inline bool
lilac_backlight_read_allowed(unsigned ppid, unsigned offset)
{
    static const uint8_t ctrl_regs[] = {0x08u, 0x46u};
    static const uint8_t sink_regs[] = {0x46u, 0x47u, 0x50u, 0x60u, 0x57u, 0x58u, 0x67u, 0x68u};
    const uint8_t *regs = nullptr;
    unsigned count = 0;
    if (ppid == 0x3d8u) {
        regs = ctrl_regs;
        count = (unsigned)sizeof(ctrl_regs);
    } else if (ppid == 0x3d9u) {
        regs = sink_regs;
        count = (unsigned)sizeof(sink_regs);
    }
    for (unsigned i = 0; i < count; ++i) {
        if (offset == regs[i]) {
            return true;
        }
    }
    return false;
}

static inline bool
lilac_backlight_write_sink_allowed(uint8_t offset)
{
    return offset == 0x57u || offset == 0x58u ||
           offset == 0x67u || offset == 0x68u ||
           offset == 0x47u;
}

static inline bool
lilac_backlight_lane_ee0_clean(const struct LilacSpmiLaneSnapshot &snap, unsigned ppid,
    uint32_t *out_apid, uint32_t *out_owner, uint32_t *out_poison)
{
    if (!lilac_wled_lane_snapshot_valid(&snap) || snap.ppid != ppid ||
        snap.matches == 0u || snap.selected == LILAC_WLED_NO_APID) {
        return false;
    }
    for (unsigned i = 0; i < snap.matches; ++i) {
        const struct LilacSpmiLane &lane = snap.lanes[i];
        if (lane.apid == snap.selected) {
            const uint32_t owner_ee = lane.owner_word & 7u;
            if (out_apid) *out_apid = lane.apid;
            if (out_owner) *out_owner = owner_ee;
            if (out_poison) *out_poison = lane.poisoned;
            return owner_ee == 0u && lane.poisoned == 0u;
        }
    }
    return false;
}

static inline int
lilac_backlight_owner_ready(void *context, uint64_t *epoch)
{
    auto *owner = static_cast<struct lilac_backlight_owner_state *>(context);
    if (!owner || !epoch || !owner->initialized || !owner->active_epoch ||
        !owner->ops.lane_snapshot) {
        return 0;
    }
    /* Note: lilac_wled_transact_duty sets transaction.uncertain=1 during active
     * writes and clears it on readback; do not check uncertain inside ready(). */
    struct LilacSpmiLaneSnapshot ctrl = {};
    struct LilacSpmiLaneSnapshot sink = {};
    uint32_t sink_poison = 1u;
    const bool ctrl_ok = owner->ops.lane_snapshot(owner->hw_context, 0x3d8u, &ctrl) == 0 &&
        lilac_backlight_lane_ee0_clean(ctrl, 0x3d8u, nullptr, nullptr, nullptr);
    const bool sink_ok = owner->ops.lane_snapshot(owner->hw_context, 0x3d9u, &sink) == 0 &&
        lilac_backlight_lane_ee0_clean(sink, 0x3d9u, nullptr, nullptr, &sink_poison);
    owner->backend.sink_poison = (uint8_t)(sink_poison ? 1u : 0u);
    if (!ctrl_ok || !sink_ok) {
        owner->active_epoch = 0;
        owner->backend.transaction.uncertain = 1;
        return 0;
    }
    *epoch = owner->active_epoch;
    return 1;
}

static inline int
lilac_backlight_owner_read(void *context, unsigned ppid, unsigned offset, uint8_t *value)
{
    auto *owner = static_cast<struct lilac_backlight_owner_state *>(context);
    if (!owner || !value || !owner->ops.spmi_read_ppid ||
        !lilac_backlight_read_allowed(ppid, offset)) {
        return -1;
    }
    return owner->ops.spmi_read_ppid(owner->hw_context, ppid, offset, value);
}

static inline int
lilac_backlight_owner_write_sink(void *context, uint8_t offset, uint8_t value)
{
    auto *owner = static_cast<struct lilac_backlight_owner_state *>(context);
    if (!owner || !owner->ops.spmi_write_ppid || !owner->ops.lane_snapshot ||
        !lilac_backlight_write_sink_allowed(offset)) {
        return -1;
    }
    /* Pass 16-bit PMI8998 SINK address (0xd900 | offset) so sweet_spmi_write_ppid
     * selects EXT_WRITEL (opc=0), matching stock Linux qpnp-wled SPMI regmap. */
    if (owner->ops.spmi_write_ppid(owner->hw_context, 0x3d9u, 0xd900u | (unsigned)offset, value) != 0) {
        return -1;
    }
    struct LilacSpmiLaneSnapshot sink = {};
    uint32_t sink_poison = 1u;
    if (owner->ops.lane_snapshot(owner->hw_context, 0x3d9u, &sink) != 0 ||
        !lilac_backlight_lane_ee0_clean(sink, 0x3d9u, nullptr, nullptr, &sink_poison)) {
        owner->backend.sink_poison = (uint8_t)(sink_poison ? 1u : 0u);
        return -1;
    }
    owner->backend.sink_poison = 0u;
    return 0;
}

static inline int
lilac_backlight_owner_wait_us(void *context, uint16_t us)
{
    auto *owner = static_cast<struct lilac_backlight_owner_state *>(context);
    if (!owner || !owner->ops.delay_us || us == 0u || us > LILAC_BACKLIGHT_MAX_WAIT_US) {
        return -1;
    }
    owner->ops.delay_us(owner->hw_context, us);
    return 0;
}

static inline bool
lilac_backlight_owner_prepare(struct lilac_backlight_owner_state *owner,
    const struct lilac_backlight_hw_ops *ops, void *hw_context,
    struct lilac_backlight_range *out_range, struct lilac_wled_snapshot *out_snapshot)
{
    if (!owner || !ops || !out_range || !out_snapshot || owner->initialized ||
        !ops->spmi_init || !ops->lane_snapshot || !ops->spmi_read_ppid ||
        !ops->spmi_write_ppid || !ops->delay_us) {
        return false;
    }
    *owner = {};
    owner->ops = *ops;
    owner->hw_context = hw_context;
    if (ops->spmi_init(hw_context) != 0) {
        return false;
    }
    if (ops->lane_snapshot(hw_context, 0x3d8u, &owner->ctrl_lane) != 0 ||
        ops->lane_snapshot(hw_context, 0x3d9u, &owner->sink_lane) != 0 ||
        !lilac_backlight_lane_ee0_clean(owner->ctrl_lane, 0x3d8u, nullptr, nullptr, nullptr) ||
        !lilac_backlight_lane_ee0_clean(owner->sink_lane, 0x3d9u, nullptr, nullptr, nullptr)) {
        return false;
    }
    const struct lilac_wled_snapshot snap = lilac_wled_capture(lilac_backlight_owner_read, owner);
    *out_snapshot = snap;
    if (snap.state != LILAC_WLED_CONFIGURED || snap.faults != 0u ||
        snap.module_enabled != 1u || snap.sink_mask != 3u || snap.modulator_mask != 3u ||
        snap.duty[0] != snap.duty[1] || snap.duty[0] < LILAC_BACKLIGHT_MIN_DUTY ||
        snap.duty[0] > LILAC_BACKLIGHT_VERIFIED_CEILING) {
        return false;
    }
    owner->initial_duty = snap.duty[0];
    owner->active_epoch = 1u;
    owner->backend.io.read = lilac_backlight_owner_read;
    owner->backend.io.write_sink = lilac_backlight_owner_write_sink;
    owner->backend.io.wait_us = lilac_backlight_owner_wait_us;
    owner->backend.context = owner;
    owner->backend.ready = lilac_backlight_owner_ready;
    owner->backend.verified_epoch = 1u;
    owner->backend.verified_ceiling = LILAC_BACKLIGHT_VERIFIED_CEILING;
    owner->backend.transaction.uncertain = 0u;
    owner->backend.busy = false;
    owner->backend.last_mapped_duty = snap.duty[0];
    owner->backend.last_duty0 = snap.duty[0];
    owner->backend.last_duty1 = snap.duty[1];
    owner->backend.last_fault = snap.faults;
    owner->backend.sink_poison = 0u;
    owner->initialized = true;
    out_range->minimum = 0u;
    out_range->maximum = LILAC_BACKLIGHT_VERIFIED_CEILING;
    out_range->value = snap.duty[0];
    return lilac_backlight_range_valid(*out_range) && lilac_backlight_backend_valid(owner->backend);
}

static inline bool
lilac_backlight_owner_selftest(struct lilac_backlight_owner_state *owner,
    const struct lilac_backlight_range &range, struct lilac_backlight_selftest_report *report)
{
    if (!owner || !report || !owner->initialized) {
        return false;
    }
    *report = {};
    const struct lilac_backlight_request req_zero = {0u, 0u, 0u, false};
    const struct lilac_backlight_request req_fade = {range.value, 16384u, 0u, false};
    const struct lilac_backlight_request req_level = {range.value, 0u, range.value, true};
    const struct lilac_backlight_request req_over = {LILAC_BACKLIGHT_VERIFIED_CEILING + 1u, 0u, 0u, false};
    report->reject_zero = lilac_backlight_apply_nonzero(&owner->backend, range, req_zero);
    report->accept_fade = lilac_backlight_apply_nonzero(&owner->backend, range, req_fade);
    report->accept_level = lilac_backlight_apply_nonzero(&owner->backend, range, req_level);
    report->reject_over = lilac_backlight_apply_nonzero(&owner->backend, range, req_over);
    if (report->reject_zero != LILAC_BACKLIGHT_POWER_PATH_REQUIRED ||
        report->accept_fade != LILAC_BACKLIGHT_DUTY_VERIFIED ||
        report->accept_level != LILAC_BACKLIGHT_DUTY_VERIFIED ||
        report->reject_over != LILAC_BACKLIGHT_BAD_REQUEST) {
        owner->active_epoch = 0u;
        owner->backend.transaction.uncertain = 1u;
        return false;
    }

    report->dim_target = (range.value == LILAC_BACKLIGHT_SELFTEST_DIM_DUTY)
        ? (uint16_t)LILAC_BACKLIGHT_SELFTEST_ALT_DUTY
        : (uint16_t)LILAC_BACKLIGHT_SELFTEST_DIM_DUTY;
    const struct lilac_backlight_request req_dim = {report->dim_target, 0u, report->dim_target, true};
    report->dim_result = lilac_backlight_apply_nonzero(&owner->backend, range, req_dim);
    report->dim_snapshot = lilac_wled_capture(lilac_backlight_owner_read, owner);
    struct LilacSpmiLaneSnapshot lane = {};
    uint32_t poison = 1u;
    const bool dim_lane_ok = owner->ops.lane_snapshot(owner->hw_context, 0x3d9u, &lane) == 0 &&
        lilac_backlight_lane_ee0_clean(lane, 0x3d9u, nullptr, nullptr, &poison);
    report->dim_sink_poison = poison;
    if (report->dim_result != LILAC_BACKLIGHT_DUTY_VERIFIED || !dim_lane_ok ||
        report->dim_snapshot.state != LILAC_WLED_CONFIGURED || report->dim_snapshot.faults != 0u ||
        report->dim_snapshot.module_enabled != 1u || report->dim_snapshot.sink_mask != 3u ||
        report->dim_snapshot.modulator_mask != 3u ||
        report->dim_snapshot.duty[0] != report->dim_target ||
        report->dim_snapshot.duty[1] != report->dim_target) {
        owner->active_epoch = 0u;
        owner->backend.transaction.uncertain = 1u;
        return false;
    }

    report->restore_target = (uint16_t)range.value;
    const struct lilac_backlight_request req_restore = {report->restore_target, 16384u, report->restore_target, true};
    report->restore_result = lilac_backlight_apply_nonzero(&owner->backend, range, req_restore);
    report->restore_snapshot = lilac_wled_capture(lilac_backlight_owner_read, owner);
    lane = {};
    poison = 1u;
    const bool restore_lane_ok = owner->ops.lane_snapshot(owner->hw_context, 0x3d9u, &lane) == 0 &&
        lilac_backlight_lane_ee0_clean(lane, 0x3d9u, nullptr, nullptr, &poison);
    report->restore_sink_poison = poison;
    if (report->restore_result != LILAC_BACKLIGHT_DUTY_VERIFIED || !restore_lane_ok ||
        report->restore_snapshot.state != LILAC_WLED_CONFIGURED || report->restore_snapshot.faults != 0u ||
        report->restore_snapshot.module_enabled != 1u || report->restore_snapshot.sink_mask != 3u ||
        report->restore_snapshot.modulator_mask != 3u ||
        report->restore_snapshot.duty[0] != report->restore_target ||
        report->restore_snapshot.duty[1] != report->restore_target) {
        owner->active_epoch = 0u;
        owner->backend.transaction.uncertain = 1u;
        return false;
    }

    report->passed = true;
    return true;
}

#endif
