#!/bin/bash
# run.sh -- pttool 组件级外挂 harness 的一键复现脚本.
#
#   bash run.sh build     # 生成 pt_slots.h + 编译 pttool
#   bash run.sh verify    # 字节级对拍: 派发器 + 上游 libsodium vs Go 标准库
#   bash run.sh bench     # 正式出数(中位数/离散度): 16 KiB 与 1364 B
#   bash run.sh hw        # 硬件指纹: 数目标函数里的 aese/pmull 指令
#   bash run.sh go        # 同机 Go 硬件参考列(含每记录重建 cipher 口径)
#   bash run.sh all       # build + verify + hw + go + bench
#
# 环境: macOS arm64 + Xcode CLT(clang) + go. 全部在仓库内, 不写 /tmp.
set -uo pipefail

DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR"

BIN="${BIN:-$DIR/../../../binaries/PacketTunnel}"
# 归档后注意: 这里原来是 $DIR/../../binaries/... (当时在 analysis/ptcall)。
# 归档到 Benchmark/Archive/ptcall 后要多一层 —— 这次搬家就漏了它, 所以现在写成自相对;
# 找不到时自动退到仓库根与同步夹里的副本位置。
if [[ ! -f "$BIN" ]]; then
    for c in "$DIR/../../../PacketTunnel" \
             "$HOME/Library/CloudStorage/飞牛同步-HomeNAS/ShadowCore_Original/PacketTunnel"; do
        [[ -f "$c" ]] && { BIN="$c"; break; }
    done
fi
KEY="${KEY:-000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f}"
NONCE="${NONCE:-a0a1a2a3a4a5a6a7a8a9aaab}"
PT="${PT:-000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f}"

# 关键地址 (镜像基址 0x100000000; 详见同目录 HANDOVER.md §8)
VA_DISPATCH="${VA_DISPATCH:-0x10010ea00}"   # 作者派发器 encrypt
VA_AES_DET="${VA_AES_DET:-0x1004086b0}"     # libsodium aes256gcm encrypt_detached
VA_AES_BEFORENM=0x10040749c                 # libsodium aes256gcm beforenm (密钥调度)
VA_AES_AFTERNM=0x100407804                  # libsodium aes256gcm encrypt_detached_afternm
VA_CHACHA_DET="${VA_CHACHA_DET:-0x100409920}"  # libsodium chacha20poly1305_ietf encrypt_detached

ITERS="${ITERS:-20000}"
RUNS="${RUNS:-5}"
SIZE="${SIZE:-16384}"
# AEGIS 走的是 soft 实现(≈11 MB/s), 迭代数单独给, 免得拖很久
AEGIS_ITERS="${AEGIS_ITERS:-2000}"

log() { printf '\n== %s ==\n' "$*"; }

do_build() {
    log "gen_slots.py -> pt_slots.h"
    python3 gen_slots.py "$BIN" pt_slots.h || return 1
    log "clang -O2 -I. -o pttool pttool.c"
    clang -O2 -I. -o pttool pttool.c || return 1
}

do_verify() {
    log "Go 标准库参考 (AES-256-GCM, 64 B 向量)"
    go run gcmref.go || return 1
    log "原版派发器 $VA_DISPATCH (应 ret = ptlen+16, ct/tag 与上面一致)"
    ./pttool "$BIN" "$KEY" "$NONCE" --dispatch "$VA_DISPATCH" --pt "$PT" 2>/dev/null || return 1
    log "上游 libsodium encrypt_detached $VA_AES_DET (应 ret = 0, maclen = 16)"
    ./pttool "$BIN" "$KEY" "$NONCE" --detached "$VA_AES_DET" --pt "$PT" 2>/dev/null || return 1
    log "上游 libsodium afternm $VA_AES_AFTERNM (子密钥路径; 第三条独立对拍)"
    ./pttool "$BIN" "$KEY" "$NONCE" --afternm "$VA_AES_AFTERNM" --pt "$PT" 2>/dev/null || return 1
}

do_hw() {
    log "硬件指纹 (aese/pmull 指令计数; 0 表示该函数不含 ARMv8 crypto 指令)"
    for pair in "beforenm:$VA_AES_BEFORENM:0x368" \
                "afternm:$VA_AES_AFTERNM:0xe4c" \
                "chacha20poly1305_ietf_detached:$VA_CHACHA_DET:0x1e4"; do
        name="${pair%%:*}"; rest="${pair#*:}"; va="${rest%%:*}"; len="${rest##*:}"
        printf '%-32s ' "$name"
        ./pttool "$BIN" "$KEY" "$NONCE" --hwscan "$va" "$len" 2>/dev/null | awk '/hwscan/'
    done
    log "同机 openssl 硬件参考 (16 KiB)"
    openssl speed -evp aes-256-gcm -seconds 3 2>/dev/null | tail -1
    openssl speed -evp chacha20-poly1305 -seconds 3 2>/dev/null | tail -1
}

do_go() {
    log "Go 同机参考: 16 KiB"
    go run gcmref.go -bench "$ITERS" -size 16384 -runs "$RUNS"
    log "Go 同机参考: 每记录重建 cipher(含密钥调度)"
    go run gcmref.go -bench "$ITERS" -size 16384 -runs "$RUNS" -rebuild
}

do_bench() {
    log "原版派发器 AES-256-GCM 16 KiB (iters=$ITERS runs=$RUNS)"
    ./pttool "$BIN" "$KEY" "$NONCE" --dispatch "$VA_DISPATCH" \
        --bench "$ITERS" --size 16384 --runs "$RUNS" 2>/dev/null
    log "原版派发器 AES-256-GCM 1364 B (iters=200000 runs=$RUNS)"
    ./pttool "$BIN" "$KEY" "$NONCE" --dispatch "$VA_DISPATCH" \
        --bench 200000 --size 1364 --runs "$RUNS" 2>/dev/null
    log "上游 libsodium encrypt_detached 16 KiB (对照: 去掉派发/自增层)"
    ./pttool "$BIN" "$KEY" "$NONCE" --detached "$VA_AES_DET" \
        --bench "$ITERS" --size 16384 --runs "$RUNS" 2>/dev/null
    log "上游 libsodium encrypt_detached_afternm 16 KiB (对照: 再去掉每记录密钥调度)"
    ./pttool "$BIN" "$KEY" "$NONCE" --afternm "$VA_AES_AFTERNM" \
        --bench "$ITERS" --size 16384 --runs "$RUNS" 2>/dev/null
    log "上游 libsodium chacha20poly1305_ietf 16 KiB (ref 实现, 未 pick_best)"
    ./pttool "$BIN" "$KEY" "$NONCE" --detached "$VA_CHACHA_DET" \
        --bench "$ITERS" --size 16384 --runs "$RUNS" 2>/dev/null
    log "AEGIS-128L (method 0x28) 16 KiB"
    ./pttool "$BIN" "$KEY" "$NONCE" --dispatch "$VA_DISPATCH" --method 0x28 \
        --bench "$AEGIS_ITERS" --size 16384 --runs "$RUNS" 2>/dev/null
}

case "${1:-all}" in
    build)  do_build ;;
    verify) do_verify ;;
    bench)  do_bench ;;
    hw)     do_hw ;;
    go)     do_go ;;
    all)    do_build && do_verify && do_hw && do_go && do_bench ;;
    *)      sed -n '2,13p' "$0"; exit 2 ;;
esac
