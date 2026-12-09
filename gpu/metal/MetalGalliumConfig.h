/* SPDX-License-Identifier: BSD-2-Clause */
/* Read-only /dev/sglram/gallium.cfg process allowlist parser (zero cmdline bytes).
 *
 * Security & compatibility invariants:
 *   1) Strictly read-only, bounded (<= 4096 B, <= 64 processes, <= 63 B/name).
 *   2) When /dev/sglram/gallium.cfg is absent (ENOENT), preserves 100% backward
 *      compatibility by allowing only "AegirPoster".
 *   3) When the file exists but is empty/comment-only or malformed/oversized,
 *      fails closed (allows 0 processes) so default ramcpu/gles paths have 0 leak.
 *   4) Rejects wildcards ('*'), path separators ('/'), control chars, and NUL bytes.
 *   5) Process names are matched strictly against [A-Za-z0-9._-]. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SWEET_GALLIUM_CFG_DEFAULT_PATH "/dev/sglram/gallium.cfg"
#define SWEET_GALLIUM_CFG_MAX_BYTES    4096u
#define SWEET_GALLIUM_CFG_MAX_PROCS    64u
#define SWEET_GALLIUM_CFG_MAX_NAME_LEN 63u
#define SWEET_GALLIUM_CFG_MAX_LINE_LEN 255u

typedef enum SweetGalliumCfgStatus {
    SWEET_GCFG_OK              = 0,
    SWEET_GCFG_NOT_FOUND       = 1,
    SWEET_GCFG_ERR_TOO_LARGE   = -1,
    SWEET_GCFG_ERR_MALFORMED   = -2,
    SWEET_GCFG_ERR_INVALID_ARG = -3,
} SweetGalliumCfgStatus;

typedef struct SweetGalliumConfig {
    bool     file_present;
    bool     has_default_backend;
    bool     default_backend_gallium;
    uint32_t version;
    uint32_t proc_count;
    char     procs[SWEET_GALLIUM_CFG_MAX_PROCS][SWEET_GALLIUM_CFG_MAX_NAME_LEN + 1u];
} SweetGalliumConfig;

static inline bool sweet_gcfg_is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static inline bool sweet_gcfg_is_name_char(char c)
{
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') ||
           c == '.' || c == '_' || c == '-';
}

static inline bool sweet_gcfg_valid_proc_name(const char *s, size_t len)
{
    if (!s || len == 0u || len > SWEET_GALLIUM_CFG_MAX_NAME_LEN)
        return false;
    for (size_t i = 0u; i < len; ++i) {
        if (!sweet_gcfg_is_name_char(s[i]))
            return false;
    }
    return true;
}

static inline int sweet_gcfg_add_proc(SweetGalliumConfig *cfg, const char *s, size_t len)
{
    if (!cfg || !sweet_gcfg_valid_proc_name(s, len))
        return SWEET_GCFG_ERR_MALFORMED;
    for (uint32_t i = 0u; i < cfg->proc_count; ++i) {
        if (strlen(cfg->procs[i]) == len && memcmp(cfg->procs[i], s, len) == 0)
            return SWEET_GCFG_OK; /* deduplicate */
    }
    if (cfg->proc_count >= SWEET_GALLIUM_CFG_MAX_PROCS)
        return SWEET_GCFG_ERR_TOO_LARGE;
    memcpy(cfg->procs[cfg->proc_count], s, len);
    cfg->procs[cfg->proc_count][len] = '\0';
    cfg->proc_count++;
    return SWEET_GCFG_OK;
}

static inline void sweet_gcfg_trim(const char **p_start, const char **p_end)
{
    const char *s = *p_start;
    const char *e = *p_end;
    while (s < e && sweet_gcfg_is_space(*s)) ++s;
    while (e > s && sweet_gcfg_is_space(*(e - 1))) --e;
    *p_start = s;
    *p_end = e;
}

static inline int sweet_gcfg_parse_proc_list(SweetGalliumConfig *cfg, const char *s, const char *e)
{
    sweet_gcfg_trim(&s, &e);
    if (s == e)
        return SWEET_GCFG_ERR_MALFORMED;
    const char *cur = s;
    while (cur < e) {
        const char *comma = cur;
        while (comma < e && *comma != ',') ++comma;
        const char *ts = cur;
        const char *te = comma;
        sweet_gcfg_trim(&ts, &te);
        int rc = sweet_gcfg_add_proc(cfg, ts, (size_t)(te - ts));
        if (rc != SWEET_GCFG_OK)
            return rc;
        cur = (comma < e) ? (comma + 1) : e;
        if (comma < e && cur == e)
            return SWEET_GCFG_ERR_MALFORMED; /* trailing comma */
    }
    return SWEET_GCFG_OK;
}

