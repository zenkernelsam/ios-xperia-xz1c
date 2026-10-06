#!/bin/bash
# build.sh -- 把"引擎 + 自足 harness"做成可装的越狱 deb.
#
#   bash build.sh app     # 只出 iOS 二进制（三种构建方式见下）
#   bash build.sh deb     # 出 deb（staging 双布局 + control/postinst + trustcache + dpkg-deb）
#   bash build.sh readme  # 生成 ShadowBench-README.txt（发布时会自动生成）
#   bash build.sh publish # 推到飞牛同步目录, 并**清掉那里的旧版本**（DRY_RUN=1 只看不删）
#   bash build.sh clean   # 回收本工程自己的中间产物（clean all 连 rust 缓存与源码一起清）
#   bash build.sh all     # app + deb
#   bash build.sh run     # 在**本机(macOS)** 先搬一遍口径, 确认引擎与 harness 都是活的
#
# CPU 限流（宿主是 iPad, 机器弱）:
#   JOBS=3 THROTTLE=70 bash build.sh all   # 并行 3 个任务 + 整个进程树占空比 70%
#   QOS=background bash build.sh all       # 降到后台优先级
#   NO_LIMIT=1 bash build.sh all           # 想吃满 CPU 时用这个
#
# 交付到 iPad：产物在 build/ 下，拷到飞牛同步目录就会被送到 NAS，iPad 侧再拉过去
# （和 VirtualMac 那个 deb 同一条路）：
#   cp build/ShadowBench_*.deb "$HOME/Library/CloudStorage/飞牛同步-HomeNAS/"
# 目标机是 Dopamine(rootless)：包内以 /var/jb 为主布局，postinst 会调 jbctl trustcache add。
#
# == 包内东西与各自角色 ==
#   shadowbench-dev  设备基准探针(Go 标准库 AES-GCM 同口径): 验证链路 + 给硬件基线
#   sbench           自足跑分器: origin + Shadowsocks 服务端 + SOCKS 客户端 + 计量同进程
#                    (bench.sh 依赖 python3/sing-box/curl/ps, iPad 上不一定有)
#   shadowcore-go    ShadowCore 的 Go 原型(仓库内 cmd/shadowcore)
#   shadowcore       ShadowCore 的 Rust 内核(core/), 用户真正想知道的那一个
#   pttool           组件级外挂 harness: 直接在宿主进程里跑**原版 appex**的纯计算函数
#                    (原版那条行不靠 App/NE, 见 HANDOVER §12.6)
#
# == 三种构建方式(为什么不是一个) ==
#   go   : Go 的 GOOS=ios 强制 cgo; 本机可以走 cgo, 但为了不引变量仍用 GOOS=darwin 纯 Go
#          + vtool 把 LC_BUILD_VERSION 平台号从 macOS(1) 改成 iOS(2), 再重签名。
#          改平台号必须重签, 否则内核直接 KILL; 不要用 ldid -S(它会重建 LINKEDIT,
#          对带 LC_DYLD_CHAINED_FIXUPS 的二进制会把那条命令丢掉 --
#          VirtualMacOniPad/vz/stamp_ios.py 的注释专门警告过)。
#   c    : 用 Xcode 的 iPhoneOS SDK 直接编(本机 /Applications/Xcode.app 里有; 注意
#          xcrun 默认指向 CommandLineTools, 所以必须显式导出 DEVELOPER_DIR)。
#   rust : 本机 rustc 是 homebrew 的, 没有 rustup 也没有 aarch64-apple-ios 的 std,
#          所以用 -Z build-std=std 从 rust-src 现场编 std(配合 RUSTC_BOOTSTRAP=1),
#          链接器交给 Xcode 的 clang + -isysroot。target 目录用独立的, 免得和隔壁
#          Agent 的 cargo 抢文件锁。
#   改过平台号的二进制**不能在 macOS 上预跑**(实测 zsh: killed), 第一次运行只能在 iPad 上;
#   所以 run 模式只跑未改平台的 .macos 产物。
set -uo pipefail

DIR="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$DIR/../../../.." && pwd)"            # ShadowRocket/ (注意: 归档后在 Benchmark/Archive/ptcall/ipad, 所以是四级)
OUT="${OUT:-$DIR/build}"
WORK="${WORK:-$DIR/work}"
MIN_IOS="${MIN_IOS:-14.0}"
SDK_VER="${SDK_VER:-17.0}"
# 这台机子(宿主是 iPad)性能弱, 默认不吃满 CPU:
#   JOBS     —— 并行编译任务数, 默认 ncpu 的 70%（8 核 → 5）
#   THROTTLE —— 硬占空比限流(百分比), 例 THROTTLE=70 让整个编译进程树平均只占 70%;
#                并行度只能"少占几个核", 占空比才能把单核也限住(单文件的 cc1/rustc 能吃满一核)
#   QOS=background —— 用 taskpolicy -b 把构建降到后台优先级
#   NO_LIMIT=1 —— 想吃满时用这个
NCPU="$(sysctl -n hw.ncpu 2>/dev/null || echo 4)"
if [[ "${NO_LIMIT:-0}" == "1" ]]; then
    JOBS="${JOBS:-$NCPU}"
else
    JOBS="${JOBS:-$(( NCPU * 7 / 10 ))}"
    [[ "$JOBS" -lt 2 ]] && JOBS=2
