/* pttool.c -- 组件级外挂 harness.
 *
 * 把砸壳后的 iOS appex (PacketTunnel) 当"纯计算库"用: 映射它的可执行镜像、按
 * dyld rebase 流精确重定位、把外部符号槽用 dlsym 回填, 然后直接调用内部函数。
 * 不跑隧道、不碰路由表、不需要 NE entitlement / UIKit / App Store。
 *
 * 典型用法:
 *   ./pttool <macho> <keyhex> <noncehex> --dispatch 0x10010ea00 --pt <hex>
 *   ./pttool <macho> <keyhex> <noncehex> --dispatch 0x10010ea00 --bench 20000 --size 16384 --runs 5
 *   ./pttool <macho> <keyhex> <noncehex> --detached 0x1004086b0 --bench 20000 --size 16384
 *   ./pttool <macho> <keyhex> <noncehex> --detached 0x100409920 --init <va> --bench ...
 *   ./pttool <macho> <keyhex> <noncehex> --hwscan 0x10040749c 0x1c0
 *
 * 语义 (来自对 sub_10010EA00 的反汇编, 与 handover §10.3 一致):
 *   ctx: *(u64*)(ctx+0x10) = params; key @ctx+0x60 (32B); nonce @ctx+0xad; params+0x70 = method
 *   派发器 = f(ctx, buf, len) -> len+16; 密文就地写 buf, tag 写 buf+len; 尾部 sodium_increment(nonce)
 *   libsodium detached = f(c, mac, maclen_p, m, mlen, ad, adlen, nsec, npub, k)
 */
#define _DARWIN_C_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "pt_slots.h"

static unsigned char *g_base;        /* 镜像在宿主里的基址 (对应 PT_IMAGE_BASE) */
static unsigned char *g_file;        /* 整个文件的只读映射 (取 LINKEDIT 用) */
static size_t g_filesize;
static long long g_slide;
static int g_scan_rebase;
static unsigned long g_resolved, g_unbound;
static int g_hw_aese, g_hw_pmull;
static int g_list_unbound;
static const char *g_unbound_names[64];
static int g_unbound_n;

static void die(const char *msg) {
    fprintf(stderr, "pttool: %s\n", msg);
    exit(1);
}

static unsigned long long rd64(const void *p) {
    unsigned long long v;
    memcpy(&v, p, 8);
    return v;
}

static void wr64(void *p, unsigned long long v) {
    memcpy(p, &v, 8);
}

static unsigned char *img(unsigned long long va) {
    return g_base + (va - PT_IMAGE_BASE);
}

static unsigned long long uleb(const unsigned char *s, size_t *pos) {
    unsigned long long v = 0;
    int shift = 0;
    for (;;) {
        unsigned char b = s[(*pos)++];
        v |= (unsigned long long)(b & 0x7F) << shift;
        if (!(b & 0x80))
            return v;
        shift += 7;
    }
}

static const pt_seg_t *seg_at(int idx) {
    if (idx < 0 || (unsigned)idx >= PT_SEG_COUNT)
        die("rebase/bind stream references a bad segment index");
    return &PT_SEGS[idx];
}

/* ---- 重定位: 严格按 dyld 的 rebase opcode 流 (不用盲目扫描) ---- */

static unsigned long relocate_scan(void) {
    unsigned long n = 0;
    for (unsigned i = 0; i < PT_SEG_COUNT; i++) {
        const pt_seg_t *s = &PT_SEGS[i];
        if (!(s->initprot & 0x2))
            continue;
        unsigned long long lo = s->vmaddr < PT_IMAGE_BASE ? PT_IMAGE_BASE : s->vmaddr;
        unsigned long long hi = s->vmaddr + s->vmsize;
        if (lo > PT_IMAGE_BASE)
            lo = (lo + 7) & ~7ULL;
        if (hi > PT_IMAGE_END)
            hi = PT_IMAGE_END;
        for (unsigned long long va = lo; va + 8 <= hi; va += 8) {
            unsigned long long v = rd64(img(va));
            if (v >= PT_IMAGE_BASE && v < PT_IMAGE_END) {
                wr64(img(va), v + g_slide);
                n++;
            }
        }
    }
    return n;
}

