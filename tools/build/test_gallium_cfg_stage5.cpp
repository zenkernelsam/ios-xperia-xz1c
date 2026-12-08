#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../../gpu/metal/MetalGalliumConfig.h"

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

int main(int argc, char **argv) {
    const char *cfg_path = (argc > 1) ? argv[1] : "gpu/compat/gallium.cfg.stage5";

    /* Verify raw file size <= 4096 B */
    FILE *fp = std::fopen(cfg_path, "rb");
    CHECK(fp != nullptr, "gallium.cfg.stage5 opens for read");
    long fsize = 0;
    if (fp) {
        std::fseek(fp, 0, SEEK_END);
        fsize = std::ftell(fp);
        std::fclose(fp);
    }
    CHECK(fsize > 0 && static_cast<size_t>(fsize) <= SWEET_GALLIUM_CFG_MAX_BYTES,
          "gallium.cfg.stage5 size <= 4096 B");

    SweetGalliumConfig cfg{};
    int rc = sweet_gallium_cfg_load(cfg_path, &cfg);
    CHECK(rc == SWEET_GCFG_OK, "sweet_gallium_cfg_load returns SWEET_GCFG_OK");
    CHECK(cfg.file_present, "file_present == true");
    CHECK(cfg.version == 1u, "version == 1");
    CHECK(cfg.has_default_backend && !cfg.default_backend_gallium, "default_backend == gles");
    CHECK(cfg.proc_count == 28u, "proc_count == 28 (<= 32)");

    const char *expected_28[28] = {
        /* Stage 3/4 (9) */
        "AegirPoster", "PosterBoard", "CollectionsPoster", "PaperBoard",
        "SpringBoard", "Preferences", "MobileSafari", "MobileSlideShow", "Camera",
        /* Stage 5 built-in apps (19) */
        "MobileSMS", "MobileMail", "MobileCal", "MobileNotes", "MobileTimer",
        "Calculator", "Contacts", "Weather", "Maps", "Files",
        "Tips", "Reminders", "Stocks", "Compass", "VoiceMemos",
        "Health", "Books", "Music", "AppStore"
    };

    for (size_t i = 0; i < 28u; ++i) {
        const char *p = expected_28[i];
        CHECK(std::strlen(p) <= SWEET_GALLIUM_CFG_MAX_NAME_LEN, "proc name <= 63 B");
        CHECK(sweet_gallium_cfg_contains_proc(&cfg, p), "cfg contains expected Stage 5 proc");
        CHECK(sweet_gallium_cfg_process_allowed(p, cfg_path), "process_allowed == true for Stage 5 proc");
    }

    const char *disallowed[] = {
        "launchd", "xpcproxy", "amfid", "ReportCrash", "cloudd",
        "backboardd", "bluetoothd", "mediaserverd", "SpringBoard2",
        "MobileSafari.app", "", "*", "../SpringBoard", "AegirPoster "
    };
    for (size_t i = 0; i < sizeof(disallowed) / sizeof(disallowed[0]); ++i) {
        const char *p = disallowed[i];
        CHECK(!sweet_gallium_cfg_contains_proc(&cfg, p), "cfg excludes non-allowlisted proc");
        CHECK(!sweet_gallium_cfg_process_allowed(p, cfg_path), "process_allowed == false for non-allowlisted proc");
    }

    std::printf("gallium_cfg_stage5_verify: file_bytes=%ld procs=%u pass=%d fail=%d\n",
                fsize, cfg.proc_count, g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
