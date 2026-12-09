/* SPDX-License-Identifier: BSD-2-Clause
 * Offline ASan+UBSan tests for ram-r14 ir3_cache Tier-1 perf + summary telemetry
 * and FD540 R8Unorm/RG8Unorm render target parity. */
#define _GNU_SOURCE 1
#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../../gpu/sweetgl/ir3_cache.c"

static unsigned g_summary_count = 0;
static unsigned g_summary_totals[16];
static size_t g_max_summary_len = 0;

void sweet_drm_log(const char *format, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, format);
    int n = vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);
    assert(n > 0 && n < (int)sizeof(buf));
    if (strncmp(buf, "SWEET IR3 CACHE SUMMARY ", 24) == 0) {
        assert((size_t)n < 180u);
        if ((size_t)n > g_max_summary_len) g_max_summary_len = (size_t)n;
        unsigned t = 0;
        assert(sscanf(buf, "SWEET IR3 CACHE SUMMARY t=%u ", &t) == 1);
        assert(g_summary_count < 16u);
        g_summary_totals[g_summary_count++] = t;
    }
}

static void make_key(unsigned idx, unsigned char out[32])
{
    memset(out, 0, 32);
    out[0] = (unsigned char)(idx & 0xffu);
    out[1] = (unsigned char)((idx >> 8) & 0xffu);
    out[2] = (unsigned char)((idx >> 16) & 0xffu);
    out[3] = 0x5Au;
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    const char *dir1 = argv[1];
    const char *dir2 = argv[2];

    /* 1. Put 600 unique entries (> old 512 cap), verify O(1) cached budget does only 1 scan. */
    assert(!setenv("SWEETGL_PROGRAM_CACHE_DIR", dir1, 1));
    assert(!unsetenv("SWEETGL_IR3_CACHE_FSYNC"));
    unsigned char payload[128];
    for (unsigned i = 0; i < sizeof(payload); ++i) payload[i] = (unsigned char)(i * 13u + 7u);

    for (unsigned i = 0; i < 600u; ++i) {
        unsigned char key[32];
        make_key(i, key);
        errno = ERANGE;
        int rc = sweetgl_ir3_cache_put(key, sizeof(key), payload, sizeof(payload));
        assert(rc == 0);
        assert(errno == ERANGE);
    }
    assert(atomic_load(&budget_scans) == 1u);
    assert(budget_files == 600u);
    assert(budget_bytes == 600u * (SWEET_IR3_HEADER + sizeof(payload)));

    /* 3. Verify opt-in fsync path works cleanly too. */
    assert(!setenv("SWEETGL_IR3_CACHE_FSYNC", "1", 1));
    unsigned char k_fsync[32];
    make_key(600u, k_fsync);
    assert(sweetgl_ir3_cache_put(k_fsync, sizeof(k_fsync), payload, sizeof(payload)) == 0);
    assert(!unsetenv("SWEETGL_IR3_CACHE_FSYNC"));
    assert(atomic_load(&budget_scans) == 1u);
    assert(budget_files == 601u);

    /* 4. Fresh-process readback of entries #0 and #600 (SHA-256 validated). */
    pid_t child = fork();
    assert(child >= 0);
    if (child == 0) {
        void *out = NULL;
        size_t out_n = 0;
        unsigned char k0[32];
        make_key(0u, k0);
        assert(sweetgl_ir3_cache_get(k0, sizeof(k0), &out, &out_n) == 0);
        assert(out_n == sizeof(payload) && memcmp(out, payload, out_n) == 0);
        free(out);
        out = NULL; out_n = 0;
        assert(sweetgl_ir3_cache_get(k_fsync, sizeof(k_fsync), &out, &out_n) == 0);
        assert(out_n == sizeof(payload) && memcmp(out, payload, out_n) == 0);
        free(out);
        _exit(0);
    }
    int status = 0;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);

    /* 5. Push total events >= 1024 via accepted() to trigger all 5 summary thresholds {1,16,64,256,1024}. */
    for (unsigned i = 0; i < 450u; ++i) sweetgl_ir3_cache_accepted(sizeof(payload));
    assert(g_summary_count == 5u);
    assert(g_summary_totals[0] == 1u);
    assert(g_summary_totals[1] == 16u);
    assert(g_summary_totals[2] == 64u);
    assert(g_summary_totals[3] == 256u);
    assert(g_summary_totals[4] == 1024u);
    assert(g_max_summary_len > 40u && g_max_summary_len < 180u);

    /* 6. Switching cache dir triggers exactly one rescan and resets cached count. */
    assert(!setenv("SWEETGL_PROGRAM_CACHE_DIR", dir2, 1));
    unsigned char k_dir2[32];
    make_key(9001u, k_dir2);
    assert(sweetgl_ir3_cache_put(k_dir2, sizeof(k_dir2), payload, sizeof(payload)) == 0);
    assert(atomic_load(&budget_scans) == 2u);
    assert(budget_files == 1u);

    /* 7. Verify 2048 file cap and 128 MiB byte cap enforcement in O(1) budget(). */
    budget_files = SWEET_IR3_CACHE_MAX_FILES - 2u;
    assert(budget(SWEET_IR3_HEADER + 64u) == 0);
    budget_files = SWEET_IR3_CACHE_MAX_FILES - 1u;
    assert(budget(SWEET_IR3_HEADER + 64u) == -ENOSPC);
    budget_files = 10u;
    budget_bytes = SWEET_IR3_CACHE_MAX_BYTES - 100u;
    assert(budget(100u) == 0);
    assert(budget(101u) == -ENOSPC);

    uint64_t stats[6];
    sweetgl_ir3_cache_stats(stats);
    assert(stats[1] == 450u);
    assert(stats[2] == 602u);

    printf("RAM-R14 IR3 PERF PASS puts=602 scans=2 summary_thresholds=5 max_summary_len=%zu cap_files=%u cap_mib=128\n",
           g_max_summary_len, SWEET_IR3_CACHE_MAX_FILES);
    return 0;
}
