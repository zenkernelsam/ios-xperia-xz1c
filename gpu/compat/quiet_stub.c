/* SPDX-License-Identifier: BSD-2-Clause
 * Minimal zero-kernel, zero-userdata-write, fail-closed quiet stub dylib.
 *
 * Invariants:
 *   1) Read-only /dev/sglram/quiet.cfg (<= 4096 B, <= 32 procs, <= 63 B/name,
 *      <= 255 B/line, no NUL bytes, no symlinks, strict [A-Za-z0-9._-] names).
 *   2) Strictly fail-closed: missing, unreadable, empty, oversized, or
 *      malformed config -> 0 side effects, restore errno, return immediately.
 *   3) Unmatched process -> 0 side effects, restore errno, return immediately.
 *   4) Matched process -> emit single bounded audit line (<= 120 B) to stderr,
 *      then enter `for (;;) pause();` (0% CPU, 0 crash, 0 ReportCrash storm,
 *      0 userdata writes).
 *   5) Zero heap allocation, zero ObjC/Foundation dependency.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#define SWEET_QUIET_CFG_DEFAULT_PATH "/dev/sglram/quiet.cfg"
#define SWEET_QUIET_CFG_MAX_BYTES    4096u
#define SWEET_QUIET_CFG_MAX_PROCS    32u
#define SWEET_QUIET_CFG_MAX_NAME_LEN 63u
#define SWEET_QUIET_CFG_MAX_LINE_LEN 255u
#define SWEET_QUIET_LOG_MAX_BYTES    120u

typedef enum SweetQuietCfgStatus {
    SWEET_QCFG_OK              = 0,
    SWEET_QCFG_NOT_FOUND       = 1,
    SWEET_QCFG_ERR_TOO_LARGE   = -1,
    SWEET_QCFG_ERR_MALFORMED   = -2,
    SWEET_QCFG_ERR_INVALID_ARG = -3,
    SWEET_QCFG_ERR_IO          = -4,
} SweetQuietCfgStatus;

typedef struct SweetQuietConfig {
    uint32_t version;
    uint32_t proc_count;
    char     procs[SWEET_QUIET_CFG_MAX_PROCS][SWEET_QUIET_CFG_MAX_NAME_LEN + 1u];
} SweetQuietConfig;

typedef ssize_t (*SweetQuietWriteFn)(int fd, const void *buf, size_t count);
typedef void (*SweetQuietPauseFn)(const char *proc_name, int pid, void *ctx);

static bool sweet_qcfg_is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static bool sweet_qcfg_is_name_char(char c)
{
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') ||
           c == '.' || c == '_' || c == '-';
}

static bool sweet_qcfg_valid_proc_name(const char *s, size_t len)
{
    if (!s || len == 0u || len > SWEET_QUIET_CFG_MAX_NAME_LEN)
        return false;
    for (size_t i = 0u; i < len; ++i) {
        if (!sweet_qcfg_is_name_char(s[i]))
            return false;
    }
    return true;
}

static void sweet_qcfg_trim(const char **p_start, const char **p_end)
{
    const char *s = *p_start;
    const char *e = *p_end;
    while (s < e && sweet_qcfg_is_space(*s)) ++s;
    while (e > s && sweet_qcfg_is_space(*(e - 1))) --e;
    *p_start = s;
    *p_end = e;
}

static int sweet_qcfg_add_proc(SweetQuietConfig *cfg, const char *s, size_t len)
{
    if (!cfg || !sweet_qcfg_valid_proc_name(s, len))
        return SWEET_QCFG_ERR_MALFORMED;
    for (uint32_t i = 0u; i < cfg->proc_count; ++i) {
        if (strlen(cfg->procs[i]) == len && memcmp(cfg->procs[i], s, len) == 0)
            return SWEET_QCFG_OK;
    }
    if (cfg->proc_count >= SWEET_QUIET_CFG_MAX_PROCS)
        return SWEET_QCFG_ERR_TOO_LARGE;
    memcpy(cfg->procs[cfg->proc_count], s, len);
    cfg->procs[cfg->proc_count][len] = '\0';
    cfg->proc_count++;
    return SWEET_QCFG_OK;
}

static int sweet_qcfg_parse_proc_list(SweetQuietConfig *cfg, const char *s, const char *e)
{
    sweet_qcfg_trim(&s, &e);
    if (s == e)
        return SWEET_QCFG_ERR_MALFORMED;
    const char *cur = s;
    while (cur < e) {
        const char *comma = cur;
        while (comma < e && *comma != ',') ++comma;
        const char *ts = cur;
        const char *te = comma;
        sweet_qcfg_trim(&ts, &te);
        int rc = sweet_qcfg_add_proc(cfg, ts, (size_t)(te - ts));
        if (rc != SWEET_QCFG_OK)
            return rc;
        cur = (comma < e) ? (comma + 1) : e;
        if (comma < e && cur == e)
            return SWEET_QCFG_ERR_MALFORMED;
    }
    return SWEET_QCFG_OK;
}

static int sweet_quiet_cfg_parse_buffer(const char *buf,
                                        size_t len,
                                        SweetQuietConfig *out)
{
    if (!out || (!buf && len > 0u))
        return SWEET_QCFG_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    out->version = 1u;
    if (len > SWEET_QUIET_CFG_MAX_BYTES)
        return SWEET_QCFG_ERR_TOO_LARGE;

    for (size_t i = 0u; i < len; ++i) {
        if (buf[i] == '\0')
            return SWEET_QCFG_ERR_MALFORMED;
    }

    size_t pos = 0u;
    while (pos < len) {
        size_t line_start = pos;
        while (pos < len && buf[pos] != '\n') ++pos;
        size_t line_end = pos;
        if (pos < len && buf[pos] == '\n') ++pos;
        if (line_end > line_start && buf[line_end - 1u] == '\r')
            --line_end;
        if (line_end - line_start > SWEET_QUIET_CFG_MAX_LINE_LEN)
            return SWEET_QCFG_ERR_MALFORMED;

        size_t eff_end = line_start;
        while (eff_end < line_end && buf[eff_end] != '#') ++eff_end;

        const char *s = buf + line_start;
        const char *e = buf + eff_end;
        sweet_qcfg_trim(&s, &e);
        if (s == e)
            continue;

        const char *eq = NULL;
        for (const char *p = s; p < e; ++p) {
            if (*p == '=') {
                eq = p;
                break;
            }
        }

        if (!eq) {
            int rc = sweet_qcfg_add_proc(out, s, (size_t)(e - s));
            if (rc != SWEET_QCFG_OK)
                return rc;
            continue;
        }

        const char *ks = s, *ke = eq;
        const char *vs = eq + 1, *ve = e;
        sweet_qcfg_trim(&ks, &ke);
        sweet_qcfg_trim(&vs, &ve);
        size_t klen = (size_t)(ke - ks);
        size_t vlen = (size_t)(ve - vs);
        if (klen == 0u || vlen == 0u)
            return SWEET_QCFG_ERR_MALFORMED;

        if (klen == 7u && memcmp(ks, "version", 7u) == 0) {
            if (vlen == 1u && vs[0] == '1') {
                out->version = 1u;
            } else {
                return SWEET_QCFG_ERR_MALFORMED;
            }
        } else if ((klen == 4u && memcmp(ks, "proc", 4u) == 0) ||
                   (klen == 5u && memcmp(ks, "quiet", 5u) == 0)) {
            int rc = sweet_qcfg_parse_proc_list(out, vs, ve);
            if (rc != SWEET_QCFG_OK)
                return rc;
        } else {
            /* Strictly fail-closed on unknown keys. */
            return SWEET_QCFG_ERR_MALFORMED;
        }
    }
    return SWEET_QCFG_OK;
}