fi
# 版本号必须单调递增。之前写成 "0.3.$(提交数)" —— 前缀写死后被提交数追上, 就会出现
# 0.3.367 **低于** 旧包 0.4.320.3（Debian 比版本是分段数值比较: 4 > 3）, dpkg/apt 会把它
# 当成降级。现在直接用 1.0.<提交数>: 1.0 高于所有旧版, 且提交数只增不减。
VERSION="${VERSION:-1.0.$(git -C "$REPO/.." rev-list --count HEAD 2>/dev/null || echo 0)}"
# 包内内核的版本: 取"**最后一次改动 ShadowCore 的提交**"而不是仓库 HEAD —— 后者会被我自己
# 那些 harness/文档提交推着走, 写出来会让人以为内核变了(两者在不同的树里, 很容易搞混)。
# 内核目录名: 2026-10-06 起 ShadowCore 更名为 **ShadowCore-Legacy**(本项目停做;
# Windows 端的 ShadowCore-Next 由另一条线维护)。再改名只改这一个变量即可。
# 必须在下面第一次用到它之前定义(set -u 下用后定义会直接报 unbound —— 已踩过)。
KERNEL_DIR_NAME="${KERNEL_DIR_NAME:-ShadowCore-Legacy}"
# 注意 pathspec 是**相对仓库根**的: 仓库里是 ShadowRocket/ShadowCore-Legacy, 写成 ShadowCore 会取到空
# (已踩过: 那个版本包内 Kernel-Revision 字段是空的)。取不到就回退到该目录的 HEAD。
KERNEL_PATH="$(basename "$REPO")/$KERNEL_DIR_NAME"
KERNEL_REV="$(git -C "$REPO/.." log -1 --format=%h -- "$KERNEL_PATH" 2>/dev/null)"
[[ -n "$KERNEL_REV" ]] || KERNEL_REV="$(git -C "$REPO/$KERNEL_DIR_NAME" rev-parse --short HEAD 2>/dev/null)"
[[ -n "$KERNEL_REV" ]] || KERNEL_REV=unknown
KERNEL_DATE="$(git -C "$REPO/.." log -1 --format=%cd --date=format:'%Y-%m-%d %H:%M' -- "$KERNEL_PATH" 2>/dev/null)"
PKG_NAME="com.shadowbench.engines"
ARCH="iphoneos-arm64"

# hash_of <file>: CDHash(与 trustcache 用的是同一个值)。
hash_of() { ldid -h "$1" 2>/dev/null | sed -n 's/^CDHash=//p' | head -1; }

# name : kind : 模块目录 : 目标
# sing-box / xray-core 的源码拉到 $WORK/src 下(浅克隆, 版本与已装的 macOS 版同 tag),
# 这个目录已经被 .gitignore 盖住(Benchmark/Archive/ptcall/ipad/work/), 不会污染仓库。
BINS=(shadowbench-dev:go:"$DIR":devbench.go
      sbench:go:"$DIR":sbench.go
      shadowcore-go:go:"$REPO/$KERNEL_DIR_NAME":./cmd/shadowcore
      shadowcore:rust:"$REPO/$KERNEL_DIR_NAME/core":shadowcore
      pttool:c:"$DIR/..":pttool.c
      sing-box:go:"$WORK/src/sing-box":./cmd/sing-box
      xray:go:"$WORK/src/xray-core":./main)

mkdir -p "$OUT" "$WORK"
need() { command -v "$1" >/dev/null || { echo "missing: $1" >&2; exit 1; }; }

# Xcode 环境: 三个变量导出后 c/rust 都用它; 缺 Xcode 就明确报错而不是悄悄降级
xcode_env() {
    if [[ ! -d /Applications/Xcode.app ]]; then
        echo "Xcode.app not found -- c/rust 目标编不了(c 需要 iPhoneOS SDK)" >&2
        return 1
    fi
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
    SDK="$(xcrun --sdk iphoneos --show-sdk-path)" || return 1
    TC="$DEVELOPER_DIR/Toolchains/XcodeDefault.xctoolchain/usr/bin"
    [[ -x "$TC/clang" ]] || { echo "no clang in Xcode toolchain" >&2; return 1; }
    # compiler-rt: aws-lc 的目标文件引用 ___chkstk_darwin(大栈帧的栈探测), 它由 libclang_rt.ios.a
    # 提供。而 rustc 链接时带 -nodefaultlibs, 不会自动带上它 → 必须手动 -L + -lclang_rt.ios,
    # 否则表现为 "Undefined symbols: ___chkstk_darwin"。
    CLANG_RT="$(ls -d "$DEVELOPER_DIR"/Toolchains/XcodeDefault.xctoolchain/usr/lib/clang/*/lib/darwin 2>/dev/null | head -1)"
    [[ -n "$CLANG_RT" && -f "$CLANG_RT/libclang_rt.ios.a" ]] || {
        echo "libclang_rt.ios.a not found under $CLANG_RT" >&2; return 1; }
}

platform_of() { dyld_info -platform "$1" 2>/dev/null | awk '/iOS|macOS/{print $1, $2}'; }

sign_and_check() { # $1 = binary
    # 带 entitlements 签名: pttool 要 RX 映射(dynamic-codesigning), 其余要绕沙箱/容器。
    # 参照 VirtualMacOniPad 在设备上验证过的做法(codesign --entitlements + --generate-entitlement-der)。
    codesign -f -s - --entitlements "$DIR/ents/shadowbench.ents.xml" \
        --generate-entitlement-der "$1" >/dev/null 2>&1 || return 1
    dyld_info -platform "$1" | grep -q "iOS" || {
        echo "$(basename "$1"): platform is not iOS after build" >&2; return 1; }
    # 确认 entitlements 真的写进去了(否则设备上会因为缺 dynamic-codesigning 在 mprotect 处挂)
    codesign -d --entitlements - "$1" 2>/dev/null | grep -q "dynamic-codesigning" || {
        echo "$(basename "$1"): entitlements missing" >&2; return 1; }
    printf '     %-16s %s   %s\n' "$(basename "$1")" "$(platform_of "$1")" "$(du -h "$1" | awk '{print $1}')"
}

