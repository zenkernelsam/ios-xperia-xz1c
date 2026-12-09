// SPDX-License-Identifier: BSD-2-Clause
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <unistd.h>
#include "../../gpu/sweetgl/IR3CacheAPI.h"

static std::vector<std::string> g_logs;

extern "C" void sweet_drm_log(const char *fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    g_logs.emplace_back(buf);
}

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

int main() {
    char tmpl[] = "/tmp/ir3_cache_test_XXXXXX";
    char *dir = mkdtemp(tmpl);
    CHECK(dir != nullptr, "mkdtemp succeeded");
    if (!dir) return 1;
    setenv("SWEETGL_PROGRAM_CACHE_DIR", dir, 1);
    unsetenv("SWEETGL_IR3_CACHE_DISABLE");
    unsetenv("SWEETGL_IR3_CACHE_VERBOSE");

    CHECK(sweetgl_ir3_cache_enabled(540), "ir3 cache enabled on GPU 540");
    CHECK(!sweetgl_ir3_cache_enabled(530), "ir3 cache disabled on non-540");

    const char key[] = "backboardd-test-variant-key-v16";
    const unsigned char payload[64] = {0x53, 0x57, 0x45, 0x45, 0x54, 0x16};
    void *out_ptr = nullptr;
    size_t out_bytes = 0;

    // 1) Cold miss
    int rc_miss = sweetgl_ir3_cache_get(key, sizeof(key), &out_ptr, &out_bytes);
    CHECK(rc_miss < 0 && out_ptr == nullptr && out_bytes == 0, "cold get returns miss");

    // 2) Store
    int rc_put = sweetgl_ir3_cache_put(key, sizeof(key), payload, sizeof(payload));
    CHECK(rc_put == 0, "put succeeds on fresh key");

    // 3) Warm get
    int rc_hit = sweetgl_ir3_cache_get(key, sizeof(key), &out_ptr, &out_bytes);
    CHECK(rc_hit == 0 && out_ptr != nullptr && out_bytes == sizeof(payload), "warm get succeeds");
    if (out_ptr) {
        CHECK(std::memcmp(out_ptr, payload, sizeof(payload)) == 0, "warm payload matches");
        std::free(out_ptr);
    }

    // 4) Simulate 1050 accepted hits (exceeding old 128 cap and crossing t=1024 milestone)
    for (int i = 0; i < 1050; ++i) {
        sweetgl_ir3_cache_accepted(3840);
    }

    uint64_t stats[6] = {0};
    sweetgl_ir3_cache_stats(stats);
    CHECK(stats[0] == 1u, "miss counter == 1");
    CHECK(stats[1] == 1050u, "accepted counter == 1050");
    CHECK(stats[2] == 1u, "stored counter == 1");
    CHECK(stats[3] == 0u, "rejected counter == 0");
    CHECK(stats[4] == sizeof(payload), "read bytes matches");
    CHECK(stats[5] == sizeof(payload), "written bytes matches");

    int acc_lines = 0;
    int sto_lines = 0;
    int sum_lines = 0;
    bool saw_t1 = false, saw_t16 = false, saw_t64 = false, saw_t256 = false, saw_t1024 = false;
    for (const auto &s : g_logs) {
        if (s.find("SWEET IR3 CACHE accepted ") != std::string::npos) acc_lines++;
        else if (s.find("SWEET IR3 CACHE stored ") != std::string::npos) sto_lines++;
        else if (s.find("SWEET IR3 CACHE SUMMARY ") != std::string::npos) {
            sum_lines++;
            if (s.find("t=1 ") != std::string::npos) saw_t1 = true;
            if (s.find("t=16 ") != std::string::npos) saw_t16 = true;
            if (s.find("t=64 ") != std::string::npos) saw_t64 = true;
            if (s.find("t=256 ") != std::string::npos) saw_t256 = true;
            if (s.find("t=1024 ") != std::string::npos) saw_t1024 = true;
        }
    }
    // 1 stored line took log_count=0, then 31 accepted lines took log_count=1..31 -> total <= 32
    CHECK(sto_lines == 1, "exactly 1 stored line logged");
    CHECK(acc_lines == 31, "accepted per-event lines capped at 31 (total log_count=32, 4x less spam)");
    CHECK(sum_lines == 5, "all 5 summary milestones emitted (1,16,64,256,1024)");
    CHECK(saw_t1 && saw_t16 && saw_t64 && saw_t256 && saw_t1024, "summary milestones t=1..1024 present");

    // 5) Rejected counter
    sweetgl_ir3_cache_rejected();
    sweetgl_ir3_cache_stats(stats);
    CHECK(stats[3] == 1u, "rejected counter incremented to 1");

    std::printf("test_ir3_cache_summary_asan: pass=%d fail=%d acc_lines=%d sum_lines=%d\n",
                g_pass, g_fail, acc_lines, sum_lines);
    return g_fail == 0 ? 0 : 1;
}