static unsigned long relocate_opcodes(void) {
    const unsigned char *s = g_file + PT_REBASE_OFF;
    size_t pos = 0, end = PT_REBASE_SIZE;
    int seg = 0;
    unsigned long long seg_off = 0;
    unsigned long n = 0;
    while (pos < end) {
        unsigned char op = s[pos++];
        unsigned o = op & 0xF0, imm = op & 0x0F;
        unsigned long long base;
        switch (o) {
        case 0x00: /* DONE */
            return n;
        case 0x10: /* SET_TYPE_IMM */
            break;
        case 0x20: /* SET_SEGMENT_AND_OFFSET_ULEB */
            seg = imm;
            seg_off = uleb(s, &pos);
            break;
        case 0x30: /* ADD_ADDR_ULEB (负增量按 64 位环绕编码) */
            seg_off += uleb(s, &pos);
            break;
        case 0x40: /* ADD_ADDR_IMM_SCALED */
            seg_off += (unsigned long long)imm * 8;
            break;
        case 0x50: /* DO_REBASE_IMM_TIMES */
            base = seg_at(seg)->vmaddr;
            for (unsigned k = 0; k < (unsigned)imm; k++, n++)
                wr64(img(base + seg_off + k * 8), rd64(img(base + seg_off + k * 8)) + g_slide);
            seg_off += (unsigned long long)imm * 8;
            break;
        case 0x60: { /* DO_REBASE_ULEB_TIMES */
            unsigned long long count = uleb(s, &pos);
            base = seg_at(seg)->vmaddr;
            for (unsigned long long k = 0; k < count; k++, n++)
                wr64(img(base + seg_off + k * 8), rd64(img(base + seg_off + k * 8)) + g_slide);
            seg_off += count * 8;
            break;
        }
        case 0x70: { /* DO_REBASE_ADD_ADDR_ULEB */
            base = seg_at(seg)->vmaddr;
            wr64(img(base + seg_off), rd64(img(base + seg_off)) + g_slide);
            n++;
            seg_off += 8 + uleb(s, &pos);
            break;
        }
        case 0x80: { /* DO_REBASE_ULEB_TIMES_SKIPPING_ULEB */
            unsigned long long count = uleb(s, &pos);
            unsigned long long skip = uleb(s, &pos);
            base = seg_at(seg)->vmaddr;
            for (unsigned long long k = 0; k < count; k++, n++) {
                unsigned long long va = base + seg_off + k * (8 + skip);
                wr64(img(va), rd64(img(va)) + g_slide);
            }
            seg_off += count * (8 + skip);
            break;
        }
        default:
            die("unknown rebase opcode");
        }
    }
    return n;
}

/* ---- 外部槽回填 ---- */

static const char *dlsym_name(const char *macho_name) {
    /* Mach-O 符号名比 C 名多一个前导下划线; dyld_stub_binder 这类没有. */
    return macho_name[0] == '_' ? macho_name + 1 : macho_name;
}

static void bind_slots(void) {
    for (unsigned i = 0; i < PT_DYLIB_COUNT; i++) {
        void *h = dlopen(PT_DYLIBS[i], RTLD_LAZY | RTLD_GLOBAL);
        if (!h)
            fprintf(stderr, "pttool: note: dlopen failed (ok on macOS): %s\n", PT_DYLIBS[i]);
    }
    for (unsigned i = 0; i < PT_SLOT_COUNT; i++) {
        void *p = dlsym(RTLD_DEFAULT, dlsym_name(PT_SLOTS[i].name));
        if (p) {
            wr64(img(PT_SLOTS[i].addr), (unsigned long long)p);
            g_resolved++;
        } else {
            wr64(img(PT_SLOTS[i].addr), 0);
            g_unbound++;
            if (g_unbound_n < 64)
                g_unbound_names[g_unbound_n++] = PT_SLOTS[i].name;
        }
    }
}

/* ---- 崩溃诊断 (低层 write, 保证不丢) ---- */