# throttle_run <pct> <cmd...>: 按占空比限流整棵构建进程树。
# macOS 没有 setsid, 所以用 bash 的作业控制(set -m)让后台任务自成进程组,
# 再用 kill -STOP/-CONT 带走负号(=整组)信号。pct 空或 ≥100 则直接跑。
throttle_run() {
    local pct=$1; shift
    if [[ -z "$pct" || "$pct" -ge 100 ]]; then "$@"; return $?; fi
    local cycle=0.20 on off
    on=$(awk -v p="$pct" -v c="$cycle" 'BEGIN{printf "%.3f", c*p/100}')
    off=$(awk -v p="$pct" -v c="$cycle" 'BEGIN{printf "%.3f", c*(100-p)/100}')
    set -m
    "$@" & local pid=$!
    set +m
    while kill -0 "$pid" 2>/dev/null; do
        kill -CONT -"$pid" 2>/dev/null || true
        sleep "$on"
        kill -STOP -"$pid" 2>/dev/null || true
        sleep "$off"
    done
    wait "$pid"
}

# build_cmd <cmd...>: 按 QOS/THROTTLE 设置包一层再跑
build_cmd() {
    if [[ "${QOS:-}" == "background" ]]; then
        throttle_run "${THROTTLE:-}" taskpolicy -b "$@"
    else
        throttle_run "${THROTTLE:-}" "$@"
    fi
}

build_one() { # $1 name $2 kind $3 dir $4 target
    local name=$1 kind=$2 dir=$3 target=$4
    echo "  -- $name ($kind)"
    case $kind in
    go)
        # 先出 macOS 版留着做本地干跑(run 模式), 再改平台号出 iOS 版
        ( cd "$dir" && GOOS=darwin GOARCH=arm64 CGO_ENABLED=0 \
            build_cmd go build -p "$JOBS" -trimpath -ldflags "-s -w" -o "$OUT/$name.macos" "$target" ) || return 1
        vtool -set-build-version ios "$MIN_IOS" "$SDK_VER" -replace \
            -output "$OUT/$name" "$OUT/$name.macos" || return 1
        ;;
    c)
        xcode_env || return 1
        "$TC/clang" -target "arm64-apple-ios$MIN_IOS" -isysroot "$SDK" -O2 \
            -I "$DIR/.." -o "$OUT/$name" "$dir/$target" || return 1
        ;;
    rust)
        xcode_env || return 1
        # NUM_JOBS / CMAKE_BUILD_PARALLEL_LEVEL 是给 C 子构建(ring, aws-lc-sys, libsqlite3-sys,
        # mlua vendored)用的 —— 它们自己会按这两个变量开并行 make, 不限它们就等于没限。
        ( cd "$dir" && \
          CARGO_TARGET_DIR="$WORK/rust-ios-target" RUSTC_BOOTSTRAP=1 \
          NUM_JOBS="$JOBS" CMAKE_BUILD_PARALLEL_LEVEL="$JOBS" \
          CARGO_TARGET_AARCH64_APPLE_IOS_LINKER="$TC/clang" \
          CC_aarch64_apple_ios="$TC/clang" CXX_aarch64_apple_ios="$TC/clang++" \
          CFLAGS_aarch64_apple_ios="-isysroot $SDK -target arm64-apple-ios$MIN_IOS" \
          CARGO_TARGET_AARCH64_APPLE_IOS_RUSTFLAGS="-C link-arg=-isysroot -C link-arg=$SDK -C link-arg=-target -C link-arg=arm64-apple-ios$MIN_IOS -C link-arg=-L$CLANG_RT -C link-arg=-lclang_rt.ios" \
          build_cmd cargo build --release -j "$JOBS" --target aarch64-apple-ios -Z build-std=std ) || return 1
        cp "$WORK/rust-ios-target/aarch64-apple-ios/release/$target" "$OUT/$name" || return 1
        ;;
    *) echo "unknown kind: $kind" >&2; return 1 ;;
    esac
    sign_and_check "$OUT/$name"
}

build_app() { # 可选的 $1: 只编这个名字(隔壁 Agent 的 WIP 弄坏某个目标时用得上)
    local only=${1:-}
    need go; need vtool; need codesign; need dyld_info
    echo "== build iOS binaries${only:+ (only: $only)}"
    for spec in "${BINS[@]}"; do
        IFS=: read -r n kind dir target <<<"$spec"
        [[ -n "$only" && "$n" != "$only" ]] && continue
        build_one "$n" "$kind" "$dir" "$target" || return 1
    done
}

