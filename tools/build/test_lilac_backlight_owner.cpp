#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>

#include "LilacBacklightOwner.h"

struct FakeWledHw {
    int init_rc = 0;
    uint32_t ctrl_owner = 0;
    uint32_t ctrl_poison = 0;
    uint32_t sink_owner = 0;
    uint32_t sink_poison = 0;
    uint8_t faults = 0;
    uint8_t module_en = 0x80u;
    uint8_t sink_en = 0x30u;
    uint8_t mod0 = 0x80u;
    uint8_t mod1 = 0x80u;
    uint8_t sync = 0x00u;
    uint16_t duty0 = 1989u;
    uint16_t duty1 = 1989u;
    uint16_t pending0 = 1989u;
    uint16_t pending1 = 1989u;
    int poison_on_write_idx = -1;
    int fault_on_write_idx = -1;
    int writes = 0;
    int waits = 0;
    std::vector<std::pair<unsigned, uint8_t>> write_log;
};

static int fake_spmi_init(void *ctx) { return static_cast<FakeWledHw *>(ctx)->init_rc; }

static int fake_lane_snapshot(void *ctx, unsigned ppid, struct LilacSpmiLaneSnapshot *out)
{
    auto *hw = static_cast<FakeWledHw *>(ctx);
    *out = {};
    out->revision = 1u;
    out->ppid = ppid;
    out->matches = 1u;
    if (ppid == 0x3d8u) {
        out->selected = 76u;
        out->lanes[0] = {76u, 0x0003d800u, hw->ctrl_owner, 1u, 0u, hw->ctrl_poison};
        return 0;
    }
    if (ppid == 0x3d9u) {
        out->selected = 68u;
        out->lanes[0] = {68u, 0x0003d900u, hw->sink_owner, 1u, hw->writes > 0 ? 1u : 0u, hw->sink_poison};
        return 0;
    }
    return -1;
}

static int fake_spmi_read(void *ctx, unsigned ppid, unsigned addr, uint8_t *out)
{
    auto *hw = static_cast<FakeWledHw *>(ctx);
    if (ppid == 0x3d8u) {
        if (addr == 0x08u) { *out = hw->faults; return 0; }
        if (addr == 0x46u) { *out = hw->module_en; return 0; }
        return -1;
    }
    if (ppid == 0x3d9u) {
        switch (addr) {
        case 0x46u: *out = hw->sink_en; return 0;
        case 0x47u: *out = hw->sync; return 0;
        case 0x50u: *out = hw->mod0; return 0;
        case 0x60u: *out = hw->mod1; return 0;
        case 0x57u: *out = (uint8_t)(hw->duty0 & 0xffu); return 0;
        case 0x58u: *out = (uint8_t)((hw->duty0 >> 8) & 0x0fu); return 0;
        case 0x67u: *out = (uint8_t)(hw->duty1 & 0xffu); return 0;
        case 0x68u: *out = (uint8_t)((hw->duty1 >> 8) & 0x0fu); return 0;
        default: return -1;
        }
    }
    return -1;
}

static int fake_spmi_write(void *ctx, unsigned ppid, unsigned addr, uint8_t value)
{
    auto *hw = static_cast<FakeWledHw *>(ctx);
    assert(ppid == 0x3d9u);
    assert((addr & 0xff00u) == 0xd900u); /* Must pass 16-bit addr for EXT_WRITEL */
    const uint8_t off = (uint8_t)(addr & 0xffu);
    hw->write_log.push_back({addr, value});
    const int idx = hw->writes++;
    if (idx == hw->poison_on_write_idx) {
        hw->sink_poison = 1u;
        return 0;
    }
    if (idx == hw->fault_on_write_idx) {
        hw->faults = 1u;
    }
    switch (off) {
    case 0x57u: hw->pending0 = (uint16_t)((hw->pending0 & 0x0f00u) | value); return 0;
    case 0x58u: hw->pending0 = (uint16_t)((hw->pending0 & 0x00ffu) | ((value & 0x0fu) << 8)); return 0;
    case 0x67u: hw->pending1 = (uint16_t)((hw->pending1 & 0x0f00u) | value); return 0;
    case 0x68u: hw->pending1 = (uint16_t)((hw->pending1 & 0x00ffu) | ((value & 0x0fu) << 8)); return 0;
    case 0x47u:
        hw->sync = value;
        if (value == 0x0fu) {
            hw->duty0 = hw->pending0;
            hw->duty1 = hw->pending1;
        }
        return 0;
    default:
        return -1;
    }
}

