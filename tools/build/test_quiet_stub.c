/* SPDX-License-Identifier: BSD-2-Clause
 * Host ASan/UBSan unit tests for quiet_stub.c (fail-closed, bounds, logging,
 * basename extraction, errno preservation, default allowlist).
 */
#ifdef __APPLE__
#define _DARWIN_C_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L
#define LILAC_QUIET_STUB_HOST_TEST 1
#include "../../gpu/compat/quiet_stub.c"

#include <assert.h>
#include <sys/stat.h>

typedef struct PauseCapture {
    unsigned calls;
    char     last_proc[64];
    int      last_pid;
} PauseCapture;

static void mock_pause(const char *proc_name, int pid, void *ctx)
{
    PauseCapture *cap = (PauseCapture *)ctx;
    cap->calls++;
    snprintf(cap->last_proc, sizeof(cap->last_proc), "%s", proc_name ? proc_name : "");
    cap->last_pid = pid;
}

static char     g_log_buf[256];
static size_t   g_log_len;
static unsigned g_write_calls;
static int      g_write_mode; /* 0=normal, 1=EINTR+partial */

static ssize_t mock_write(int fd, const void *buf, size_t count)
{
    assert(fd == STDERR_FILENO);
    g_write_calls++;
    if (g_write_mode == 1 && (g_write_calls % 2u) == 1u) {
        errno = EINTR;
        return -1;
    }
    size_t take = (g_write_mode == 1 && count > 7u) ? 7u : count;
    assert(g_log_len + take < sizeof(g_log_buf));
    memcpy(g_log_buf + g_log_len, buf, take);
    g_log_len += take;
    g_log_buf[g_log_len] = '\0';
    return (ssize_t)take;
}

static void reset_capture(PauseCapture *cap)
{
    memset(cap, 0, sizeof(*cap));
    memset(g_log_buf, 0, sizeof(g_log_buf));
    g_log_len = 0;
    g_write_calls = 0;
    g_write_mode = 0;
}

static void write_file(const char *path, const void *data, size_t len)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert(fd >= 0);
    size_t off = 0;
    while (off < len) {
        ssize_t n = write(fd, (const char *)data + off, len - off);
        assert(n > 0);
        off += (size_t)n;
    }
    close(fd);
}