build_deb() {
    need dpkg-deb; need ldid
    for spec in "${BINS[@]}"; do
        [[ -f "$OUT/${spec%%:*}" ]] || { echo "run 'build.sh app' first (missing ${spec%%:*})" >&2; return 1; }
    done

    STAGE="$(mktemp -d -t shadowbench-deb.XXXXXX)"
    trap 'rm -rf "$STAGE"' EXIT
    # mktemp 给 0700；deb 里 './' 的权限会被 dpkg 当成根目录权限，必须先放开
    chmod 755 "$STAGE"
    mkdir -p "$STAGE/DEBIAN" \
             "$STAGE/var/jb/usr/bin" \
             "$STAGE/var/jb/usr/share/shadowbench" \
             "$STAGE/var/jb/usr/share/shadowbench/tmp" \
             "$STAGE/var/root/ShadowBench"

    for spec in "${BINS[@]}"; do
        name=${spec%%:*}
        install -m 755 "$OUT/$name" "$STAGE/var/jb/usr/bin/$name"
        install -m 755 "$OUT/$name" "$STAGE/var/root/ShadowBench/$name"
    done

    # 一条命令跑完全部体检+基线+四引擎+原版行, 并汇总成一个文件(丢进同步夹就能回传)
    cat > "$STAGE/var/jb/usr/bin/shadowbench-report" <<'EOS'
#!/bin/sh
# 只能跑一个命令时用这个。它把下面四件事依次做完, 全部写进一个文件:
#   1) selftest(环境/二进制/签名/能不能跑)  2) 设备硬件基线
#   3) 四引擎对照(aes-256-gcm, conns 1 与 8)  4) 原版 appex 的每记录 AEAD(若已放好)
# 输出: $SB_OUT (默认 /var/jb/usr/share/shadowbench/shadowbench-report.txt)
# 在 iPad 上把这个文件丢进飞牛同步目录, 它会自动同步回 VM。
# 参数: SIZE_MB / RUNS / CONNS / SB_BIN_DIR / SB_PACKETTUNNEL 均可覆盖。
# 不往别人的地盘写东西: 临时文件与报告都放在包自己拥有的目录里, 卸载时 dpkg 一并收走。
BIN_DIR="${SB_BIN_DIR:-/var/jb/usr/bin}"
[ -x "$BIN_DIR/sbench" ] || BIN_DIR="${SB_BIN_DIR:-/var/root/ShadowBench}"
TMPDIR="${SB_TMPDIR:-/var/jb/usr/share/shadowbench/tmp}"
mkdir -p "$TMPDIR" 2>/dev/null || TMPDIR=/tmp
export TMPDIR
OUT="${SB_OUT:-/var/jb/usr/share/shadowbench/shadowbench-report.txt}"
# 写不了就退到我们的临时目录, 而不是默默失败(tee 会报错但屏幕上还是有输出)
if ! mkdir -p "$(dirname "$OUT")" 2>/dev/null; then OUT="$TMPDIR/shadowbench-report.txt"; fi
# 子脚本优先从 BIN_DIR 找, 找不到就退回"本脚本所在目录"。
# 设备上两者是同一个目录, 但换布局(或用 SB_BIN_DIR 只指一组二进制)时,
# 硬只认 BIN_DIR 会让第 3/4 节静默失败 —— 已实际撞到过(整份报告 3.3 秒就跑完了)。
SELF_DIR="$(cd "$(dirname "$0")" && pwd)"
pick_script() {
    if [ -x "$BIN_DIR/$1" ]; then echo "$BIN_DIR/$1"; else echo "$SELF_DIR/$1"; fi
}
SC_ALL="$(pick_script shadowbench-all)"
SC_ORIG="$(pick_script shadowbench-original)"
SZ="${SIZE_MB:-64}"; RN="${RUNS:-5}"; CN="${CONNS:-1 8}"
{
    echo "== shadowbench report"
    date 2>/dev/null || true
    sysctl -n hw.model 2>/dev/null || true
    sysctl -n kern.osversion 2>/dev/null || true
    echo
    echo "== 0) 这份报告量的是哪一版（否则数字无法归因）"
    BI="${SB_BUILD_INFO:-/var/jb/usr/share/shadowbench/BUILD-INFO.txt}"
    if [ -f "$BI" ]; then
        cat "$BI"
    else
        echo "  BUILD-INFO.txt missing ($BI)"
        echo "  WARNING: 无法确认这份数字对应哪版内核, 回传时请一并说明"
    fi
    echo
    echo "== 1) selftest"
    "$BIN_DIR/sbench" selftest --bin-dir "$BIN_DIR" 2>&1
    echo
    echo "== 2) device baseline (Go AES-256-GCM, same metric as pttool)"
    "$BIN_DIR/shadowbench-dev" 2>&1
    echo
    echo "== 3) four engines, aes-256-gcm, size ${SZ} MiB, runs ${RN}, conns [${CN}]"
    if [ ! -x "$SC_ALL" ]; then
        echo "  MISSING: $SC_ALL (check the install)"
    else
        SIZE_MB="$SZ" RUNS="$RN" CONNS="$CN" SB_BIN_DIR="$BIN_DIR" SB_OUT=none \
            "$SC_ALL" 2>&1
    fi
    if [ -x "$BIN_DIR/pttool" ] && [ -x "$SC_ORIG" ] && [ -f "${SB_PACKETTUNNEL:-/var/jb/usr/share/shadowbench/PacketTunnel}" ]; then
        echo
        echo "== 4) original engine (component-level, per-record AEAD)"
        RUNS="$RN" SB_BIN_DIR="$BIN_DIR" \
            "$SC_ORIG" "${SB_PACKETTUNNEL:-/var/jb/usr/share/shadowbench/PacketTunnel}" 2>&1
    else
        echo
        echo "== 4) original engine: SKIPPED (put the decrypted appex at"
        echo "   /var/jb/usr/share/shadowbench/PacketTunnel to include this row)"
    fi
} | tee "$OUT"
echo
echo "[shadowbench] report written to: $OUT"
echo "[shadowbench] move that file into the 飞牛同步 folder on this device to bring it back to the VM"
EOS
    chmod 755 "$STAGE/var/jb/usr/bin/shadowbench-report"

    # 上机自检: 跑分之前先把"环境/二进制/原版 appex"每一环验一遍
    cat > "$STAGE/var/jb/usr/bin/shadowbench-selftest" <<'EOS'
#!/bin/sh
# 跑分前先跑这个。它会自己解析 Mach-O(确认 arm64/iOS/已签名)、真的 exec 一次每个
# 二进制(这是唯一能验证 trustcache/entitlements 生效的办法), 并报 PacketTunnel 在不在。
# 想只看结构不跑二进制: shadowbench-selftest --skip-exec
# 调试用: SB_BIN_DIR=<目录> 可换掉二进制目录(本机用 macOS 产物先于跑一遍)
BIN_DIR="${SB_BIN_DIR:-/var/jb/usr/bin}"
[ -x "$BIN_DIR/sbench" ] || BIN_DIR="${SB_BIN_DIR:-/var/root/ShadowBench}"
exec "$BIN_DIR/sbench" selftest --bin-dir "$BIN_DIR" "$@"
EOS
    chmod 755 "$STAGE/var/jb/usr/bin/shadowbench-selftest"

    # 四行一次跑完: 一个进程、共用同一个 origin + SS 服务端实例, 所以行间可直接互比。
    cat > "$STAGE/var/jb/usr/bin/shadowbench-all" <<'EOS'
#!/bin/sh
# 四引擎对照(全在同一进程内量, 共用同一对 origin/SS 服务端):
#   SIZE_MB=64 RUNS=5 CONNS="1 8" shadowbench-all
# 输出同时落一份到 SB_OUT(默认包自己目录下的 shadowbench-report.txt),
# 方便把结果直接丢进飞牛同步夹再回传(不必手抄屏幕):
#   SB_OUT=/var/jb/usr/share/shadowbench/x.txt shadowbench-all
# 调试用: SB_BIN_DIR=<目录> 可换掉二进制目录。
BIN_DIR="${SB_BIN_DIR:-/var/jb/usr/bin}"
[ -x "$BIN_DIR/sbench" ] || BIN_DIR="${SB_BIN_DIR:-/var/root/ShadowBench}"
# 内核把它的一堆临时文件放在 std::env::temp_dir()(规则库 .db、lua 脚本、roots der、quic 目录)。
# ssh 进来的 shell 里 TMPDIR 不一定是 root 可写的, 所以显式给一个并导出——否则引擎可能
# 在启动阶段就因写不了规则库而挂, 而且报错点看起来很偏。
TMPDIR="${SB_TMPDIR:-/var/jb/usr/share/shadowbench/tmp}"
mkdir -p "$TMPDIR" 2>/dev/null || TMPDIR=/tmp
export TMPDIR
# 注意 Rust 内核用 sc 模板(顶层 listen), Go 原型用 go 模板(inbounds[]), 两者 schema 不同
# 参数用 set -- / "$@" 拼: 不能先拼成字符串再展开 —— sing-box 的 args 是 "run -c",
# 带空格, 展开时会被拆成两个词, sbench 收到 5 段就会报 usage（已踩过）。
set -- --size-mb "${SIZE_MB:-64}" --runs "${RUNS:-5}" --conns "${CONNS:-1 8}" \
    --cipher "${CIPHER:-aes-256-gcm}"
rows=0
if [ -x "$BIN_DIR/shadowcore" ]; then
    set -- "$@" --row "ShadowCore|$BIN_DIR/shadowcore|-config|sc"; rows=$((rows+1))
fi
if [ -x "$BIN_DIR/shadowcore-go" ]; then
    set -- "$@" --row "ShadowCore-go|$BIN_DIR/shadowcore-go|-config|go"; rows=$((rows+1))
fi
if [ -x "$BIN_DIR/xray" ]; then
    set -- "$@" --row "Xray|$BIN_DIR/xray|-c|xr"; rows=$((rows+1))
fi
if [ -x "$BIN_DIR/sing-box" ]; then
    set -- "$@" --row "sing-box|$BIN_DIR/sing-box|run -c|sb"; rows=$((rows+1))
fi
if [ "$rows" -eq 0 ]; then echo "no engine binary in $BIN_DIR" >&2; exit 1; fi
SB_OUT="${SB_OUT:-/var/jb/usr/share/shadowbench/shadowbench-report.txt}"
out=""
case "$SB_OUT" in ""|"none") ;; *) out="$SB_OUT";; esac
if [ -n "$out" ]; then
    mkdir -p "$(dirname "$out")" 2>/dev/null || true
    echo "[shadowbench] $rows row(s), result also -> $out"
    "$BIN_DIR/sbench" run "$@" | tee "$out"
    exit $?