static int sweet_quiet_cfg_load_file(const char *path, SweetQuietConfig *out)
{
    if (!path || !path[0] || !out)
        return SWEET_QCFG_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));

    int flags = O_RDONLY;
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int fd = open(path, flags);
    if (fd < 0) {
        if (errno == ENOENT)
            return SWEET_QCFG_NOT_FOUND;
        return SWEET_QCFG_ERR_IO;
    }

    char buf[SWEET_QUIET_CFG_MAX_BYTES + 1u];
    size_t total = 0u;
    for (;;) {
        ssize_t n = read(fd, buf + total, sizeof(buf) - total);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            close(fd);
            return SWEET_QCFG_ERR_IO;
        }
        if (n == 0)
            break;
        total += (size_t)n;
        if (total > SWEET_QUIET_CFG_MAX_BYTES) {
            close(fd);
            return SWEET_QCFG_ERR_TOO_LARGE;
        }
    }
    close(fd);
    return sweet_quiet_cfg_parse_buffer(buf, total, out);
}

static const char *sweet_quiet_basename(const char *path)
{
    if (!path || !path[0])
        return NULL;
    const char *base = path;
    for (const char *p = path; *p; ++p) {
        if (*p == '/')
            base = p + 1;
    }
    return base[0] ? base : NULL;
}