static void fake_delay_us(void *ctx, uint16_t us)
{
    auto *hw = static_cast<FakeWledHw *>(ctx);
    assert(us == 1000u);
    hw->waits++;
}

static const struct lilac_backlight_hw_ops kOps = {
    fake_spmi_init, fake_lane_snapshot, fake_spmi_read, fake_spmi_write, fake_delay_us,
};

static void test_nominal_prepare_selftest_and_boundaries()
{
    FakeWledHw hw;
    struct lilac_backlight_owner_state owner = {};
    struct lilac_backlight_range range = {};
    struct lilac_wled_snapshot snap = {};
    assert(lilac_backlight_owner_prepare(&owner, &kOps, &hw, &range, &snap));
    assert(range.minimum == 0u && range.maximum == 2048u && range.value == 1989u);
    assert(hw.writes == 0);

    struct lilac_backlight_selftest_report report = {};
    if (!lilac_backlight_owner_selftest(&owner, range, &report)) {
        fprintf(stderr, "selftest failed: z=%d f=%d l=%d o=%d dim=%d d0=%u d1=%u res=%d r0=%u r1=%u writes=%d\n",
            (int)report.reject_zero, (int)report.accept_fade, (int)report.accept_level, (int)report.reject_over,
            (int)report.dim_result, report.dim_snapshot.duty[0], report.dim_snapshot.duty[1],
            (int)report.restore_result, report.restore_snapshot.duty[0], report.restore_snapshot.duty[1], hw.writes);
        assert(false);
    }
    assert(report.passed);
    assert(report.dim_target == 1024u && report.dim_snapshot.duty[0] == 1024u && report.dim_snapshot.duty[1] == 1024u);
    assert(report.restore_target == 1989u && report.restore_snapshot.duty[0] == 1989u && report.restore_snapshot.duty[1] == 1989u);
    assert(report.dim_sink_poison == 0u && report.restore_sink_poison == 0u);
    assert(hw.writes == 12 && hw.waits == 2); /* 6 writes per transaction * 2 */
    /* Verify exact 16-bit 0xd9xx write sequence for first dim (1024 = 0x400) */
    assert(hw.write_log[0].first == 0xd957u && hw.write_log[0].second == 0x00u);
    assert(hw.write_log[1].first == 0xd958u && hw.write_log[1].second == 0x04u);
    assert(hw.write_log[2].first == 0xd967u && hw.write_log[2].second == 0x00u);
    assert(hw.write_log[3].first == 0xd968u && hw.write_log[3].second == 0x04u);
    assert(hw.write_log[4].first == 0xd947u && hw.write_log[4].second == 0x0fu);
    assert(hw.write_log[5].first == 0xd947u && hw.write_log[5].second == 0x00u);

    /* Stage 3: has_level=1 and fade>0 drive real hardware duty transitions */
    const struct lilac_backlight_request req_level_fade = {1024u, 32768u, 1024u, true};
    assert(lilac_backlight_apply_nonzero(&owner.backend, range, req_level_fade) == LILAC_BACKLIGHT_DUTY_VERIFIED);
    assert(hw.duty0 == 1024u && hw.duty1 == 1024u && owner.backend.last_mapped_duty == 1024u &&
           owner.backend.last_duty0 == 1024u && owner.backend.last_duty1 == 1024u &&
           owner.backend.last_fault == 0u && owner.backend.sink_poison == 0u);

    /* Boundary: brightness=1 with has_level=1 clamps to 16 (0.4% hardware floor) */
    const struct lilac_backlight_request req_min = {1u, 16384u, 1u, true};
    assert(lilac_backlight_apply_nonzero(&owner.backend, range, req_min) == LILAC_BACKLIGHT_DUTY_VERIFIED);
    assert(hw.duty0 == 16u && hw.duty1 == 16u);

    /* Boundary: brightness=2048 hits exact conservative ceiling */
    const struct lilac_backlight_request req_max = {2048u, 65536u, 2048u, true};
    assert(lilac_backlight_apply_nonzero(&owner.backend, range, req_max) == LILAC_BACKLIGHT_DUTY_VERIFIED);
    assert(hw.duty0 == 2048u && hw.duty1 == 2048u);

    /* brightness==0 remains refused even with has_level=1 / fade>0 */
    const struct lilac_backlight_request req_zero_meta = {0u, 16384u, 0u, true};
    assert(lilac_backlight_apply_nonzero(&owner.backend, range, req_zero_meta) == LILAC_BACKLIGHT_POWER_PATH_REQUIRED);

    /* Allowlist negative checks */
    assert(!lilac_backlight_write_sink_allowed(0x46u));
    assert(!lilac_backlight_write_sink_allowed(0x50u));
    assert(!lilac_backlight_write_sink_allowed(0x08u));
    assert(lilac_backlight_owner_write_sink(&owner, 0x46u, 0u) == -1);
    assert(lilac_backlight_owner_wait_us(&owner, 0u) == -1);
    assert(lilac_backlight_owner_wait_us(&owner, 2001u) == -1);
}