fi
"$BIN_DIR/sbench" run "$@"
exit $?
EOS
    chmod 755 "$STAGE/var/jb/usr/bin/shadowbench-all"

    # 设备上一条命令跑完整口径（direct 基线 + ShadowCore 两行）
    cat > "$STAGE/var/jb/usr/bin/shadowbench-run" <<'EOS'
#!/bin/sh
# 在 iPad 上跑: direct 基线 + ShadowCore(Rust 内核, 回落到 Go 原型)。
#   SIZE_MB=64 RUNS=5 CONNS="1 8" shadowbench-run
# 调试用: SB_BIN_DIR=<目录> 可换掉二进制目录。
BIN_DIR="${SB_BIN_DIR:-/var/jb/usr/bin}"
[ -x "$BIN_DIR/sbench" ] || BIN_DIR="${SB_BIN_DIR:-/var/root/ShadowBench}"
# 与 shadowbench-all 同理: 内核的临时文件走 std::env::temp_dir(), 显式给一个可写目录
TMPDIR="${SB_TMPDIR:-/var/jb/usr/share/shadowbench/tmp}"
mkdir -p "$TMPDIR" 2>/dev/null || TMPDIR=/tmp
export TMPDIR
ENG="$BIN_DIR/shadowcore"          # Rust 内核
[ -x "$ENG" ] || ENG="$BIN_DIR/shadowcore-go"
if [ ! -x "$ENG" ]; then echo "no engine binary in $BIN_DIR" >&2; exit 1; fi
exec "$BIN_DIR/sbench" run \
    --engine-name ShadowCore \
    --engine-bin "$ENG" \
    --engine-args -config \
    --engine-config sc \
    --cipher "${CIPHER:-aes-256-gcm}" \
    --size-mb "${SIZE_MB:-64}" --runs "${RUNS:-5}" --conns "${CONNS:-1 8}"