int main(int argc, char **argv)
{
    char tmpdir_tmpl[] = "/tmp/quiet_stub_test_XXXXXX";
    char *tmpdir = mkdtemp(tmpdir_tmpl);
    assert(tmpdir != NULL);

    char cfg_path[256];
    PauseCapture cap;

    /* 1. Missing cfg -> strict fail-closed, 0 side effects, errno preserved */
    snprintf(cfg_path, sizeof(cfg_path), "%s/nonexistent.cfg", tmpdir);
    reset_capture(&cap);
    errno = EDOM;
    assert(!sweet_quiet_maybe_silence(cfg_path, "fairplayd.H2", 123, mock_write, mock_pause, &cap));
    assert(errno == EDOM);
    assert(cap.calls == 0u && g_log_len == 0u);

    /* 2. Empty and comment-only cfg -> fail-closed */
    snprintf(cfg_path, sizeof(cfg_path), "%s/empty.cfg", tmpdir);
    const char *empty_cfg = "# only comments\n   \n# nothing here\r\n";
    write_file(cfg_path, empty_cfg, strlen(empty_cfg));
    reset_capture(&cap);
    errno = EAGAIN;
    assert(!sweet_quiet_maybe_silence(cfg_path, "bluetoothd", 45, mock_write, mock_pause, &cap));
    assert(errno == EAGAIN && cap.calls == 0u && g_log_len == 0u);

    /* 3. Corrupt cfg cases -> all rejected fail-closed */
    {
        /* 3a: embedded NUL byte */
        const char nul_cfg[] = "version=1\nproc=fairplayd.H2\0extra\n";
        SweetQuietConfig cfg;
        assert(sweet_quiet_cfg_parse_buffer(nul_cfg, sizeof(nul_cfg) - 1u, &cfg) == SWEET_QCFG_ERR_MALFORMED);

        /* 3b: bad version */
        const char *bad_ver = "version=2\nproc=fairplayd.H2\n";
        assert(sweet_quiet_cfg_parse_buffer(bad_ver, strlen(bad_ver), &cfg) == SWEET_QCFG_ERR_MALFORMED);

        /* 3c: wildcard '*' rejected */
        const char *wildcard = "version=1\nproc=*\n";
        assert(sweet_quiet_cfg_parse_buffer(wildcard, strlen(wildcard), &cfg) == SWEET_QCFG_ERR_MALFORMED);

        /* 3d: path separator '/' rejected */
        const char *slash = "version=1\nproc=/usr/sbin/bluetoothd\n";
        assert(sweet_quiet_cfg_parse_buffer(slash, strlen(slash), &cfg) == SWEET_QCFG_ERR_MALFORMED);

        /* 3e: trailing comma rejected */
        const char *tcomma = "version=1\nproc=assetsd,\n";
        assert(sweet_quiet_cfg_parse_buffer(tcomma, strlen(tcomma), &cfg) == SWEET_QCFG_ERR_MALFORMED);

        /* 3f: unknown key rejected fail-closed */
        const char *ukey = "version=1\nunknown_key=assetsd\n";
        assert(sweet_quiet_cfg_parse_buffer(ukey, strlen(ukey), &cfg) == SWEET_QCFG_ERR_MALFORMED);

        /* 3g: oversized file (> 4096 B) rejected */
        char huge[SWEET_QUIET_CFG_MAX_BYTES + 16u];
        memset(huge, 'a', sizeof(huge));
        assert(sweet_quiet_cfg_parse_buffer(huge, SWEET_QUIET_CFG_MAX_BYTES + 1u, &cfg) == SWEET_QCFG_ERR_TOO_LARGE);
        snprintf(cfg_path, sizeof(cfg_path), "%s/huge.cfg", tmpdir);
        write_file(cfg_path, huge, SWEET_QUIET_CFG_MAX_BYTES + 1u);
        reset_capture(&cap);
        assert(!sweet_quiet_maybe_silence(cfg_path, "fairplayd.H2", 77, mock_write, mock_pause, &cap));
        assert(cap.calls == 0u && g_log_len == 0u);

        /* 3h: line length > 255 B rejected */
        char longline[300];
        memset(longline, 'x', 260);
        longline[260] = '\n';
        assert(sweet_quiet_cfg_parse_buffer(longline, 261u, &cfg) == SWEET_QCFG_ERR_MALFORMED);

        /* 3i: > 32 unique processes rejected */
        char many[1024];
        size_t off = 0;
        for (int i = 0; i < 33; ++i) {
            off += (size_t)snprintf(many + off, sizeof(many) - off, "daemon_%02d\n", i);
        }
        assert(sweet_quiet_cfg_parse_buffer(many, off, &cfg) == SWEET_QCFG_ERR_TOO_LARGE);

        /* 3j: process name > 63 B rejected */
        char longname[80];
        memset(longname, 'z', 64);
        longname[64] = '\n';
        assert(sweet_quiet_cfg_parse_buffer(longname, 65u, &cfg) == SWEET_QCFG_ERR_MALFORMED);
    }

    /* 4. Symlink cfg rejected (O_NOFOLLOW fail-closed) */
    {
        snprintf(cfg_path, sizeof(cfg_path), "%s/real.cfg", tmpdir);
        const char *valid = "version=1\nproc=fairplayd.H2\n";
        write_file(cfg_path, valid, strlen(valid));
        char sym_path[256];
        snprintf(sym_path, sizeof(sym_path), "%s/sym.cfg", tmpdir);
        assert(symlink(cfg_path, sym_path) == 0);
        reset_capture(&cap);
        assert(!sweet_quiet_maybe_silence(sym_path, "fairplayd.H2", 99, mock_write, mock_pause, &cap));
        assert(cap.calls == 0u && g_log_len == 0u);
        unlink(sym_path);
    }

    /* 5. Valid default cfg: unmatched processes pass through with 0 side effects */
    snprintf(cfg_path, sizeof(cfg_path), "%s/quiet.cfg", tmpdir);
    const char *default_cfg =
        "# Default UX Turbo quiet allowlist\n"
        "version=1\n"
        "proc=fairplayd.H2,bluetoothd\n"
        "quiet=assetsd\n"
        "KonaSynthesizer\n"
        "MacinTalkAUSP # inline comment\r\n"
        "SiriTTSSynthesizerAU\n";
    write_file(cfg_path, default_cfg, strlen(default_cfg));

    const char *allowed_procs[] = {
        "SpringBoard",
        "backboardd",
        "CollectionsPoster",
        "AegirPoster",
        "PosterBoard",
        "launchd",
        "xpcproxy",
        "fairplayd",       /* partial prefix must NOT match fairplayd.H2 */
        "fairplayd.H2x",   /* suffix must NOT match */
        "",
        "/",
    };
    for (size_t i = 0; i < sizeof(allowed_procs) / sizeof(allowed_procs[0]); ++i) {
        reset_capture(&cap);
        errno = ERANGE;
        assert(!sweet_quiet_maybe_silence(cfg_path, allowed_procs[i], 200 + (int)i, mock_write, mock_pause, &cap));
        assert(errno == ERANGE);
        assert(cap.calls == 0u && g_log_len == 0u);
    }

    /* 6. Matched processes trigger bounded log (<= 120 B) + pause callback */
    const char *targets[] = {
        "fairplayd.H2",
        "/usr/sbin/bluetoothd",
        "assetsd",
        "/System/Library/PrivateFrameworks/TTS/KonaSynthesizer",
        "MacinTalkAUSP",
        "SiriTTSSynthesizerAU",
    };
    const char *expected_base[] = {
        "fairplayd.H2",
        "bluetoothd",
        "assetsd",
        "KonaSynthesizer",
        "MacinTalkAUSP",
        "SiriTTSSynthesizerAU",
    };
    for (size_t i = 0; i < sizeof(targets) / sizeof(targets[0]); ++i) {
        reset_capture(&cap);
        g_write_mode = (i % 2u == 1u) ? 1 : 0; /* test EINTR + partial writes too */
        int pid = 300 + (int)i;
        assert(sweet_quiet_maybe_silence(cfg_path, targets[i], pid, mock_write, mock_pause, &cap));
        assert(cap.calls == 1u);
        assert(strcmp(cap.last_proc, expected_base[i]) == 0);
        assert(cap.last_pid == pid);
        assert(g_log_len > 0u && g_log_len <= SWEET_QUIET_LOG_MAX_BYTES);
        char expect_line[128];
        snprintf(expect_line, sizeof(expect_line),
                 "SWEET QUIET STUB proc=%s pid=%d action=pause\n",
                 expected_base[i], pid);
        assert(strcmp(g_log_buf, expect_line) == 0);
    }

    /* 7. Max-length (63 B) process name still fits strictly <= 120 B log limit */
    {
        char max_name[64];
        memset(max_name, 'M', 63);
        max_name[63] = '\0';
        char max_cfg[128];
        snprintf(max_cfg, sizeof(max_cfg), "version=1\nproc=%s\n", max_name);
        snprintf(cfg_path, sizeof(cfg_path), "%s/maxname.cfg", tmpdir);
        write_file(cfg_path, max_cfg, strlen(max_cfg));
        reset_capture(&cap);
        assert(sweet_quiet_maybe_silence(cfg_path, max_name, 2147483647, mock_write, mock_pause, &cap));
        assert(cap.calls == 1u);
        assert(g_log_len <= SWEET_QUIET_LOG_MAX_BYTES);
        assert(g_log_len == 114u);
    }

    /* 8. Exactly 32 unique processes (plus duplicate deduplication) succeeds */
    {
        char exact32[1024];
        size_t off = 0;
        for (int i = 0; i < 32; ++i) {
            off += (size_t)snprintf(exact32 + off, sizeof(exact32) - off, "p_%02d\n", i);
        }
        /* Duplicate entry should not overflow 32 limit */
        off += (size_t)snprintf(exact32 + off, sizeof(exact32) - off, "proc=p_00,p_31\n");
        SweetQuietConfig cfg;
        assert(sweet_quiet_cfg_parse_buffer(exact32, off, &cfg) == SWEET_QCFG_OK);
        assert(cfg.proc_count == 32u);
        assert(sweet_quiet_cfg_matches(&cfg, "p_00"));
        assert(sweet_quiet_cfg_matches(&cfg, "p_31"));
        assert(!sweet_quiet_cfg_matches(&cfg, "p_32"));
    }

    /* 9. Basename edge cases */
    assert(sweet_quiet_basename(NULL) == NULL);
    assert(sweet_quiet_basename("") == NULL);
    assert(sweet_quiet_basename("/") == NULL);
    assert(sweet_quiet_basename("foo/") == NULL);
    assert(strcmp(sweet_quiet_basename("fairplayd.H2"), "fairplayd.H2") == 0);
    assert(strcmp(sweet_quiet_basename("/usr/libexec/assetsd"), "assetsd") == 0);

    /* 10. Optional: validate actual quiet.cfg.default file passed via argv[1] */
    if (argc >= 2 && argv[1][0]) {
        SweetQuietConfig def_cfg;
        assert(sweet_quiet_cfg_load_file(argv[1], &def_cfg) == SWEET_QCFG_OK);
        assert(def_cfg.version == 1u && def_cfg.proc_count == 7u);
        assert(sweet_quiet_cfg_matches(&def_cfg, "fairplayd.H2"));
        assert(sweet_quiet_cfg_matches(&def_cfg, "bluetoothd"));
        assert(sweet_quiet_cfg_matches(&def_cfg, "assetsd"));
        assert(sweet_quiet_cfg_matches(&def_cfg, "KonaSynthesizer"));
        assert(sweet_quiet_cfg_matches(&def_cfg, "MacinTalkAUSP"));
        assert(sweet_quiet_cfg_matches(&def_cfg, "SiriTTSSynthesizerAU"));
        assert(sweet_quiet_cfg_matches(&def_cfg, "ReportCrash"));
        assert(!sweet_quiet_cfg_matches(&def_cfg, "SpringBoard"));
        assert(!sweet_quiet_cfg_matches(&def_cfg, "backboardd"));
    }

    /* Cleanup temp files */
    snprintf(cfg_path, sizeof(cfg_path), "%s/empty.cfg", tmpdir); unlink(cfg_path);
    snprintf(cfg_path, sizeof(cfg_path), "%s/huge.cfg", tmpdir); unlink(cfg_path);
    snprintf(cfg_path, sizeof(cfg_path), "%s/real.cfg", tmpdir); unlink(cfg_path);
    snprintf(cfg_path, sizeof(cfg_path), "%s/quiet.cfg", tmpdir); unlink(cfg_path);
    snprintf(cfg_path, sizeof(cfg_path), "%s/maxname.cfg", tmpdir); unlink(cfg_path);
    rmdir(tmpdir);

    puts("PASS: quiet_stub fail-closed/bounds/EINTR/default-6-targets/63B-log-cap (10/10 suites)");
    return 0;
}