static void on_signal(int sig, siginfo_t *si, void *uctx) {
    (void)uctx;
    char buf[512];
    unsigned long long addr = (unsigned long long)si->si_addr;
    int n = snprintf(buf, sizeof buf,
                     "\npttool: FATAL signal %d at addr %#llx", sig, addr);
    if (addr >= PT_IMAGE_BASE && addr < PT_IMAGE_END)
        n += snprintf(buf + n, sizeof buf - n, " (image VA %#llx, %s)",
                      addr - g_slide, addr < PT_RX_END ? "__TEXT" : "__DATA*");
    n += snprintf(buf + n, sizeof buf - n, "  slide=%#llx resolved=%lu unbound=%lu\n",
                  (unsigned long long)g_slide, g_resolved, g_unbound);
    ssize_t ignored = write(2, buf, (size_t)n);
    (void)ignored;
    _exit(139);
}

/* ---- 加载 ---- */

static void load_image(const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0)
        die("open mach-o failed");
    struct stat st;
    if (fstat(fd, &st) != 0)
        die("fstat failed");
    g_filesize = (size_t)st.st_size;
    g_file = mmap(NULL, g_filesize, PROT_READ, MAP_PRIVATE, fd, 0);
    if (g_file == MAP_FAILED)
        die("mmap(file) failed");

    g_base = mmap(NULL, PT_IMAGE_VMSIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (g_base == MAP_FAILED)
        die("mmap(image) failed");
    if (pread(fd, g_base, PT_IMAGE_FILESIZE, 0) != (ssize_t)PT_IMAGE_FILESIZE)
        die("pread(image) failed");
    close(fd);

    g_slide = (long long)g_base - (long long)PT_IMAGE_BASE;
    unsigned long nreb = g_scan_rebase ? relocate_scan() : relocate_opcodes();
    bind_slots();
    if (mprotect(g_base, (size_t)(PT_RX_END - PT_IMAGE_BASE), PROT_READ | PROT_EXEC) != 0)
        die("mprotect(__TEXT -> R+X) failed");
    if (mprotect(img(PT_RX_END), (size_t)(PT_IMAGE_END - PT_RX_END), PROT_READ | PROT_WRITE) != 0)
        die("mprotect(__DATA* -> R+W) failed");
    printf("image: base=%p slide=%#llx  rebase=%s %lu (expect %u)  slots=%lu (%u) "
           "resolved=%lu unbound=%lu  hw:aese=%d pmull=%d\n",
           (void *)g_base, (unsigned long long)g_slide,
           g_scan_rebase ? "scan" : "opcode", nreb, PT_REBASE_COUNT,
           (unsigned long)g_resolved + g_unbound, PT_SLOT_COUNT,
           g_resolved, g_unbound, g_hw_aese, g_hw_pmull);
}

/* ---- 调用包装 ---- */

static unsigned long long call3(unsigned long long va, unsigned long long a,
                               unsigned long long b, unsigned long long c) {
    typedef unsigned long long (*fn_t)(unsigned long long, unsigned long long, unsigned long long);
    return ((fn_t)img(va))(a, b, c);
}

static int call_detached(unsigned long long va, unsigned char *c, unsigned char *mac,
                         unsigned long long *maclen_p, const unsigned char *m,
                         unsigned long long mlen, const unsigned char *ad,
                         unsigned long long adlen, const unsigned char *nsec,
                         const unsigned char *npub, const unsigned char *k) {
    typedef int (*fn_t)(unsigned char *, unsigned char *, unsigned long long *,
                        const unsigned char *, unsigned long long, const unsigned char *,
                        unsigned long long, const unsigned char *, const unsigned char *,
                        const unsigned char *);
    return ((fn_t)img(va))(c, mac, maclen_p, m, mlen, ad, adlen, nsec, npub, k);
}