EOS
    chmod 755 "$STAGE/var/jb/usr/bin/shadowbench-run"

    # 原版那一行：pttool 不打包 PacketTunnel(那是用户的 app 代码), 让用户把砸壳 appex
    # 放到约定位置, 脚本负责对拍 + 出数。同步目录里已经有 PacketTunnel, 直接拷过来即可。
    cat > "$STAGE/var/jb/usr/bin/shadowbench-original" <<'EOS'
#!/bin/sh
# 量原版引擎的每记录 AEAD（组件级外挂, 不需要 App/NE）。
#   ./shadowbench-original [PacketTunnel 路径]
# 调试用: SB_BIN_DIR=<目录> 可换掉二进制目录。
PT="${1:-${SB_PACKETTUNNEL:-/var/jb/usr/share/shadowbench/PacketTunnel}}"
BIN_DIR="${SB_BIN_DIR:-/var/jb/usr/bin}"
[ -x "$BIN_DIR/pttool" ] || BIN_DIR="${SB_BIN_DIR:-/var/root/ShadowBench}"
TMPDIR="${SB_TMPDIR:-/var/jb/usr/share/shadowbench/tmp}"
mkdir -p "$TMPDIR" 2>/dev/null || TMPDIR=/tmp
export TMPDIR
KEY=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f
NONCE=a0a1a2a3a4a5a6a7a8a9aaab
if [ ! -f "$PT" ]; then
    echo "put the decrypted appex at $PT (or pass a path)" >&2; exit 2
fi
echo "== byte-exact check (ct/tag 应与 Go 标准库一致)"
"$BIN_DIR/pttool" "$PT" "$KEY" "$NONCE" --dispatch 0x10010ea00 \
    --pt 000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f
echo "== per-record AEAD (16 KiB, median of ${RUNS:-5})"
"$BIN_DIR/pttool" "$PT" "$KEY" "$NONCE" --dispatch 0x10010ea00 \
    --bench 20000 --size 16384 --runs "${RUNS:-5}"
EOS
    chmod 755 "$STAGE/var/jb/usr/bin/shadowbench-original"

    # trustcache 清单：rootful 越狱要它才肯 exec 自签二进制；rootless 走 jbctl。
    tc="$STAGE/var/jb/usr/share/shadowbench/trustcache.txt"
    : > "$tc"
    while IFS= read -r -d '' f; do
        file "$f" | grep -q 'Mach-O' || continue
        h="$(ldid -h "$f" | sed -n 's/^CDHash=//p')"
        [[ -n "$h" ]] || { echo "no CDHash: $f" >&2; return 1; }
        printf '%s\t/%s\n' "$h" "${f#"$STAGE/"}" >> "$tc"
    done < <(find "$STAGE" -type f -print0)

    # 溯源：数字回来时必须知道量的是**哪一版内核**，否则这份测量没有意义。
    # 写进包自己的目录(卸载时一并删)，并由 shadowbench-report 打在最前面。
    local info="$STAGE/var/jb/usr/share/shadowbench/BUILD-INFO.txt"
    {
        echo "package        $PKG_NAME $VERSION ($ARCH)"
        echo "built          $(date '+%Y-%m-%d %H:%M:%S %z')"
        echo "built on       $(uname -s -m) / $(sw_vers -productVersion 2>/dev/null || echo unknown)"
        echo "shadowcore rev $KERNEL_REV  (last commit touching ShadowCore, $KERNEL_DATE)"
        echo "harness rev    $(git -C "$REPO/.." rev-parse --short HEAD 2>/dev/null || echo unknown) (git, Patch repo)"
        echo
        printf '%-16s %12s  %-44s %8s\n' name size cdhash sha256
        for b in "${BINS[@]}"; do
            local f="$STAGE/var/jb/usr/bin/${b%%:*}"
            [[ -f "$f" ]] || continue
            printf '%-16s %12s  %-44s %8s\n' "$(basename "$f")" "$(stat -f%z "$f")" \
                "$(hash_of "$f")" "$(shasum -a 256 "$f" | cut -c1-8)"
        done
        for b in shadowbench-run shadowbench-original shadowbench-all shadowbench-selftest shadowbench-report; do
            local f="$STAGE/var/jb/usr/bin/$b"
            [[ -f "$f" ]] && printf '%-16s %12s  %-44s %8s\n' "$b" "$(stat -f%z "$f")" "(script)" \
                "$(shasum -a 256 "$f" | cut -c1-8)"
        done
    } > "$info"
    echo "  info  $info"

    cp "$DIR/deb/DEBIAN/control" "$DIR/deb/DEBIAN/postinst" "$DIR/deb/DEBIAN/prerm" \
        "$DIR/deb/DEBIAN/postrm" "$STAGE/DEBIAN/"
    chmod 755 "$STAGE/DEBIAN/postinst" "$STAGE/DEBIAN/prerm" "$STAGE/DEBIAN/postrm"
    sed -i '' -e "s/@VERSION@/$VERSION/g" \
        -e "s/@MIN_IOS@/$MIN_IOS/g" \
        -e "s/@KERNEL_REV@/$KERNEL_REV/g" \
        -e "s/@INSTALLED_SIZE@/$(du -sk "$STAGE" | awk '{print $1}')/g" \
        "$STAGE/DEBIAN/control"

    find "$STAGE" -type f \( -name .DS_Store -o -name '._*' \) -delete
    xattr -cr "$STAGE" 2>/dev/null || true

    DEB="$OUT/ShadowBench_${VERSION}.deb"
    dpkg-deb --root-owner-group --build "$STAGE" "$DEB" || return 1
    dpkg-deb --info "$DEB" | sed -n '1,12p'
    echo "== payload"
    dpkg-deb --contents "$DEB" | awk '{print $1, $6}'
    echo "built: $DEB"
}

