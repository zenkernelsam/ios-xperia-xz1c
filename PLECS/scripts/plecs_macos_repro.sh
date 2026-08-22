#!/bin/bash
# ============================================================================
# PLECS macOS arm64 — Crack Reproduction Script
# ============================================================================
# Target:  PLECS Standalone 4.9.10 / 5.0.6 macOS Apple Silicon (arm64)
# Method:  2-patch FlexNet checkout bypass + demo-mode kill timer disable
# Verified: 2026-08-12, 5-minute stability test passed (both versions)
#
# Usage:
#   chmod +x plecs_macos_repro.sh
#   ./plecs_macos_repro.sh [path_to_PLECS.app]
#
# Auto-detects version (4.9.x or 5.0.x) and selects correct patch offsets.
# If no path given, defaults to /Applications/PLECS 4.9.app
# Backs up original binary to PLECS.orig before patching
# ============================================================================

set -e

# --- Configuration ---
DEFAULT_APP="/Applications/PLECS 4.9.app"
APP="${1:-$DEFAULT_APP}"
BIN="$APP/Contents/MacOS/PLECS"

# --- Version detection ---
detect_version() {
    local version
    version=$(defaults read "$APP/Contents/Info.plist" CFBundleVersion 2>/dev/null || echo "0")
    if echo "$version" | grep -q "^5\."; then
        echo "5.0"
    elif echo "$version" | grep -q "^4\.9"; then
        echo "4.9"
    else
        # Fallback: check FlexNet banner
        if strings "$BIN" 2>/dev/null | grep -q "build 283040"; then
            echo "unknown_flexnet"
        else
            echo "unknown"
        fi
    fi
}

VERSION=$(detect_version)

# --- Patch definitions per version ---
case "$VERSION" in
    4.9)
        PATCH1_OFFSET=$((0x1033C38))
        PATCH2_OFFSET=$((0xB8288))
        PATCH1_ORIG="ff c3 01 d1 fd 7b 06 a9"
        PATCH2_ORIG="88 e9 07 95"
        ;;
    5.0)
        PATCH1_OFFSET=$((0x18D1898))
        PATCH2_OFFSET=$((0xE583C))
        PATCH1_ORIG="ff c3 01 d1 fd 7b 06 a9"
        PATCH2_ORIG="21 40 1a 95"
        ;;
    *)
        echo "⚠️  Could not detect PLECS version (got: $VERSION)"
        echo "    Falling back to 4.9.x offsets."
        echo "    If targeting 5.0.x, edit PATCH1_OFFSET and PATCH2_OFFSET manually."
        PATCH1_OFFSET=$((0x1033C38))
        PATCH2_OFFSET=$((0xB8288))
        PATCH1_ORIG="ff c3 01 d1 fd 7b 06 a9"
        PATCH2_ORIG="88 e9 07 95"
        ;;
esac

PATCH1_PATCH="00 00 80 52 c0 03 5f d6"   # MOV W0, #0; RET
PATCH2_PATCH="1f 20 03 d5"                # NOP

# --- Helper functions ---
hex_to_bytes() {
    echo "$1" | tr -d ' ' | sed 's/../\\x&/g'
}