static inline int sweet_gallium_cfg_parse_buffer(const char *buf,
                                                 size_t len,
                                                 SweetGalliumConfig *out)
{
    if (!out || (!buf && len > 0u))
        return SWEET_GCFG_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    out->version = 1u;
    if (len > SWEET_GALLIUM_CFG_MAX_BYTES)
        return SWEET_GCFG_ERR_TOO_LARGE;

    /* Reject embedded NUL bytes anywhere in config payload. */
    for (size_t i = 0u; i < len; ++i) {
        if (buf[i] == '\0')
            return SWEET_GCFG_ERR_MALFORMED;
    }

    size_t pos = 0u;
    while (pos < len) {
        size_t line_start = pos;
        while (pos < len && buf[pos] != '\n') ++pos;
        size_t line_end = pos;
        if (pos < len && buf[pos] == '\n') ++pos;
        if (line_end > line_start && buf[line_end - 1u] == '\r')
            --line_end;
        if (line_end - line_start > SWEET_GALLIUM_CFG_MAX_LINE_LEN)
            return SWEET_GCFG_ERR_MALFORMED;

        /* Strip inline '#' comment. */
        size_t eff_end = line_start;
        while (eff_end < line_end && buf[eff_end] != '#') ++eff_end;

        const char *s = buf + line_start;
        const char *e = buf + eff_end;
        sweet_gcfg_trim(&s, &e);
        if (s == e)
            continue;

        /* Look for key=value delimiter. */
        const char *eq = NULL;
        for (const char *p = s; p < e; ++p) {
            if (*p == '=') {
                eq = p;
                break;
            }
        }

        if (!eq) {
            /* Plain process name line. */
            int rc = sweet_gcfg_add_proc(out, s, (size_t)(e - s));
            if (rc != SWEET_GCFG_OK)
                return rc;
            continue;
        }

        const char *ks = s, *ke = eq;
        const char *vs = eq + 1, *ve = e;
        sweet_gcfg_trim(&ks, &ke);
        sweet_gcfg_trim(&vs, &ve);
        size_t klen = (size_t)(ke - ks);
        size_t vlen = (size_t)(ve - vs);
        if (klen == 0u || vlen == 0u)
            return SWEET_GCFG_ERR_MALFORMED;

        if (klen == 7u && memcmp(ks, "version", 7u) == 0) {
            if (vlen == 1u && vs[0] == '1') {
                out->version = 1u;
            } else {
                return SWEET_GCFG_ERR_MALFORMED;
            }
        } else if ((klen == 4u && memcmp(ks, "proc", 4u) == 0) ||
                   (klen == 8u && memcmp(ks, "register", 8u) == 0)) {
            int rc = sweet_gcfg_parse_proc_list(out, vs, ve);
            if (rc != SWEET_GCFG_OK)
                return rc;
        } else if (klen == 15u && memcmp(ks, "default_backend", 15u) == 0) {
            if (vlen == 4u && memcmp(vs, "gles", 4u) == 0) {
                out->has_default_backend = true;
                out->default_backend_gallium = false;
            } else if (vlen == 7u && memcmp(vs, "gallium", 7u) == 0) {
                out->has_default_backend = true;
                out->default_backend_gallium = true;
            } else {
                return SWEET_GCFG_ERR_MALFORMED;
            }
        } else {
            /* Reject keys with non-identifier characters; ignore unknown valid keys for forward compat. */
            if (!sweet_gcfg_valid_proc_name(ks, klen))
                return SWEET_GCFG_ERR_MALFORMED;
        }
    }
    return SWEET_GCFG_OK;
}

static inline int sweet_gallium_cfg_load(const char *path, SweetGalliumConfig *out)
{
    if (!out)
        return SWEET_GCFG_ERR_INVALID_ARG;
    memset(out, 0, sizeof(*out));
    const char *p = (path && path[0] != '\0') ? path : SWEET_GALLIUM_CFG_DEFAULT_PATH;
    FILE *fp = fopen(p, "rb");
    if (!fp)
        return SWEET_GCFG_NOT_FOUND;

    char buf[SWEET_GALLIUM_CFG_MAX_BYTES + 1u];
    size_t n = fread(buf, 1u, sizeof(buf), fp);
    int ferr = ferror(fp);
    fclose(fp);
    if (ferr)
        return SWEET_GCFG_ERR_MALFORMED;
    if (n > SWEET_GALLIUM_CFG_MAX_BYTES)
        return SWEET_GCFG_ERR_TOO_LARGE;

    int rc = sweet_gallium_cfg_parse_buffer(buf, n, out);
    if (rc == SWEET_GCFG_OK)
        out->file_present = true;
    return rc;
}

static inline bool sweet_gallium_cfg_contains_proc(const SweetGalliumConfig *cfg,
                                                   const char *progname)
{
    if (!cfg || !progname || progname[0] == '\0')
        return false;
    for (uint32_t i = 0u; i < cfg->proc_count; ++i) {
        if (strcmp(cfg->procs[i], progname) == 0)
            return true;
    }
    return false;
}

/* Primary runtime gate:
 *   - Absent config file -> backward-compatible default ("AegirPoster" only).
 *   - Valid config file  -> explicit allowlist match (empty file => false).
 *   - Oversized/malformed config -> fail-closed (false). */
static inline bool sweet_gallium_cfg_process_allowed(const char *progname,
                                                     const char *cfg_path)
{
    if (!progname || progname[0] == '\0')
        return false;
    SweetGalliumConfig cfg;
    int rc = sweet_gallium_cfg_load(cfg_path, &cfg);
    if (rc == SWEET_GCFG_NOT_FOUND)
        return strcmp(progname, "AegirPoster") == 0;
    if (rc != SWEET_GCFG_OK)
        return false;
    return sweet_gallium_cfg_contains_proc(&cfg, progname);
}

#ifdef __cplusplus
}
#endif