# run: 先在本机(macOS) 把口径搬一遍(只跑 go 那三件未改平台的 .macos 产物)
run_local() {
    need go
    echo "== local dry run (macOS binaries, same code that goes to the iPad)"
    ( cd "$DIR" && GOOS=darwin GOARCH=arm64 CGO_ENABLED=0 go build -o "$OUT/sbench.macos" sbench.go ) || return 1
    ( cd "$REPO/ShadowCore" && GOOS=darwin GOARCH=arm64 CGO_ENABLED=0 \
        go build -o "$OUT/shadowcore-go.macos" ./cmd/shadowcore ) || return 1
    "$OUT/sbench.macos" run \
        --engine-name ShadowCore --engine-bin "$OUT/shadowcore-go.macos" \
        --engine-args -config --engine-config go \
        --size-mb "${SIZE_MB:-32}" --runs "${RUNS:-3}" --conns "${CONNS:-1 8}"
}

# write_readme: 生成与当前版本对应的说明书。用户已经问过两次"Filza 怎么装""怎么删"，
# 所以把该说的话写在 deb 旁边，而不是只活在聊天里。发布时自动生成。
write_readme() {
    # 版本号默认取当前 VERSION, 但发布时会把**那个 deb 自己的版本**传进来 —— 否则
    # README 写 1.0.390 而包叫 1.0.383（构建后又有新提交就会这样, 已经出现过一次）。
    local v="${1:-$VERSION}"
    local f="$OUT/ShadowBench-README.txt"
    cat > "$f" <<EOS
ShadowBench $v -- 越狱 iPad 上的四个引擎对照
================================================

这是一份自足的跑分包：引擎（ShadowCore 的 Rust 内核与 Go 原型、Xray、sing-box、以及
量原版 Shadowrocket 的那个 pttool）、本机 SS 服务端与 SOCKS 客户端、计量逻辑全在里面，
不依赖 python/curl/ps（越狱设备上不一定有）。

装（Filza 里点安装也行，就是走 dpkg）
------------------------------------
sudo dpkg -i /var/mobile/Documents/ShadowBench_$v.deb
装完 dpkg 会自己跑一次可执行性检查并打印结果：
  exec check OK           -> 可以跑
  KILLED (exit 137)       -> 自签没进 trustcache，见下面"常见问题"

跑（一条命令就够；装在 VM 上实测 30 秒，iPad 更慢）
-----------------------------------------------
/var/jb/usr/bin/shadowbench-report
它依次做四件事并把全部输出写进一个文件：
  1) 环境/二进制/平台/签名/加载能力自检
  2) 设备硬件基线（Go 标准库 AES-256-GCM，用来回答"这台机器的 AEAD 上限大约多少"）
  3) 四引擎对照：aes-256-gcm，64 MiB，5 轮取中位，并发 1 与 8
  4) 原版 appex 的每记录 AEAD（若已把 PacketTunnel 放好）
想分开跑：shadowbench-selftest / shadowbench-dev / shadowbench-all / shadowbench-original

回传结果（不用手抄）
------------------
把 /var/jb/usr/share/shadowbench/shadowbench-report.txt
丢进 iPad 上飞牛同步的目录，它就会同步到 NAS，再出现在小机器（VM）的同步夹里，我直接读。

原版那一行（可选）
----------------
把砸壳的 PacketTunnel（约 9 MB，同步夹里已有一份）放到
  /var/jb/usr/share/shadowbench/PacketTunnel
再跑一次 shadowbench-report 就会多出这一行。

卸载（一点不剩地删）
-------------------
sudo dpkg -r com.shadowbench.engines
包内文件（含它自己的临时目录）都会被删；只有你放进去的 PacketTunnel
与你自己拷出去的 report 副本不属包内资产，会被留下。

常见问题
--------
- exec check 报 KILLED (exit 137)：自签二进制没进 trustcache。补救：
    awk '{print \$1}' /var/jb/usr/share/shadowbench/trustcache.txt   # 列出 CDHash
    jbctl trustcache add <每个 hash>
- 某一行 FAIL to start：下面会跟着一段日志尾巴，把那段回传即可。
- 想换 payload/轮数/并发：SIZE_MB=128 RUNS=7 CONNS="1 8 16" /var/jb/usr/bin/shadowbench-report
- 想跑第二套 cipher：/var/jb/usr/bin/sbench run --cipher chacha20-ietf-poly1305 ...
  （注意 ShadowCore-go 的 SS 后端只支持 aes-128/256-gcm，那一行会直接 FAIL）

口径与注意事项
------------
- 所有行都在同一个进程内量，共用同一对 origin/SS 服务端，所以只有同一份报告内部的行间可比。
- 主口径是 CPU-s/GiB（每 GiB 吞吐耗多少秒 CPU），它比 MB/s 跨窗口稳。
- 原版那一行是**组件级外挂**（直接调 appex 里的纯计算函数），与三个 SOCKS 行不是同一层次。
- 第 2 节（Go AES-GCM）与第 4 节（原版 appex）**指标形状相同**（16 KiB、每记录密钥调度、
  取中位）但**实现不同**：Go 是 8 块并行 + aese/pmull，原版 libsodium 是单块串行。
  所以同一台机器上两者就相差好几倍（VM 上实测 352.6 MB/s 对 ~1300 MB/s）。
  第 2 节的用途是给出**这台机器的上限**，不是预测原版应该跑多少。
