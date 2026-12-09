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
    const char *cfg_path = (argc > 1) ? argv[1] : "gpu/compat/gallium.cfg.stage6";

    FILE *fp = std::fopen(cfg_path, "rb");
    CHECK(fp != nullptr, "gallium.cfg.stage6 opens for read");
    long fsize = 0;
    if (fp) {
        std::fseek(fp, 0, SEEK_END);
        fsize = std::ftell(fp);
        std::fclose(fp);
    }
    CHECK(fsize > 0 && static_cast<size_t>(fsize) <= SWEET_GALLIUM_CFG_MAX_BYTES,
          "gallium.cfg.stage6 size <= 4096 B");

    SweetGalliumConfig cfg{};
    int rc = sweet_gallium_cfg_load(cfg_path, &cfg);
    CHECK(rc == SWEET_GCFG_OK, "sweet_gallium_cfg_load returns SWEET_GCFG_OK");
    CHECK(cfg.file_present, "file_present == true");
    CHECK(cfg.version == 1u, "version == 1");
    CHECK(cfg.has_default_backend && !cfg.default_backend_gallium, "default_backend == gles");
    CHECK(cfg.proc_count == 32u, "proc_count == 32 (exact kernel cap 32/32)");

    const char *expected_32[32] = {
        /* Stage 3/4 (9) */
        "AegirPoster", "PosterBoard", "CollectionsPoster", "PaperBoard",
        "SpringBoard", "Preferences", "MobileSafari", "MobileSlideShow", "Camera",
        /* Stage 5 (19) */
        "MobileSMS", "MobileMail", "MobileCal", "MobileNotes", "MobileTimer",
        "Calculator", "Contacts", "Weather", "Maps", "Files",
        "Tips", "Reminders", "Stocks", "Compass", "VoiceMemos",
        "Health", "Books", "Music", "AppStore",
        /* Stage 6 (4) */
        "MobilePhone", "Freeform", "Passbook", "Shortcuts"
    };

    for (size_t i = 0; i < 32u; ++i) {
        const char *p = expected_32[i];
        CHECK(std::strlen(p) <= SWEET_GALLIUM_CFG_MAX_NAME_LEN, "proc name <= 63 B");
        CHECK(sweet_gallium_cfg_contains_proc(&cfg, p), "cfg contains expected Stage 6 proc");
        CHECK(sweet_gallium_cfg_process_allowed(p, cfg_path), "process_allowed == true for Stage 6 proc");
    }

    const char *disallowed[] = {
        "launchd", "xpcproxy", "amfid", "ReportCrash", "cloudd",
        "backboardd", "bluetoothd", "mediaserverd", "FaceTime",
        "Measure", "Magnifier", "News", "TV", "Podcasts",
        "Home", "FindMy", "Translate", "Fitness", "Bridge",
        "", "*", "../SpringBoard", "MobilePhone "
    };
    for (size_t i = 0; i < sizeof(disallowed) / sizeof(disallowed[0]); ++i) {
        const char *p = disallowed[i];
        CHECK(!sweet_gallium_cfg_contains_proc(&cfg, p), "cfg excludes non-allowlisted proc");
        CHECK(!sweet_gallium_cfg_process_allowed(p, cfg_path), "process_allowed == false for non-allowlisted proc");
    }

    /* Verify fail-closed behavior at 33 processes (matching kernel SWEET_GALLIUM_ENV_MAX_PROCS=32). */
    std::string over_buf = "version=1\ndefault_backend=gles\n";
    for (int i = 0; i < 33; ++i) {
        over_buf += "Proc" + std::to_string(i) + "\n";
    }
    SweetGalliumConfig over_cfg{};
    int over_rc = sweet_gallium_cfg_parse_buffer(over_buf.data(), over_buf.size(), &over_cfg);
    CHECK(over_rc == SWEET_GCFG_ERR_TOO_LARGE, "33 procs returns SWEET_GCFG_ERR_TOO_LARGE (fail-closed)");

    std::printf("gallium_cfg_stage6_verify: file_bytes=%ld procs=%u pass=%d fail=%d\n",
                fsize, cfg.proc_count, g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
