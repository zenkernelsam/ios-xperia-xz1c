/* SPDX-License-Identifier: BSD-2-Clause
 * v742 F1 Non-Frozen Peripheral Prototype Core:
 *   LilacThermalService — MSM8998 TSENS v2.3.x Strictly Read-Only MMIO Telemetry
 *   Architecture mirrors v741 F2 (LilacHallSensorService GPIO124 read-only MMIO).
 *
 * Device-tree verified against repository dtb.img (Sony Xperia XZ1 Compact / lilac):
 *   - tsens@10aa000 (TSENS0): reg = <0x010aa000 0x2000> (SROT=0x010aa000, TM=0x010ab000)
 *       12 sensors, hw_id = {0, 1, 2, 3, 4, 7, 8, 9, 10, 11, 12, 13}
 *       (1..4 CPU silver, 7..10 CPU gold, 12 gpu_1/kgsl-3d0, 13 gpu)
 *   - tsens@10ad000 (TSENS1): reg = <0x010ad000 0x2000> (SROT=0x010ad000, TM=0x010ae000)
 *       8 sensors,  hw_id = {0, 1, 3, 4, 5, 6, 7, 2}
 *       (client-id 14..21: modem_dsp, hvx, camera, multi_media_ss, modem, pop_mem)
 *   - scaling-factor = 10 (deci-Celsius; mC = sign_extend12(LAST_TEMP) * 100)
 *
 * Hard Safety Invariants:
 *   1. 100% READ-ONLY MMIO: zero writes to any TSENS SROT or TM register.
 *   2. Zero touches to frozen objects (SweetGPU.cpp / allocator / SCM / PON / RPC / VM).
 *   3. Boot-arg bypass: sweettsens=0 disables MMIO mapping and polling cleanly.
 *   4. VALID bit (TM_Sn_STATUS bit 21) == 0 samples are strictly discarded.
 *   5. Out-of-bounds temperatures (< -20.0 C or > +135.0 C) or invalid SROT state
 *      increment bad_streak; 3 consecutive faults trigger fail-closed stop.
 *   6. Single-line kernel telemetry log strictly <= 180 bytes.
 */
#ifndef LILAC_TSENS_CORE_H
#define LILAC_TSENS_CORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#if !defined(KERNEL) && !defined(XNU_KERNEL_PRIVATE)
#include <stdio.h>
#else
#include <libkern/libkern.h>
#endif
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    /* Physical base addresses & mapping size from lilac dtb.img */
    LILAC_V742_TSENS0_PA            = 0x010aa000u,
    LILAC_V742_TSENS1_PA            = 0x010ad000u,
    LILAC_V742_TSENS_MAP_SIZE       = 0x2000u, /* 4KiB SROT + 4KiB TM */

    /* SROT page offsets (base + 0x0000) */
    LILAC_V742_TSENS_SROT_HW_VER    = 0x0000u,
    LILAC_V742_TSENS_SROT_CTRL      = 0x0004u,
    LILAC_V742_TSENS_HW_VER_MAJOR_SHIFT = 28u,
    LILAC_V742_TSENS_HW_VER_MAJOR_MASK  = 0xfu,
    LILAC_V742_TSENS_HW_VER_MINOR_SHIFT = 16u,
    LILAC_V742_TSENS_HW_VER_MINOR_MASK  = 0xfffu,
    LILAC_V742_TSENS_CTRL_EN_BIT        = (1u << 0),
    LILAC_V742_TSENS_CTRL_SENSOR_SHIFT  = 3u,
    LILAC_V742_TSENS_CTRL_TEMP_FMT_BIT  = (1u << 21), /* 1 = deci-Celsius */

    /* TM page offsets (base + 0x1000) */
    LILAC_V742_TSENS_TM_OFF             = 0x1000u,
    LILAC_V742_TSENS_TM_SN_STATUS_BASE  = 0x10a0u, /* + 4 * hw_id */
    LILAC_V742_TSENS_TM_TRDY_OFF        = 0x10e4u,

    /* TM_Sn_STATUS bitfields (Qualcomm TSENS v2 / drivers/thermal/qcom/tsens-v2.c) */
    LILAC_V742_TSENS_LAST_TEMP_MASK     = 0x00000fffu, /* bits[11:0] signed 12-bit deci-C */
    LILAC_V742_TSENS_LAST_TEMP_SIGN     = 0x00000800u, /* bit[11] */
    LILAC_V742_TSENS_VALID_BIT          = (1u << 21),  /* bit[21] */

    /* Sensor topology from lilac dtb.img */
    LILAC_V742_TSENS0_COUNT         = 12u,
    LILAC_V742_TSENS1_COUNT         = 8u,
    LILAC_V742_TSENS_TOTAL_ZONES    = 20u,

    /* Safety bounds & cadence */
    LILAC_V742_TSENS_MIN_VALID_DC   = -200,  /* -20.0 C */
    LILAC_V742_TSENS_MAX_VALID_DC   = 1350,  /* +135.0 C */
    LILAC_V742_TSENS_POLL_MS        = 1000u, /* 1 Hz read-only poll */
    LILAC_V742_TSENS_LOG_EVERY_N    = 10u,   /* periodic log every 10s */
    LILAC_V742_TSENS_LOG_DELTA_DC   = 20,    /* or >= 2.0 C delta */
    LILAC_V742_TSENS_MAX_BAD_STREAK = 3u,    /* fail-closed after 3 consecutive faults */
    LILAC_V742_TSENS_LINE_MAX       = 180u   /* hard single-line log cap */
};