- 单位区别：第 2 节同时给出 MiB/s 与 MB/s（两者差 4.9%）；原版那条梯子用的是十进制 MB/s。
- 同一份报告内部的 MB/s 也可能因为机器忙而整体漂（实测同参数两次差 1.5×）。看到
  数字偏小先看 CPU-s/GiB 与 spread，不要直接当成引擎变差/变好了。
EOS
    echo "  readme $f"
}

# publish: 把 deb 推到飞牛同步目录, 并**把该目录里的旧版本清掉**（用户明确要求:
# 那个同步夹不要堆旧包）。做法照搬 WitchOnTheHolyNight_iOS/tools/publish.sh 的约定:
#   * 同步目录优先取 $SYNC_DIR, 否则自动探测 ~/Library/CloudStorage/飞牛同步-*
#     （名字被改过几次, 不能写死）;
#   * 只删自己这一族(ShadowBench_*.deb), 绝不动目录里别人的文件;
#   * 本机 build/ 里的旧包也一并清（同他们连 dist 一起清的做法）。
# DRY_RUN=1 只看不删。保持最新几份用 KEEP=<n>, 默认 1。
publish() {
    local deb="${1:-}"
    if [[ -z "$deb" ]]; then
        deb="$(ls -t "$OUT"/ShadowBench_*.deb 2>/dev/null | head -1)"
    fi
    [[ -n "$deb" && -f "$deb" ]] || { echo "no deb to publish (run 'build.sh deb' first)" >&2; return 1; }

    local sync="${SYNC_DIR:-}"
    if [[ -z "$sync" ]]; then
        sync="$(ls -dt "$HOME"/Library/CloudStorage/飞牛同步-* 2>/dev/null | head -1)"
    fi
    [[ -n "$sync" && -d "$sync" ]] || { echo "sync dir not found (set SYNC_DIR)" >&2; return 1; }

    local keep="${KEEP:-1}" base dry="${DRY_RUN:-0}"
    base="$(basename "$deb")"
    local readme="$OUT/ShadowBench-README.txt"
    # README 按**即将发布的这个包**重新生成, 保证写的版本号与命令里的包名一致
    write_readme "$(basename "$deb" .deb | sed 's/^ShadowBench_//')" >/dev/null
    if [[ "$dry" != "1" ]]; then
        cp -f "$deb" "$sync/$base" || return 1
        cp -f "$readme" "$sync/ShadowBench-README.txt" || return 1
    fi
    printf '  published %s -> %s (%s)\n' "$base" "$sync" "$(du -h "$deb" | awk '{print $1}')"

    # 同步夹: 同类只留最新 $keep 份
    local n=0 old
    while IFS= read -r old; do
        n=$((n + 1))
        [[ $n -le $keep ]] && continue
        if [[ "$dry" == "1" ]]; then
            printf '  would remove %s\n' "$(basename "$old")"
        else
            rm -f "$old" && printf '  removed old (sync) %s\n' "$(basename "$old")"
        fi
    done < <(ls -t "$sync"/ShadowBench_*.deb 2>/dev/null)

    # 本机 build/: 同样只留最新 $keep 份
    n=0
    while IFS= read -r old; do
        n=$((n + 1))
        [[ $n -le $keep ]] && continue
        [[ "$(dirname "$old")" == "$OUT" && "$(basename "$old")" == "$base" ]] && continue
        if [[ "$dry" == "1" ]]; then
            printf '  would remove (local) %s\n' "$(basename "$old")"
        else
            rm -f "$old" && printf '  removed old (local) %s\n' "$(basename "$old")"
        fi
    done < <(ls -t "$OUT"/ShadowBench_*.deb 2>/dev/null)

    if [[ "$dry" != "1" ]]; then
        echo "  sha256 $(shasum -a 256 "$sync/$base" | awk '{print $1}')"
    fi
    echo "== sync dir now:"
    ls -la "$sync"/ShadowBench_*.deb 2>/dev/null | awk '{print "  ", $5, $9}'
}

# clean: 回收本工程自己的中间产物。这台机子磁盘不富余, 而且用户明确要求"不要乱拉屎",
# 所以把"哪些可以删、删了会失去什么"固定成一个命令, 而不是让人去猜。
#   bash build.sh clean        清测试草稿/日志/中间拷贝, 保留: 克隆的源码、rust 缓存、build/ 产物
#   bash build.sh clean all    再清 rust 缓存(915MB)与克隆源码与 build/, 下次构建要重新下源码
clean() {
    local mode="${1:-soft}"
    rm -f "$WORK"/*.log "$WORK"/blob.bin "$WORK"/sb*.json "$WORK"/thr*.sh "$WORK"/throttle_test.sh \
          "$WORK"/*.txt 2>/dev/null
    rm -rf "$WORK/macprobe" 2>/dev/null
    if [[ "$mode" == "all" ]]; then
        rm -rf "$WORK/rust-ios-target" "$WORK/src" "$OUT" 2>/dev/null
    fi
    echo "== after clean (\"$mode\"):"
    du -sh "$WORK" "$OUT" 2>/dev/null
    if [[ "$mode" != "all" ]]; then
        echo "  kept: work/src (cloned engines), work/rust-ios-target (~915M, saves ~4min/rebuild), build/"
        echo "  drop those too with: bash build.sh clean all"
    fi
}

case "${1:-all}" in
    app) build_app "${2:-}" ;;
    deb) build_deb ;;
    publish) publish "${2:-}" ;;
    readme) write_readme ;;
    clean) clean "${2:-}" ;;
    run) run_local ;;
    all) build_app && build_deb ;;
    *)   sed -n '2,7p' "$0"; exit 2 ;;
esac