verify_bytes() {
    local offset=$1 expected=$2 label=$3
    local actual
    actual=$(xxd -s $offset -l $((${#expected}/3)) -p "$BIN" | tr -d '\n')
    local expected_clean
    expected_clean=$(echo "$expected" | tr -d ' \n')
    if [ "$actual" = "$expected_clean" ]; then
        echo "  ✅ $label: bytes match"
        return 0
    else
        echo "  ❌ $label: MISMATCH"
        echo "     Expected: $expected_clean"
        echo "     Actual:   $actual"
        return 1
    fi
}

patch_bytes() {
    local offset=$1 hex=$2
    printf "$(hex_to_bytes "$hex")" | dd of="$BIN" bs=1 seek=$offset conv=notrunc 2>/dev/null
}

# --- Pre-flight checks ---
echo "╔══════════════════════════════════════════════════════════╗"
echo "║  PLECS macOS arm64 — Crack Reproduction Script           ║"
echo "║  Version: $VERSION                                            ║"
echo "╚══════════════════════════════════════════════════════════╝"
echo ""

if [ ! -f "$BIN" ]; then
    echo "❌ Binary not found: $BIN"
    echo "   Usage: $0 [path_to_PLECS.app]"
    exit 1
fi

ARCH=$(file "$BIN" | grep -o "arm64\|x86_64")
echo "Target: $APP"
echo "Binary: $BIN ($(ls -lh "$BIN" | awk '{print $5}'), $ARCH)"
echo ""

# --- Step 1: Backup ---
echo "[1/6] Backing up original binary..."
if [ -f "${BIN}.orig" ]; then
    echo "  ⚠️  Backup already exists, skipping (PLECS.orig present)"
else
    cp "$BIN" "${BIN}.orig"
    echo "  ✅ Saved: ${BIN}.orig"
fi
echo ""

# --- Step 2: Fix permissions ---
echo "[2/6] Fixing permissions..."
chmod -R u+w "$APP" 2>/dev/null || sudo chmod -R u+w "$APP"
echo "  ✅ Done"
echo ""

# --- Step 3: Verify original bytes ---
echo "[3/6] Verifying original bytes..."
verify_bytes $PATCH1_OFFSET "$PATCH1_ORIG" "Patch1 pre-check (checkout entry)"
verify_bytes $PATCH2_OFFSET "$PATCH2_ORIG" "Patch2 pre-check (kill timer)"
echo ""

# --- Step 4: Apply patches ---
echo "[4/6] Applying patches..."

echo "  Patch 1: Checkout bypass (sub_101033C38 → MOV W0,#0; RET)"
echo "    Effect: FlexNet checkout always returns 0 (success)"
echo "           Bypasses SIGN=, HOSTID, version, date, platform checks"
patch_bytes $PATCH1_OFFSET "$PATCH1_PATCH"
verify_bytes $PATCH1_OFFSET "$PATCH1_PATCH" "Patch1 result"
echo ""

echo "  Patch 2: Demo kill timer (QTimer::start → NOP)"
echo "    Effect: Disables 57-second demo-mode auto-quit timer"
echo "           Without this, PLECS exits after ~60s even with checkout bypassed"
patch_bytes $PATCH2_OFFSET "$PATCH2_PATCH"
verify_bytes $PATCH2_OFFSET "$PATCH2_PATCH" "Patch2 result"
echo ""

# --- Step 5: Re-sign ---
echo "[5/6] Re-signing (ad-hoc)..."
codesign --force --deep -s - "$APP" 2>&1 | head -1
xattr -cr "$APP" 2>/dev/null
echo "  ✅ Signature: $(codesign -dv "$APP" 2>&1 | grep 'Signature=' | head -1)"
echo ""

# --- Step 6: Deploy license ---
LICENSE_DIR="$HOME/Library/Application Support/Plexim/PLECS/licenses"
LICENSE_FILE="$LICENSE_DIR/license.lic"

echo "[6/6] License file..."
if [ -f "$LICENSE_FILE" ]; then
    echo "  ✅ License already present: $LICENSE_FILE"
else
    mkdir -p "$LICENSE_DIR"
    cat > "$LICENSE_FILE" << 'LICEOF'
SERVER this_host ANY
VENDOR plexim
FEATURE plecssolve  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsedit   plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsserver plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecscoder  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecspil    plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
LICEOF
    echo "  ✅ License deployed: $LICENSE_FILE"
fi
echo ""

# --- Summary ---
echo "╔══════════════════════════════════════════════════════════╗"
echo "║  ✅ ALL PATCHES APPLIED SUCCESSFULLY                     ║"
echo "╠══════════════════════════════════════════════════════════╣"
echo "║                                                          ║"
echo "║  Detected version: $VERSION                                    ║"
echo "║  Patch 1: checkout bypass (MOV W0,#0; RET)              ║"
echo "║  Patch 2: kill timer NOP                                ║"
echo "║                                                          ║"
echo "║  Patches are PERMANENT (survive reboot).                 ║"
echo "║  To restore: cp PLECS.orig PLECS && codesign -s - app    ║"
echo "║                                                          ║"
echo "╚══════════════════════════════════════════════════════════╝"
echo ""
echo "Launch:  open \"$APP\""
echo ""

# ============================================================================
# WARNING: PACKAGING HYGIENE
# ============================================================================
# If you plan to repackage this .app into a DMG for distribution (e.g. to
# share with colleagues or submit to the vendor), you MUST remove analysis
# artifacts first. During this assessment, the following files were found
# accidentally embedded inside the .app bundle:
#
#   IDA database:  PLECS.id0 (628MB), PLECS.id1 (340MB), PLECS.id2,
#                  PLECS.nam, PLECS.til
#   Runtime logs:  flex795.log (FlexNet diagnostic output)
#   License bak:   license.bak (contains your SIGN=0 license)
#
# These files leak your analysis work AND bloat the package by ~1GB.
# Always run the cleanup below before packaging:
#
#   APP="path/to/PLECS X.X.app"
#   rm -f "$APP/Contents/MacOS/"*.id0 "$APP/Contents/MacOS/"*.id1 \
#         "$APP/Contents/MacOS/"*.id2 "$APP/Contents/MacOS/"*.nam \
#         "$APP/Contents/MacOS/"*.til
#   rm -f "$APP/Contents/flex"*.log "$APP/Contents/license.bak"
#   find "$APP" -name ".DS_Store" -delete
#   strings "$APP/Contents/MacOS/PLECS" | grep "$USER"  # verify no username leak
#
# Then re-sign: codesign --force --deep -s - "$APP"
# ============================================================================
