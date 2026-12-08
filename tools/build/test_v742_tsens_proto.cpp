#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include "LilacTsensCore.h"

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

struct MockTsensHw {
    uint32_t hw_ver[2];
    uint32_t ctrl[2];
    uint32_t status[2][16];
    uint32_t read_calls;
    uint32_t write_calls; /* invariant: always 0 */
    bool     fail_reads;
};

static uint32_t make_status(int32_t deci_c, bool valid) {
    uint32_t raw = static_cast<uint32_t>(deci_c) & LILAC_V742_TSENS_LAST_TEMP_MASK;
    return raw | (valid ? static_cast<uint32_t>(LILAC_V742_TSENS_VALID_BIT) : 0u);
}

static int mock_tsens_read32(void *ctx, uint32_t ctrl_idx, uint32_t off, uint32_t *out) {
    auto *hw = static_cast<MockTsensHw *>(ctx);
    if (!hw || !out || ctrl_idx >= 2u) return -1;
    hw->read_calls++;
    if (hw->fail_reads) return -1;
    if (off == LILAC_V742_TSENS_SROT_HW_VER) {
        *out = hw->hw_ver[ctrl_idx];
        return 0;
    }
    if (off == LILAC_V742_TSENS_SROT_CTRL) {
        *out = hw->ctrl[ctrl_idx];
        return 0;
    }
    if (off >= LILAC_V742_TSENS_TM_SN_STATUS_BASE &&
        off < LILAC_V742_TSENS_TM_SN_STATUS_BASE + 16u * 4u &&
        ((off - LILAC_V742_TSENS_TM_SN_STATUS_BASE) % 4u) == 0u) {
        uint32_t idx = (off - LILAC_V742_TSENS_TM_SN_STATUS_BASE) / 4u;
        *out = hw->status[ctrl_idx][idx];
        return 0;
    }
    return -1;
}

static const struct lilac_v742_tsens_ops kMockOps = {
    mock_tsens_read32,
};

static MockTsensHw make_nominal_hw() {
    MockTsensHw hw{};
    /* TSENS v2.3.1 (MAJOR=2, MINOR=3, STEP=1) */
    hw.hw_ver[0] = (2u << 28) | (3u << 16) | 1u;
    hw.hw_ver[1] = (2u << 28) | (3u << 16) | 1u;
    /* Enable TSENS + CODE_OR_TEMP=1 + all lilac.dts sensors */
    uint32_t s0_mask = 0u, s1_mask = 0u;
    for (uint32_t i = 0u; i < LILAC_V742_TSENS_TOTAL_ZONES; ++i) {
        uint32_t bit = 1u << (LILAC_V742_TSENS_CTRL_SENSOR_SHIFT + kLilacV742TsensZones[i].hw_id);
        if (kLilacV742TsensZones[i].controller == 0u) s0_mask |= bit;
        else s1_mask |= bit;
    }
    hw.ctrl[0] = LILAC_V742_TSENS_CTRL_EN_BIT | LILAC_V742_TSENS_CTRL_TEMP_FMT_BIT | s0_mask;
    hw.ctrl[1] = LILAC_V742_TSENS_CTRL_EN_BIT | LILAC_V742_TSENS_CTRL_TEMP_FMT_BIT | s1_mask;

    /* Populate realistic temperatures (in 0.1 C) */
    for (uint32_t i = 0u; i < 16u; ++i) {
        hw.status[0][i] = make_status(350 + static_cast<int32_t>(i) * 5, true); /* 35.0..42.5 C */
        hw.status[1][i] = make_status(340 + static_cast<int32_t>(i) * 4, true); /* 34.0..40.0 C */
    }
    /* Specific peaks: CPU gold hw_id=9 -> 48.7 C, GPU hw_id=12 -> 44.2 C, TSENS1 modem hw_id=7 -> 51.3 C */
    hw.status[0][9]  = make_status(487, true);
    hw.status[0][12] = make_status(442, true);
    hw.status[0][13] = make_status(438, true);
    hw.status[1][7]  = make_status(513, true);
    return hw;
}