static void test_boot_sync_variants_and_failures()
{
    const uint8_t valid_boot_syncs[] = {0x00u, 0x03u, 0x07u, 0x0fu};
    for (uint8_t boot_sync : valid_boot_syncs) {
        FakeWledHw hw;
        hw.sync = boot_sync;
        struct lilac_backlight_owner_state owner = {};
        struct lilac_backlight_range range = {};
        struct lilac_wled_snapshot snap = {};
        assert(lilac_backlight_owner_prepare(&owner, &kOps, &hw, &range, &snap));
        struct lilac_backlight_selftest_report report = {};
        assert(lilac_backlight_owner_selftest(&owner, range, &report));
        assert(report.passed);
        assert(report.reject_zero == LILAC_BACKLIGHT_POWER_PATH_REQUIRED);
        assert(report.accept_fade == LILAC_BACKLIGHT_DUTY_VERIFIED);
        assert(report.accept_level == LILAC_BACKLIGHT_DUTY_VERIFIED);
        assert(report.reject_over == LILAC_BACKLIGHT_BAD_REQUEST);
        assert(report.dim_target == 1024u && report.dim_snapshot.duty[0] == 1024u && report.dim_snapshot.duty[1] == 1024u);
        assert(report.restore_target == 1989u && report.restore_snapshot.duty[0] == 1989u && report.restore_snapshot.duty[1] == 1989u);
        assert(hw.sync == 0x00u && hw.waits == 2);
        if (boot_sync != 0x00u) {
            /* First tx has 1 pre-clear write (0xd947=0x00) + 6 writes; restore tx has 6 writes (sync already 0) */
            assert(hw.writes == 13);
            assert(hw.write_log[0].first == 0xd947u && hw.write_log[0].second == 0x00u);
            assert(hw.write_log[1].first == 0xd957u && hw.write_log[1].second == 0x00u);
        } else {
            assert(hw.writes == 12);
        }
    }

    /* Illegal high sync bit (0x80): fail-closed with zero writes */
    {
        FakeWledHw hw;
        hw.sync = 0x80u;
        struct lilac_backlight_owner_state owner = {};
        struct lilac_backlight_range range = {};
        struct lilac_wled_snapshot snap = {};
        assert(lilac_backlight_owner_prepare(&owner, &kOps, &hw, &range, &snap));
        struct lilac_backlight_selftest_report report = {};
        assert(!lilac_backlight_owner_selftest(&owner, range, &report));
        assert(report.accept_fade == LILAC_BACKLIGHT_NOT_READY);
        assert(hw.writes == 0);
        assert(owner.active_epoch == 0u && owner.backend.transaction.uncertain == 1u);
    }

    /* Pre-clear write failure/poison on boot sync=0x0f: fail-closed and lock write path */
    {
        FakeWledHw hw;
        hw.sync = 0x0fu;
        hw.poison_on_write_idx = 0;
        struct lilac_backlight_owner_state owner = {};
        struct lilac_backlight_range range = {};
        struct lilac_wled_snapshot snap = {};
        assert(lilac_backlight_owner_prepare(&owner, &kOps, &hw, &range, &snap));
        struct lilac_backlight_selftest_report report = {};
        assert(!lilac_backlight_owner_selftest(&owner, range, &report));
        assert(report.dim_result == LILAC_BACKLIGHT_DUTY_UNCERTAIN);
        assert(hw.writes == 1);
        assert(owner.active_epoch == 0u && owner.backend.transaction.uncertain == 1u);
        const struct lilac_backlight_request req = {1500u, 0u, 0u, false};
        assert(lilac_backlight_apply_nonzero(&owner.backend, range, req) == LILAC_BACKLIGHT_DUTY_UNCERTAIN);
        assert(hw.writes == 1);
    }
}