enum lilac_v742_tsens_rc {
    LILAC_V742_TSENS_OK       = 0,
    LILAC_V742_TSENS_BYPASSED = 1,
    LILAC_V742_TSENS_NO_VALID = -1,
    LILAC_V742_TSENS_BAD_HW   = -2,
    LILAC_V742_TSENS_OOB      = -3,
    LILAC_V742_TSENS_STOPPED  = -4
};

/* Read-only MMIO callback: MUST NEVER write to hardware. Returns 0 on success. */
struct lilac_v742_tsens_ops {
    int (*read32)(void *ctx, uint32_t controller_idx, uint32_t offset, uint32_t *out);
};

struct lilac_v742_tsens_zone {
    uint8_t  controller; /* 0 = TSENS0 (0x010aa000), 1 = TSENS1 (0x010ad000) */
    uint8_t  hw_id;      /* register index in TM_Sn_STATUS */
    uint8_t  client_id;  /* lilac.dts qcom,client-id (0..21) */
    uint8_t  group;      /* 0 = other, 1 = cpu, 2 = gpu */
};

enum {
    LILAC_V742_TSENS_GRP_OTHER = 0u,
    LILAC_V742_TSENS_GRP_CPU   = 1u,
    LILAC_V742_TSENS_GRP_GPU   = 2u
};