static void test_decode_sign_extend_and_conversion() {
    CHECK(lilac_v742_tsens_decode_dc(make_status(0, true)) == 0, "0.0 C decode");
    CHECK(lilac_v742_tsens_decode_dc(make_status(376, true)) == 376, "+37.6 C decode");
    CHECK(lilac_v742_tsens_dc_to_mc(376) == 37600, "+37.6 C -> 37600 mC");
    CHECK(lilac_v742_tsens_decode_dc(make_status(-55, true)) == -55, "-5.5 C 12-bit two's complement decode");
    CHECK(lilac_v742_tsens_dc_to_mc(-55) == -5500, "-5.5 C -> -5500 mC");
    CHECK(lilac_v742_tsens_decode_dc(make_status(-200, true)) == -200, "-20.0 C boundary decode");
    CHECK(lilac_v742_tsens_decode_dc(make_status(1350, true)) == 1350, "+135.0 C boundary decode");
    CHECK(lilac_v742_tsens_decode_dc(0x00200800u) == -2048, "12-bit min -204.8 C decode");
    CHECK(lilac_v742_tsens_decode_dc(0x002007ffu) == 2047, "12-bit max +204.7 C decode");
}

static void test_nominal_multizone_read() {
    MockTsensHw hw = make_nominal_hw();
    struct lilac_v742_tsens_state st{};
    lilac_v742_tsens_init(&st, true);

    auto rc = lilac_v742_tsens_poll_step(&st, &kMockOps, &hw);
    CHECK(rc == LILAC_V742_TSENS_OK, "nominal 20-zone poll returns OK");
    CHECK(st.valid_zones == 20u, "all 20 lilac zones valid");
    CHECK(st.cpu_max_dc == 487, "CPU max = 48.7 C (hw_id=9)");
    CHECK(st.gpu_max_dc == 442, "GPU max = 44.2 C (hw_id=12)");
    CHECK(st.soc_max_dc == 513, "SoC max = 51.3 C (TSENS1 hw_id=7)");
    CHECK(st.zone_temp_mc[10] == 44200, "zone 10 (gpu_1) = 44200 mC");
    CHECK(st.poll_ok == 1u && st.invalid_samples == 0u && st.oob_samples == 0u, "counters clean");
    CHECK(hw.write_calls == 0u, "strictly 0 MMIO writes");
    CHECK(lilac_v742_tsens_should_log(&st), "first valid poll triggers log");
    CHECK(!lilac_v742_tsens_should_log(&st), "immediate repeat suppresses log");

    /* Negative valid temperature (-5.5 C) on one zone */
    hw.status[0][0] = make_status(-55, true);
    rc = lilac_v742_tsens_poll_step(&st, &kMockOps, &hw);
    CHECK(rc == LILAC_V742_TSENS_OK && st.zone_temp_mc[0] == -5500, "negative valid temp -5.5 C accepted");
}

static void test_valid_zero_discard() {
    MockTsensHw hw = make_nominal_hw();
    struct lilac_v742_tsens_state st{};
    lilac_v742_tsens_init(&st, true);

    /* Baseline valid poll */
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_OK, "baseline poll OK");
    CHECK(st.zone_temp_mc[10] == 44200, "baseline gpu_1 = 44200 mC");

    /* Flip VALID=0 on gpu_1 (hw_id=12) with bogus 99.9 C payload: MUST be discarded */
    hw.status[0][12] = make_status(999, false);
    auto rc = lilac_v742_tsens_poll_step(&st, &kMockOps, &hw);
    CHECK(rc == LILAC_V742_TSENS_OK, "19/20 valid poll still OK");
    CHECK(st.valid_zones == 19u, "valid_zones drops to 19");
    CHECK(st.invalid_samples == 1u, "invalid_samples incremented to 1");
    CHECK(st.zone_temp_mc[10] == 44200, "previous valid gpu_1 temp preserved on VALID=0");
    CHECK(st.gpu_max_dc == 438, "gpu_max ignores VALID=0 sensor and uses valid hw_id=13 (43.8 C)");

    /* All 20 zones VALID=0 for 3 consecutive polls -> fail-closed STOPPED */
    for (uint32_t c = 0u; c < 2u; ++c) {
        for (uint32_t i = 0u; i < 16u; ++i) {
            hw.status[c][i] = make_status(400, false);
        }
    }
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_NO_VALID && !st.stopped, "all VALID=0 streak 1/3");
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_NO_VALID && !st.stopped, "all VALID=0 streak 2/3");
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_STOPPED && st.stopped, "all VALID=0 streak 3/3 -> STOPPED");
}

static void test_oob_temperature_fail_closed() {
    MockTsensHw hw = make_nominal_hw();
    struct lilac_v742_tsens_state st{};
    lilac_v742_tsens_init(&st, true);

    /* Inject > +135.0 C (+142.5 C) */
    hw.status[0][9] = make_status(1425, true);
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_OOB && !st.stopped, "OOB high streak 1/3");

    /* Inject < -20.0 C (-35.0 C) */
    hw.status[0][9] = make_status(-350, true);
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_OOB && !st.stopped, "OOB low streak 2/3");

    /* 3rd consecutive OOB -> fail-closed STOPPED */
    hw.status[0][9] = make_status(2000, true);
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_STOPPED && st.stopped, "OOB streak 3/3 -> fail-closed STOPPED");
    CHECK(st.oob_samples == 3u, "oob_samples == 3");

    /* Restore nominal HW: latched STOPPED must execute 0 MMIO reads */
    hw = make_nominal_hw();
    uint32_t before = hw.read_calls;
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_STOPPED, "remains latched STOPPED");
    CHECK(hw.read_calls == before, "stopped state issues 0 MMIO reads");
}