static void test_startup_rejections()
{
    auto check_refused = [](auto mutate) {
        FakeWledHw hw;
        mutate(hw);
        struct lilac_backlight_owner_state owner = {};
        struct lilac_backlight_range range = {};
        struct lilac_wled_snapshot snap = {};
        assert(!lilac_backlight_owner_prepare(&owner, &kOps, &hw, &range, &snap));
        assert(hw.writes == 0);
    };
    check_refused([](FakeWledHw &h) { h.init_rc = -1; });
    check_refused([](FakeWledHw &h) { h.ctrl_owner = 1u; });
    check_refused([](FakeWledHw &h) { h.ctrl_poison = 1u; });
    check_refused([](FakeWledHw &h) { h.sink_owner = 2u; });
    check_refused([](FakeWledHw &h) { h.sink_poison = 1u; });
    check_refused([](FakeWledHw &h) { h.faults = 1u; });
    check_refused([](FakeWledHw &h) { h.module_en = 0u; });
    check_refused([](FakeWledHw &h) { h.sink_en = 0x10u; });
    check_refused([](FakeWledHw &h) { h.mod1 = 0u; });
    check_refused([](FakeWledHw &h) { h.duty1 = 1988u; });
    check_refused([](FakeWledHw &h) { h.duty0 = h.duty1 = 15u; });
    check_refused([](FakeWledHw &h) { h.duty0 = h.duty1 = 2049u; });
}

static void test_mid_transaction_poison_and_fault_lock()
{
    {
        FakeWledHw hw;
        hw.poison_on_write_idx = 2;
        struct lilac_backlight_owner_state owner = {};
        struct lilac_backlight_range range = {};
        struct lilac_wled_snapshot snap = {};
        assert(lilac_backlight_owner_prepare(&owner, &kOps, &hw, &range, &snap));
        struct lilac_backlight_selftest_report report = {};
        assert(!lilac_backlight_owner_selftest(&owner, range, &report));
        assert(owner.active_epoch == 0u && owner.backend.transaction.uncertain == 1u);
        const int writes_before = hw.writes;
        const struct lilac_backlight_request req = {1500u, 0u, 0u, false};
        assert(lilac_backlight_apply_nonzero(&owner.backend, range, req) == LILAC_BACKLIGHT_DUTY_UNCERTAIN);
        assert(hw.writes == writes_before);
    }
    {
        FakeWledHw hw;
        hw.fault_on_write_idx = 4;
        struct lilac_backlight_owner_state owner = {};
        struct lilac_backlight_range range = {};
        struct lilac_wled_snapshot snap = {};
        assert(lilac_backlight_owner_prepare(&owner, &kOps, &hw, &range, &snap));
        struct lilac_backlight_selftest_report report = {};
        assert(!lilac_backlight_owner_selftest(&owner, range, &report));
        assert(owner.active_epoch == 0u && owner.backend.transaction.uncertain == 1u);
    }
}

int main()
{
    test_nominal_prepare_selftest_and_boundaries();
    test_boot_sync_variants_and_failures();
    test_startup_rejections();
    test_mid_transaction_poison_and_fault_lock();
    printf("PASS: LilacBacklightOwner glue, boot sync 0x00/0x03/0x07/0x0f + 0x80/preclear fail-closed, 12 startup refusals, mid-tx poison/fault locks\n");
    return 0;
}