/* Exact 20-sensor topology from lilac dtb.img (tsens@10aa000 + tsens@10ad000). */
static const struct lilac_v742_tsens_zone kLilacV742TsensZones[LILAC_V742_TSENS_TOTAL_ZONES] = {
    /* TSENS0 (0x010aa000): 12 sensors */
    { 0u,  0u,  0u, LILAC_V742_TSENS_GRP_OTHER },
    { 0u,  1u,  1u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU silver 0 */
    { 0u,  2u,  2u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU silver 1 */
    { 0u,  3u,  3u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU silver 2 */
    { 0u,  4u,  4u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU silver 3 */
    { 0u,  7u,  7u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU gold 0 */
    { 0u,  8u,  8u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU gold 1 */
    { 0u,  9u,  9u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU gold 2 */
    { 0u, 10u, 10u, LILAC_V742_TSENS_GRP_CPU   }, /* CPU gold 3 */
    { 0u, 11u, 11u, LILAC_V742_TSENS_GRP_OTHER },
    { 0u, 12u, 12u, LILAC_V742_TSENS_GRP_GPU   }, /* gpu_1 (kgsl-3d0) */
    { 0u, 13u, 13u, LILAC_V742_TSENS_GRP_GPU   }, /* gpu */
    /* TSENS1 (0x010ad000): 8 sensors */
    { 1u,  0u, 14u, LILAC_V742_TSENS_GRP_OTHER },
    { 1u,  1u, 15u, LILAC_V742_TSENS_GRP_OTHER }, /* modem_dsp */
    { 1u,  3u, 16u, LILAC_V742_TSENS_GRP_OTHER },
    { 1u,  4u, 17u, LILAC_V742_TSENS_GRP_OTHER }, /* hvx */
    { 1u,  5u, 18u, LILAC_V742_TSENS_GRP_OTHER }, /* camera */
    { 1u,  6u, 19u, LILAC_V742_TSENS_GRP_OTHER }, /* multi_media_ss */
    { 1u,  7u, 20u, LILAC_V742_TSENS_GRP_OTHER }, /* modem */
    { 1u,  2u, 21u, LILAC_V742_TSENS_GRP_OTHER }, /* pop_mem */
};

struct lilac_v742_tsens_state {
    bool     enabled;          /* false when sweettsens=0 */
    bool     bypassed;
    bool     stopped;          /* fail-closed latched */
    bool     has_valid;
    bool     has_logged;
    uint32_t s0_hw_ver;
    uint32_t s1_hw_ver;
    uint32_t s0_ctrl;
    uint32_t s1_ctrl;
    uint32_t valid_zones;
    uint32_t poll_ok;
    uint32_t invalid_samples;  /* VALID=0 discarded samples */
    uint32_t oob_samples;      /* out-of-range samples */
    uint32_t bad_streak;
    int32_t  cpu_max_dc;       /* deci-Celsius (0.1 C) */
    int32_t  gpu_max_dc;       /* deci-Celsius (0.1 C) */
    int32_t  soc_max_dc;       /* deci-Celsius (0.1 C) */
    int32_t  last_logged_max_dc;
    uint32_t polls_since_log;
    bool     zone_valid[LILAC_V742_TSENS_TOTAL_ZONES];
    int32_t  zone_temp_mc[LILAC_V742_TSENS_TOTAL_ZONES];
};

static inline void
lilac_v742_tsens_init(struct lilac_v742_tsens_state *st, bool enabled)
{
    if (!st) return;
    memset(st, 0, sizeof(*st));
    st->enabled = enabled;
    if (!enabled) {
        st->bypassed = true;
        st->stopped = true;
    }
}

/* Sign-extend 12-bit two's-complement deci-Celsius reading from TM_Sn_STATUS[11:0]. */
static inline int32_t
lilac_v742_tsens_decode_dc(uint32_t status_reg)
{
    uint32_t raw = status_reg & LILAC_V742_TSENS_LAST_TEMP_MASK;
    if (raw & LILAC_V742_TSENS_LAST_TEMP_SIGN) {
        return (int32_t)(raw | ~LILAC_V742_TSENS_LAST_TEMP_MASK);
    }
    return (int32_t)raw;
}

/* Convert deci-Celsius (scaling-factor=10) to milli-Celsius. */
static inline int32_t
lilac_v742_tsens_dc_to_mc(int32_t deci_c)
{
    return deci_c * 100;
}

static inline bool
lilac_v742_tsens_ctrl_ok(uint32_t hw_ver, uint32_t ctrl)
{
    uint32_t major = (hw_ver >> LILAC_V742_TSENS_HW_VER_MAJOR_SHIFT) &
                     LILAC_V742_TSENS_HW_VER_MAJOR_MASK;
    if (major < 2u || major == 0xfu) {
        return false;
    }
    if ((ctrl & LILAC_V742_TSENS_CTRL_EN_BIT) == 0u) {
        return false;
    }
    if ((ctrl & LILAC_V742_TSENS_CTRL_TEMP_FMT_BIT) == 0u) {
        return false;
    }
    return true;
}

static inline enum lilac_v742_tsens_rc
lilac_v742_tsens_record_fault(struct lilac_v742_tsens_state *st, enum lilac_v742_tsens_rc fault_rc)
{
    st->bad_streak++;
    if (st->bad_streak >= LILAC_V742_TSENS_MAX_BAD_STREAK) {
        st->stopped = true;
        return LILAC_V742_TSENS_STOPPED;
    }
    return fault_rc;
}

/*
 * Perform one strictly read-only poll across TSENS0 (12 zones) and TSENS1 (8 zones).
 * - If sweettsens=0: returns BYPASSED with 0 MMIO reads.
 * - If fail-closed stopped: returns STOPPED with 0 MMIO reads.
 * - VALID=0 readings are discarded without updating that zone's temperature.
 * - Any OOB temperature (< -20.0 C or > +135.0 C) or invalid SROT state increments
 *   bad_streak; 3 consecutive faults latch stopped=true (fail-closed).
 */
static inline enum lilac_v742_tsens_rc
lilac_v742_tsens_poll_step(struct lilac_v742_tsens_state *st,
    const struct lilac_v742_tsens_ops *ops, void *ctx)
{
    if (!st) return LILAC_V742_TSENS_BAD_HW;
    if (st->bypassed) return LILAC_V742_TSENS_BYPASSED;
    if (st->stopped) return LILAC_V742_TSENS_STOPPED;
    if (!ops || !ops->read32) {
        return lilac_v742_tsens_record_fault(st, LILAC_V742_TSENS_BAD_HW);
    }

    uint32_t ver[2] = { 0u, 0u };
    uint32_t ctrl[2] = { 0u, 0u };
    bool ctrl_ok[2] = { false, false };

    for (uint32_t c = 0u; c < 2u; ++c) {
        if (ops->read32(ctx, c, LILAC_V742_TSENS_SROT_HW_VER, &ver[c]) == 0 &&
            ops->read32(ctx, c, LILAC_V742_TSENS_SROT_CTRL, &ctrl[c]) == 0 &&
            lilac_v742_tsens_ctrl_ok(ver[c], ctrl[c])) {
            ctrl_ok[c] = true;
        }
    }
    st->s0_hw_ver = ver[0];
    st->s1_hw_ver = ver[1];
    st->s0_ctrl = ctrl[0];
    st->s1_ctrl = ctrl[1];

    if (!ctrl_ok[0] && !ctrl_ok[1]) {
        return lilac_v742_tsens_record_fault(st, LILAC_V742_TSENS_BAD_HW);
    }

    uint32_t valid_cnt = 0u;
    uint32_t oob_cnt = 0u;
    bool have_cpu = false, have_gpu = false, have_soc = false;
    int32_t cpu_max = LILAC_V742_TSENS_MIN_VALID_DC;
    int32_t gpu_max = LILAC_V742_TSENS_MIN_VALID_DC;
    int32_t soc_max = LILAC_V742_TSENS_MIN_VALID_DC;

    for (uint32_t i = 0u; i < LILAC_V742_TSENS_TOTAL_ZONES; ++i) {
        const struct lilac_v742_tsens_zone *z = &kLilacV742TsensZones[i];
        if (!ctrl_ok[z->controller]) {
            continue;
        }
        uint32_t en_bit = 1u << (LILAC_V742_TSENS_CTRL_SENSOR_SHIFT + z->hw_id);
        if ((ctrl[z->controller] & en_bit) == 0u) {
            continue;
        }
        uint32_t status = 0u;
        uint32_t off = LILAC_V742_TSENS_TM_SN_STATUS_BASE + (4u * (uint32_t)z->hw_id);
        if (ops->read32(ctx, z->controller, off, &status) != 0) {
            st->invalid_samples++;
            continue;
        }
        if ((status & LILAC_V742_TSENS_VALID_BIT) == 0u) {
            /* VALID=0: strictly discard sample without overwriting previous valid value. */
            st->invalid_samples++;
            continue;
        }
        int32_t dc = lilac_v742_tsens_decode_dc(status);
        if (dc < LILAC_V742_TSENS_MIN_VALID_DC || dc > LILAC_V742_TSENS_MAX_VALID_DC) {
            st->oob_samples++;
            oob_cnt++;
            continue;
        }
        st->zone_valid[i] = true;
        st->zone_temp_mc[i] = lilac_v742_tsens_dc_to_mc(dc);
        valid_cnt++;
        if (!have_soc || dc > soc_max) { soc_max = dc; have_soc = true; }
        if (z->group == LILAC_V742_TSENS_GRP_CPU && (!have_cpu || dc > cpu_max)) {
            cpu_max = dc;
            have_cpu = true;
        }
        if (z->group == LILAC_V742_TSENS_GRP_GPU && (!have_gpu || dc > gpu_max)) {
            gpu_max = dc;
            have_gpu = true;
        }
    }

    if (oob_cnt > 0u) {
        return lilac_v742_tsens_record_fault(st, LILAC_V742_TSENS_OOB);
    }
    if (valid_cnt == 0u) {
        return lilac_v742_tsens_record_fault(st, LILAC_V742_TSENS_NO_VALID);
    }

    st->bad_streak = 0u;
    st->valid_zones = valid_cnt;
    st->poll_ok++;
    st->polls_since_log++;
    st->has_valid = true;
    st->soc_max_dc = soc_max;
    if (have_cpu) st->cpu_max_dc = cpu_max;
    if (have_gpu) st->gpu_max_dc = gpu_max;
    return LILAC_V742_TSENS_OK;
}

static inline bool
lilac_v742_tsens_should_log(struct lilac_v742_tsens_state *st)
{
    if (!st || !st->has_valid) return false;
    int32_t diff = st->soc_max_dc - st->last_logged_max_dc;
    if (diff < 0) diff = -diff;
    if (!st->has_logged ||
        st->polls_since_log >= LILAC_V742_TSENS_LOG_EVERY_N ||
        diff >= LILAC_V742_TSENS_LOG_DELTA_DC) {
        st->has_logged = true;
        st->last_logged_max_dc = st->soc_max_dc;
        st->polls_since_log = 0u;
        return true;
    }
    return false;
}

/* Format single-line SWEET TSENS telemetry strictly <= 180 bytes (incl. NUL). */
static inline size_t
lilac_v742_tsens_format_line(const struct lilac_v742_tsens_state *st,
    char out[LILAC_V742_TSENS_LINE_MAX])
{
    if (!out) return 0u;
    if (!st) {
        int n = snprintf(out, LILAC_V742_TSENS_LINE_MAX, "SWEET TSENS V742: ok=0 err=null");
        return (n > 0) ? (size_t)((n < (int)LILAC_V742_TSENS_LINE_MAX) ? n : (int)(LILAC_V742_TSENS_LINE_MAX - 1u)) : 0u;
    }
    int n = 0;
    if (st->bypassed) {
        n = snprintf(out, LILAC_V742_TSENS_LINE_MAX,
            "SWEET TSENS V742: bypassed=1 arg=sweettsens=0");
    } else if (st->stopped) {
        n = snprintf(out, LILAC_V742_TSENS_LINE_MAX,
            "SWEET TSENS V742: stopped=1 streak=%u inv=%u oob=%u s0=%08x s1=%08x",
            st->bad_streak, st->invalid_samples, st->oob_samples, st->s0_ctrl, st->s1_ctrl);
    } else {
        int32_t c = st->cpu_max_dc;
        int32_t g = st->gpu_max_dc;
        int32_t m = st->soc_max_dc;
        const char *cs = (c < 0) ? "-" : "";
        const char *gs = (g < 0) ? "-" : "";
        const char *ms = (m < 0) ? "-" : "";
        uint32_t ca = (uint32_t)((c < 0) ? -c : c);
        uint32_t ga = (uint32_t)((g < 0) ? -g : g);
        uint32_t ma = (uint32_t)((m < 0) ? -m : m);
        uint32_t s0_maj = (st->s0_hw_ver >> LILAC_V742_TSENS_HW_VER_MAJOR_SHIFT) & LILAC_V742_TSENS_HW_VER_MAJOR_MASK;
        uint32_t s0_min = (st->s0_hw_ver >> LILAC_V742_TSENS_HW_VER_MINOR_SHIFT) & LILAC_V742_TSENS_HW_VER_MINOR_MASK;
        uint32_t s1_maj = (st->s1_hw_ver >> LILAC_V742_TSENS_HW_VER_MAJOR_SHIFT) & LILAC_V742_TSENS_HW_VER_MAJOR_MASK;
        uint32_t s1_min = (st->s1_hw_ver >> LILAC_V742_TSENS_HW_VER_MINOR_SHIFT) & LILAC_V742_TSENS_HW_VER_MINOR_MASK;
        n = snprintf(out, LILAC_V742_TSENS_LINE_MAX,
            "SWEET TSENS V742: ok=1 v=%u/%u cpu=%s%u.%u gpu=%s%u.%u max=%s%u.%u hw=%u.%u/%u.%u poll=%u inv=%u oob=%u",
            st->valid_zones, (unsigned)LILAC_V742_TSENS_TOTAL_ZONES,
            cs, ca / 10u, ca % 10u,
            gs, ga / 10u, ga % 10u,
            ms, ma / 10u, ma % 10u,
            s0_maj, s0_min, s1_maj, s1_min,
            st->poll_ok, st->invalid_samples, st->oob_samples);
    }
    if (n <= 0) {
        out[0] = '\0';
        return 0u;
    }
    return (size_t)((n < (int)LILAC_V742_TSENS_LINE_MAX) ? n : (int)(LILAC_V742_TSENS_LINE_MAX - 1u));
}

#ifdef __cplusplus
}
#endif

#endif /* LILAC_TSENS_CORE_H */