static void test_bad_srot_fail_closed() {
    MockTsensHw hw = make_nominal_hw();
    struct lilac_v742_tsens_state st{};
    lilac_v742_tsens_init(&st, true);

    /* Both controllers disabled or wrong CODE_OR_TEMP format */
    hw.ctrl[0] &= ~LILAC_V742_TSENS_CTRL_EN_BIT;
    hw.ctrl[1] &= ~LILAC_V742_TSENS_CTRL_TEMP_FMT_BIT;
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_BAD_HW && !st.stopped, "bad SROT 1/3");
    hw.hw_ver[0] = 0xffffffffu;
    hw.hw_ver[1] = 0x10000000u; /* major=1 (<2) */
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_BAD_HW && !st.stopped, "bad SROT 2/3");
    CHECK(lilac_v742_tsens_poll_step(&st, &kMockOps, &hw) == LILAC_V742_TSENS_STOPPED && st.stopped, "bad SROT 3/3 -> STOPPED");
}

static void test_sweettsens_zero_bypass() {
    MockTsensHw hw = make_nominal_hw();
    struct lilac_v742_tsens_state st{};
    lilac_v742_tsens_init(&st, false); /* sweettsens=0 */

    CHECK(st.bypassed && st.stopped, "sweettsens=0 sets bypassed & stopped");
    auto rc = lilac_v742_tsens_poll_step(&st, &kMockOps, &hw);
    CHECK(rc == LILAC_V742_TSENS_BYPASSED, "poll returns BYPASSED");
    CHECK(hw.read_calls == 0u && hw.write_calls == 0u, "sweettsens=0 issues 0 MMIO accesses");
}

static void test_log_line_budget_180b() {
    char line[LILAC_V742_TSENS_LINE_MAX];
    struct lilac_v742_tsens_state st{};

    /* 1. Normal max-width telemetry line */
    lilac_v742_tsens_init(&st, true);
    st.s0_hw_ver = (2u << 28) | (3u << 16) | 1u;
    st.s1_hw_ver = (2u << 28) | (3u << 16) | 1u;
    st.valid_zones = 20u;
    st.cpu_max_dc = -199;
    st.gpu_max_dc = 1349;
    st.soc_max_dc = 1350;
    st.poll_ok = 999999u;
    st.invalid_samples = 99999u;
    st.oob_samples = 999u;
    size_t n1 = lilac_v742_tsens_format_line(&st, line);
    CHECK(n1 > 0u && n1 + 1u <= 180u && std::strlen(line) == n1, "normal worst-case log line <= 180 B");
    CHECK(std::strncmp(line, "SWEET TSENS V742:", 17) == 0, "normal log has SWEET TSENS V742 prefix");

    /* 2. Bypassed log line */
    lilac_v742_tsens_init(&st, false);
    size_t n2 = lilac_v742_tsens_format_line(&st, line);
    CHECK(n2 > 0u && n2 + 1u <= 180u && std::strstr(line, "sweettsens=0") != nullptr, "bypassed log <= 180 B");

    /* 3. Stopped fail-closed log line */
    lilac_v742_tsens_init(&st, true);
    st.stopped = true;
    st.bad_streak = 3u;
    st.invalid_samples = 12345u;
    st.oob_samples = 3u;
    st.s0_ctrl = 0xdeadbeefu;
    st.s1_ctrl = 0xfeedfaceu;
    size_t n3 = lilac_v742_tsens_format_line(&st, line);
    CHECK(n3 > 0u && n3 + 1u <= 180u && std::strstr(line, "stopped=1") != nullptr, "stopped log <= 180 B");

    /* 4. Null state guard */
    size_t n4 = lilac_v742_tsens_format_line(nullptr, line);
    CHECK(n4 > 0u && n4 + 1u <= 180u, "null log <= 180 B");
}

int main() {
    test_decode_sign_extend_and_conversion();
    test_nominal_multizone_read();
    test_valid_zero_discard();
    test_oob_temperature_fail_closed();
    test_bad_srot_fail_closed();
    test_sweettsens_zero_bypass();
    test_log_line_budget_180b();
    std::printf("v742_tsens_proto: pass=%d fail=%d\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