static bool sweet_quiet_cfg_matches(const SweetQuietConfig *cfg, const char *proc_name)
{
    if (!cfg || !proc_name)
        return false;
    size_t len = strlen(proc_name);
    if (!sweet_qcfg_valid_proc_name(proc_name, len))
        return false;
    for (uint32_t i = 0u; i < cfg->proc_count; ++i) {
        if (strcmp(cfg->procs[i], proc_name) == 0)
            return true;
    }
    return false;
}

static int sweet_quiet_format_log(char *buf, size_t cap, const char *proc_name, int pid)
{
    if (!buf || cap < 2u || !proc_name || !proc_name[0])
        return -EINVAL;
    size_t limit = cap - 1u;
    if (limit > SWEET_QUIET_LOG_MAX_BYTES)
        limit = SWEET_QUIET_LOG_MAX_BYTES;
    int n = snprintf(buf, limit + 1u,
                     "SWEET QUIET STUB proc=%.63s pid=%d action=pause\n",
                     proc_name, pid);
    if (n < 0 || (size_t)n > limit)
        return -EOVERFLOW;
    return n;
}

static int sweet_quiet_write_all(int fd, const void *data, size_t len, SweetQuietWriteFn writer)
{
    if (!data || !writer)
        return -EINVAL;
    const unsigned char *p = (const unsigned char *)data;
    size_t rem = len;
    unsigned retries = 0u;
    while (rem > 0u) {
        ssize_t n = writer(fd, p, rem);
        if (n < 0) {
            if (errno == EINTR && retries < 64u) {
                ++retries;
                continue;
            }
            return -errno;
        }
        if (n == 0 || (size_t)n > rem)
            return -EIO;
        p += (size_t)n;
        rem -= (size_t)n;
    }
    return 0;
}

static bool sweet_quiet_maybe_silence(const char *cfg_path,
                                      const char *proc_name,
                                      int pid,
                                      SweetQuietWriteFn writer,
                                      SweetQuietPauseFn pause_fn,
                                      void *pause_ctx)
{
    int saved_errno = errno;
    SweetQuietConfig cfg;
    const char *base = sweet_quiet_basename(proc_name);
    if (!base) {
        errno = saved_errno;
        return false;
    }
    if (sweet_quiet_cfg_load_file(cfg_path, &cfg) != SWEET_QCFG_OK ||
        cfg.proc_count == 0u ||
        !sweet_quiet_cfg_matches(&cfg, base)) {
        errno = saved_errno;
        return false;
    }
    char line[SWEET_QUIET_LOG_MAX_BYTES + 1u];
    int n = sweet_quiet_format_log(line, sizeof(line), base, pid);
    if (n > 0 && writer) {
        (void)sweet_quiet_write_all(STDERR_FILENO, line, (size_t)n, writer);
    }
    errno = saved_errno;
    if (pause_fn) {
        pause_fn(base, pid, pause_ctx);
    }
    return true;
}

#if !defined(LILAC_QUIET_STUB_HOST_TEST)
static ssize_t sweet_quiet_console_write(int fallback_fd, const void *buf, size_t count)
{
    int flags = O_WRONLY | O_NOCTTY | O_NONBLOCK;
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
    int cfd = open("/dev/console", flags);
    if (cfd >= 0) {
        ssize_t n = write(cfd, buf, count);
        int saved = errno;
        close(cfd);
        if (n >= 0)
            return n;
        errno = saved;
    }
    return write(fallback_fd, buf, count);
}

static void sweet_quiet_pause_forever(const char *proc_name, int pid, void *ctx)
{
    (void)proc_name;
    (void)pid;
    (void)ctx;
    for (;;) {
        (void)pause();
    }
}

static const char *sweet_quiet_current_proc_name(char *path_buf, size_t cap)
{
#if defined(__APPLE__)
    const char *prog = getprogname();
    if (prog && prog[0])
        return prog;
    uint32_t sz = (uint32_t)cap;
    if (_NSGetExecutablePath(path_buf, &sz) == 0)
        return sweet_quiet_basename(path_buf);
#else
    (void)path_buf;
    (void)cap;
#endif
    return NULL;
}

__attribute__((constructor))
static void sweet_quiet_stub_init(void)
{
    char path_buf[512];
    const char *proc = sweet_quiet_current_proc_name(path_buf, sizeof(path_buf));
    (void)sweet_quiet_maybe_silence(SWEET_QUIET_CFG_DEFAULT_PATH,
                                    proc,
                                    (int)getpid(),
                                    sweet_quiet_console_write,
                                    sweet_quiet_pause_forever,
                                    NULL);
}
#endif