static void scan_hw(unsigned long long va, unsigned long len) {
    const unsigned char *p = img(va);
    unsigned long i, aese = 0, pmull = 0;
    for (i = 0; i + 4 <= len; i += 4) {
        uint32_t w;
        memcpy(&w, p + i, 4);
        /* aese/aesd/aesmc/aesimc 属 SIMD three-same 的加密扩展组; pmull/pmull2 同族 */
        if ((w & 0xFFFFFC00u) == 0x4E284800u || (w & 0xFFFFFC00u) == 0x4E285800u ||
            (w & 0xFFFFFC00u) == 0x4E286800u || (w & 0xFFFFFC00u) == 0x4E287800u)
            aese++;
        if ((w & 0xFFE0FC00u) == 0x0EE0E000u || (w & 0xFFE0FC00u) == 0x4EE0E000u)
            pmull++;
    }
    printf("hwscan %#llx..%#llx (%lu B): aese-group=%lu pmull=%lu\n",
           va, va + len, len, aese, pmull);
    g_hw_aese = (int)aese;
    g_hw_pmull = (int)pmull;
}

/* ---- 上下文合成 ---- */

static unsigned char g_ctx[512] __attribute__((aligned(16)));
static unsigned char g_params[512] __attribute__((aligned(16)));

static void build_ctx(const unsigned char *key, size_t keylen,
                      const unsigned char *nonce, size_t noncelen, unsigned method) {
    memset(g_ctx, 0, sizeof g_ctx);
    memset(g_params, 0, sizeof g_params);
    wr64(g_ctx + 0x10, (unsigned long long)(uintptr_t)g_params);
    memcpy(g_ctx + 0x60, key, keylen);
    memcpy(g_ctx + 0xad, nonce, noncelen);
    g_params[0x70] = (unsigned char)method; /* method byte */
    g_params[0x64] = 0;                     /* != 2 -> 跳过 blake3 xof 分支 */
    g_params[0x68] = 0;                     /* != 8 -> 按 method 查表取 nonce 长度 */
}

static size_t hex2bin(const char *hex, unsigned char *out, size_t max) {
    size_t n = strlen(hex) / 2;
    if (n > max)
        die("hex too long");
    for (size_t i = 0; i < n; i++) {
        unsigned v;
        if (sscanf(hex + i * 2, "%2x", &v) != 1)
            die("bad hex");
        out[i] = (unsigned char)v;
    }
    return n;
}

static double cpu_seconds(void) {
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    return (double)ru.ru_utime.tv_sec + ru.ru_utime.tv_usec / 1e6 +
           (double)ru.ru_stime.tv_sec + ru.ru_stime.tv_usec / 1e6;
}

