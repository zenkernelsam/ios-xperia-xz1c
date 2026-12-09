// SPDX-License-Identifier: BSD-2-Clause
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "../../gpu/metal/MetalGalliumConfig.h"

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

int main(int argc, char **argv) {
    const char *cfg_path = (argc > 1) ? argv[1] : "gpu/compat/gallium.cfg.stage7";

    FILE *fp = std::fopen(cfg_path, "rb");
    CHECK(fp != nullptr, "gallium.cfg.stage7 opens for read");
    long fsize = 0;
    if (fp) {
        std::fseek(fp, 0, SEEK_END);
        fsize = std::ftell(fp);
        std::fclose(fp);
    }
    CHECK(fsize > 0 && static_cast<size_t>(fsize) <= SWEET_GALLIUM_CFG_MAX_BYTES,
          "gallium.cfg.stage7 size <= 4096 B");

    SweetGalliumConfig cfg{};
    int rc = sweet_gallium_cfg_load(cfg_path, &cfg);
    CHECK(rc == SWEET_GCFG_OK, "sweet_gallium_cfg_load returns SWEET_GCFG_OK");
    CHECK(cfg.file_present, "file_present == true");
    CHECK(cfg.version == 1u, "version == 1");
    CHECK(cfg.has_default_backend && !cfg.default_backend_gallium, "default_backend == gles");
    CHECK(cfg.proc_count == 48u, "proc_count == 48 (<= 64 cap)");

    const char *expected_48[48] = {
        /* Stage 3/4 (9) */
        "AegirPoster", "PosterBoard", "CollectionsPoster", "PaperBoard",
        "SpringBoard", "Preferences", "MobileSafari", "MobileSlideShow", "Camera",
        /* Stage 5 (19) */
        "MobileSMS", "MobileMail", "MobileCal", "MobileNotes", "MobileTimer",
        "Calculator", "Contacts", "Weather", "Maps", "Files",
        "Tips", "Reminders", "Stocks", "Compass", "VoiceMemos",
        "Health", "Books", "Music", "AppStore",
        /* Stage 6 (4) */
        "MobilePhone", "Freeform", "Passbook", "Shortcuts",
        /* Stage 7A (12) */
        "FaceTime", "News", "TV", "Podcasts", "FindMy", "Home",
        "MobileStore", "Fitness", "Bridge", "Translate", "Measure", "Magnifier",
        /* Stage 7B (4) */
        "WeatherPoster", "GradientPosterExtension", "PhotosPosterProvider", "CalendarWidgetExtension"
    };

    for (size_t i = 0; i < 48u; ++i) {
        const char *p = expected_48[i];
        CHECK(std::strlen(p) <= SWEET_GALLIUM_CFG_MAX_NAME_LEN, "proc name <= 63 B");
        CHECK(sweet_gallium_cfg_contains_proc(&cfg, p), "cfg contains expected Stage 7 proc");
        CHECK(sweet_gallium_cfg_process_allowed(p, cfg_path), "process_allowed == true for Stage 7 proc");
    }

    const char *disallowed[] = {
        "launchd", "xpcproxy", "amfid", "ReportCrash", "cloudd",
        "backboardd", "bluetoothd", "mediaserverd", "assetsd",
        "fairplayd.H2", "KonaSynthesizer", "MacinTalkAUSP",
        "", "*", "../SpringBoard", "MobilePhone ", "FaceTime.app"
    };
    for (size_t i = 0; i < sizeof(disallowed) / sizeof(disallowed[0]); ++i) {
        const char *p = disallowed[i];
        CHECK(!sweet_gallium_cfg_contains_proc(&cfg, p), "cfg excludes non-allowlisted proc");
        CHECK(!sweet_gallium_cfg_process_allowed(p, cfg_path), "process_allowed == false for non-allowlisted proc");
    }

    /* Backward compatibility: Stage 6 (32 procs) still parses cleanly under 64u cap. */
    SweetGalliumConfig s6_cfg{};
    int s6_rc = sweet_gallium_cfg_load("gpu/compat/gallium.cfg.stage6", &s6_cfg);
    CHECK(s6_rc == SWEET_GCFG_OK && s6_cfg.proc_count == 32u,
          "gallium.cfg.stage6 backward-compatible with 32 procs");

    /* Verify exact 64-proc boundary passes and 65th proc fails closed (SWEET_GCFG_ERR_TOO_LARGE). */
    std::string max_buf = "version=1\ndefault_backend=gles\n";
    for (int i = 0; i < 64; ++i) {
        max_buf += "Proc" + std::to_string(i) + "\n";
    }
    SweetGalliumConfig max_cfg{};
    int max_rc = sweet_gallium_cfg_parse_buffer(max_buf.data(), max_buf.size(), &max_cfg);
    CHECK(max_rc == SWEET_GCFG_OK && max_cfg.proc_count == 64u,
          "64 procs accepted at exact SWEET_GALLIUM_CFG_MAX_PROCS=64 boundary");

    std::string over_buf = max_buf + "Proc64\n";
    SweetGalliumConfig over_cfg{};
    int over_rc = sweet_gallium_cfg_parse_buffer(over_buf.data(), over_buf.size(), &over_cfg);
    CHECK(over_rc == SWEET_GCFG_ERR_TOO_LARGE,
          "65 procs returns SWEET_GCFG_ERR_TOO_LARGE (fail-closed)");

    std::printf("gallium_cfg_stage7_verify: file_bytes=%ld procs=%u pass=%d fail=%d\n",
                fsize, cfg.proc_count, g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