static double mono_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : (x > y ? 1 : 0);
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    if (argc < 4) {
        fprintf(stderr,
                "usage: %s <macho> <keyhex> <noncehex> [--dispatch VA] [--detached VA]\n"
                "          [--afternm VA [--beforenm VA]] [--pt hex] [--bench N] [--size S]\n"
                "          [--runs R] [--method N] [--init VA]... [--scan-rebase]\n"
                "          [--hwscan VA LEN] [--list-unbound]\n", argv[0]);
        return 2;
    }
    const char *path = argv[1];
    unsigned char key[64], nonce[32], pt[1 << 21];
    size_t keylen = hex2bin(argv[2], key, sizeof key);
    size_t noncelen = hex2bin(argv[3], nonce, sizeof nonce);
    size_t ptlen = 0;

    unsigned long long va_dispatch = 0, va_detached = 0, va_hw = 0, hw_len = 0;
    unsigned long long va_afternm = 0, va_beforenm = 0x10040749c;
    long bench = 0, size = 16384, runs = 1;
    unsigned method = 0x27;
    unsigned long long inits[8];
    int ninit = 0;
    for (int i = 4; i < argc; i++) {
        if (!strcmp(argv[i], "--dispatch"))
            va_dispatch = strtoull(argv[++i], NULL, 16);
        else if (!strcmp(argv[i], "--detached"))
            va_detached = strtoull(argv[++i], NULL, 16);
        else if (!strcmp(argv[i], "--afternm"))
            va_afternm = strtoull(argv[++i], NULL, 16);
        else if (!strcmp(argv[i], "--beforenm"))
            va_beforenm = strtoull(argv[++i], NULL, 16);
        else if (!strcmp(argv[i], "--pt"))
            ptlen = hex2bin(argv[++i], pt, sizeof pt);
        else if (!strcmp(argv[i], "--bench"))
            bench = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--size"))
            size = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--runs"))
            runs = strtol(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--method"))
            method = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--init")) {
            if (ninit >= 8)
                die("too many --init");
            inits[ninit++] = strtoull(argv[++i], NULL, 16);
        } else if (!strcmp(argv[i], "--scan-rebase"))
            g_scan_rebase = 1;
        else if (!strcmp(argv[i], "--list-unbound"))
            g_list_unbound = 1;
        else if (!strcmp(argv[i], "--hwscan")) {
            va_hw = strtoull(argv[++i], NULL, 16);
            hw_len = strtoull(argv[++i], NULL, 16);
        } else {
            fprintf(stderr, "pttool: unknown arg %s\n", argv[i]);
            return 2;
        }
    }
    if (va_dispatch && va_detached)
        die("pick one of --dispatch / --detached");
    if (va_afternm && (va_dispatch || va_detached))
        die("pick one of --dispatch / --detached / --afternm");

    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_signal;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);

    load_image(path);
    {
        double la[1] = {0};
        if (getloadavg(la, 1) == 1)
            printf("loadavg(1m) = %.2f\n", la[0]);
    }
    if (g_list_unbound) {
        printf("unbound (%lu/%u):\n", g_unbound, PT_SLOT_COUNT);
        for (int i = 0; i < g_unbound_n; i++)
            printf("  %s\n", g_unbound_names[i]);
    }
    build_ctx(key, keylen, nonce, noncelen, method);
    if (va_hw)
        scan_hw(va_hw, (unsigned long)hw_len);
    for (int i = 0; i < ninit; i++) {
        unsigned long long r = call3(inits[i], 0, 0, 0);
        printf("init %#llx -> %llu/%#llx\n", inits[i], r, r);
    }

    unsigned char *buf = malloc((size_t)size + 64);
    if (!buf)
        die("malloc failed");
    for (long i = 0; i < size + 64; i++)
        buf[i] = (unsigned char)(i * 7 + 1);

    /* --afternm: 先用 beforenm 把原始密钥展开成子密钥(512B 里只用前 32B), 再用子密钥
       调 afternm。这样可以把"每记录密钥调度(beforenm)"与"CTR+GHASH 核心(afternm)"
       拆开计价。afternm 与 encrypt_detached 同形, 只是栈上传的是子密钥而不是原始密钥。 */
    unsigned char subkey[512] __attribute__((aligned(16)));
    const unsigned char *k_arg = key;
    if (va_afternm) {
        memset(subkey, 0, sizeof subkey);
        call3(va_beforenm, (unsigned long long)(uintptr_t)subkey,
              (unsigned long long)(uintptr_t)key, 0);
        k_arg = subkey;
        va_detached = va_afternm;
        printf("afternm mode: beforenm(%#llx) -> subkey %02x%02x%02x%02x...\n", va_beforenm,
               subkey[0], subkey[1], subkey[2], subkey[3]);
    }

    if (bench == 0) {
        if (!va_dispatch && !va_detached)
            return va_hw ? 0 : 2;
        memcpy(buf, pt, ptlen);
        if (va_dispatch) {
            build_ctx(key, keylen, nonce, noncelen, method);
            unsigned long long r = call3(va_dispatch, (unsigned long long)(uintptr_t)g_ctx,
                                        (unsigned long long)(uintptr_t)buf, (unsigned long long)ptlen);
            printf("ret = %llu (expect %zu)\n", r, ptlen + 16);
            printf("ct  = ");
            for (size_t i = 0; i < ptlen; i++)
                printf("%02x", buf[i]);
            printf("\ntag = ");
            for (size_t i = ptlen; i < ptlen + 16; i++)
                printf("%02x", buf[i]);
            printf("\nnonce_after = ");
            for (size_t i = 0; i < noncelen; i++)
                printf("%02x", g_ctx[0xad + i]);
            printf("\n");
        } else {
            unsigned char mac[64] = {0};
            unsigned char *ct = malloc(ptlen + 64);
            unsigned long long maclen = 0;
            int r = call_detached(va_detached, ct, mac, &maclen, buf, ptlen, NULL, 0,
                                  NULL, nonce, k_arg);
            printf("ret = %d maclen = %llu (expect 16)\n", r, maclen);
            printf("ct  = ");
            for (size_t i = 0; i < ptlen; i++)
                printf("%02x", ct[i]);
            printf("\ntag = ");
            for (size_t i = 0; i < 16; i++)
                printf("%02x", mac[i]);
            printf("\n");
            free(ct);
        }
        return 0;
    }

    /* ---- bench ---- */
    double *ns = calloc((size_t)runs, sizeof(double));
    double *mb = calloc((size_t)runs, sizeof(double));
    double cpus[64] = {0};
    unsigned long long total_bytes = 0;
    for (long r = 0; r < runs; r++) {
        if (va_dispatch) {
            /* 每条记录前重建 ctx, nonce 从初值重新开始; 计时循环内只做一次, 让引擎
               内部的 sodium_increment 逐条推进 nonce (与真实记录层一致) */
            for (int i = 0; i < 200; i++) {
                build_ctx(key, keylen, nonce, noncelen, method);
                call3(va_dispatch, (unsigned long long)(uintptr_t)g_ctx,
                      (unsigned long long)(uintptr_t)buf, (unsigned long long)size);
            }
            build_ctx(key, keylen, nonce, noncelen, method);
            double c0 = cpu_seconds(), t0 = mono_seconds();
            for (long i = 0; i < bench; i++) {
                unsigned long long ret = call3(va_dispatch, (unsigned long long)(uintptr_t)g_ctx,
                                               (unsigned long long)(uintptr_t)buf,
                                               (unsigned long long)size);
                if (ret != (unsigned long long)size + 16) {
                    fprintf(stderr, "pttool: dispatcher returned %llu at iter %ld\n", ret, i);
                    return 3;
                }
            }
            double el = mono_seconds() - t0;
            cpus[r] = cpu_seconds() - c0;
            ns[r] = el / (double)bench * 1e9;
            mb[r] = (double)size * (double)bench / el / 1e6;
        } else {
            unsigned char *ct = malloc((size_t)size + 64);
            unsigned char mac[64];
            for (int i = 0; i < 200; i++) {
                unsigned long long maclen = 0;
                call_detached(va_detached, ct, mac, &maclen, buf, (unsigned long long)size,
                              NULL, 0, NULL, nonce, k_arg);
            }
            double c0 = cpu_seconds(), t0 = mono_seconds();
            for (long i = 0; i < bench; i++) {
                unsigned long long maclen = 0;
                call_detached(va_detached, ct, mac, &maclen, buf, (unsigned long long)size,
                              NULL, 0, NULL, nonce, k_arg);
            }
            double el = mono_seconds() - t0;
            cpus[r] = cpu_seconds() - c0;
            ns[r] = el / (double)bench * 1e9;
            mb[r] = (double)size * (double)bench / el / 1e6;
            free(ct);
        }
        total_bytes = (unsigned long long)size * (unsigned long long)bench * (unsigned long long)runs;
        printf("run %ld: %9.0f ns/record  %8.1f MB/s  %.2f CPU-s/GiB\n",
               r + 1, ns[r], mb[r], cpus[r] / ((double)total_bytes / runs / 1073741824.0));
    }
    double *sn = calloc((size_t)runs, sizeof(double)), *sm = calloc((size_t)runs, sizeof(double));
    memcpy(sn, ns, (size_t)runs * sizeof(double));
    memcpy(sm, mb, (size_t)runs * sizeof(double));
    qsort(sn, (size_t)runs, sizeof(double), cmp_double);
    qsort(sm, (size_t)runs, sizeof(double), cmp_double);
    double med_ns = sn[runs / 2], med_mb = sm[runs / 2];
    double spread = 100.0 * (sm[runs - 1] - sm[0]) / med_mb;
    double cpu_med = 0;
    for (long r = 0; r < runs; r++)
        cpu_med += cpus[r];
    cpu_med /= (double)runs;
    printf("median: %9.0f ns/record  %8.1f MB/s  %.2f CPU-s/GiB   "
           "(min %.1f max %.1f MB/s, spread %.1f%%, size=%ld iters=%ld runs=%ld)\n",
           med_ns, med_mb, cpu_med / ((double)size * (double)bench / 1073741824.0),
           sm[0], sm[runs - 1], spread, size, bench, runs);
    return 0;
}
