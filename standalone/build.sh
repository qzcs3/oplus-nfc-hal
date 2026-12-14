#!/usr/bin/env bash
# Standalone build for the A52s NFC HALs (HAL-M13).
#
# Produces two arm64 vendor binaries:
#   vendor.oplus.hardware.nfc_aidl-service      IOplusNfc     V3 fa68fb84...
#   vendor.oplus.hardware.nfcExtns-service      INfcExtns     V1 7315cc2a...
# plus donor-exact init .rc files and VINTF manifest fragments.
#
# Toolchain: Android NDK 27 + SDK build-tools 34 aidl (the pair the ROM uses).
# Links only against LL-NDK libraries (libbinder_ndk.so from the vendor image,
# liblog/libdl/libc) with a static libc++.
#
# AIDL stability: both donor interface libraries are VINTF-stable; the AIDL
# generator is invoked with --structured --stability=vintf, the donor version
# number and the donor interface hash, so getInterfaceVersion()/Hash() return
# exactly what the donor libraries return. Type names inside the interfaces
# are recovered from the donor NDK exports (OplusNfcChipVersion /
# OplusNfcStatus / PnscrResultParcel) but never affect the wire.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/.." && pwd)"
ROM_TREE="$(cd "$ROOT/../../../target" && pwd)"
BUILD="$HERE/build"
DIST="$HERE/dist"
API=30
NFC_VERSION=3
NFC_HASH=fa68fb84c45376427b58e6a6e8bfd98c5b6dee5a
EXT_VERSION=1
EXT_HASH=7315cc2a1bd9a2d5ad60fc9763adc46e0734a15d

find_ndk() {
    local c
    for c in "${NDK:-}" "${ANDROID_NDK_ROOT:-}" "${ANDROID_NDK_HOME:-}" \
             /home/spize/dev/Android/Sdk/ndk/27.0.12077973 \
             /home/spize/dev/Android/Sdk/ndk/28.2.13676358 \
             /opt/android-sdk/ndk/27.3.13750724; do
        [ -n "$c" ] || continue
        if [ -x "$c/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android${API}-clang++" ]; then
            echo "$c/toolchains/llvm/prebuilt/linux-x86_64"; return 0
        fi
        if [ -x "$c/bin/aarch64-linux-android${API}-clang++" ]; then
            echo "$c"; return 0
        fi
    done
    return 1
}

find_aidl() {
    local c
    for c in "${AIDL:-}" \
             /home/spize/dev/Android/Sdk/build-tools/34.0.0/aidl \
             /home/spize/dev/Android/Sdk/build-tools/35.0.0/aidl \
             /opt/android-sdk/build-tools/34.0.0/aidl; do
        [ -n "$c" ] || continue
        [ -x "$c" ] && { echo "$c"; return 0; }
    done
    return 1
}

find_libbinder_ndk() {
    local c
    for c in "${LIBBINDER_NDK:-}" "${BINDER_LIB:-}" \
             "$ROM_TREE/system/system/lib64/libbinder_ndk.so" \
             "$ROM_TREE/vendor/lib64/libbinder_ndk.so"; do
        [ -n "$c" ] || continue
        [ -f "$c" ] || continue
        # grep -c (not -q): with pipefail, -q's early exit can SIGPIPE llvm-nm.
        if "$TOOLCHAIN/bin/llvm-nm" -D --defined-only "$c" 2>/dev/null \
                | grep -c AServiceManager_addService >/dev/null; then
            echo "$c"; return 0
        fi
    done
    return 1
}

TOOLCHAIN="$(find_ndk)" || { echo "ERROR: NDK 27 toolchain not found (set NDK=...)"; exit 1; }
AIDL_BIN="$(find_aidl)" || { echo "ERROR: SDK aidl 34 not found (set AIDL=...)"; exit 1; }
LIBBINDER_NDK_PATH="$(find_libbinder_ndk)" || { echo "ERROR: LL-NDK libbinder_ndk.so not found"; exit 1; }

CXX="$TOOLCHAIN/bin/aarch64-linux-android${API}-clang++"
LLVM_STRIP="$TOOLCHAIN/bin/llvm-strip"
SYSROOT="$TOOLCHAIN/sysroot"
GEN_NFC="$BUILD/aidl_gen_nfc"
GEN_EXT="$BUILD/aidl_gen_ext"
OBJ="$BUILD/obj"
BIN_NFC="vendor.oplus.hardware.nfc_aidl-service"
BIN_EXT="vendor.oplus.hardware.nfcExtns-service"
OUTDIR="$DIST/vendor/bin/hw"

echo "toolchain : $TOOLCHAIN"
echo "aidl      : $AIDL_BIN"
echo "binder lib: $LIBBINDER_NDK_PATH"
echo "api       : $API"
echo "nfc       : V$NFC_VERSION ($NFC_HASH)"
echo "nfcExtns  : V$EXT_VERSION ($EXT_HASH)"

rm -rf "$BUILD" "$DIST"
mkdir -p "$GEN_NFC" "$GEN_EXT" "$OBJ" "$OUTDIR" \
    "$DIST/vendor/etc/init" "$DIST/vendor/etc/vintf/manifest"

echo "== generating AIDL stubs =="
"$AIDL_BIN" --lang=ndk --structured --stability=vintf \
    --version="$NFC_VERSION" --hash="$NFC_HASH" \
    -I "$ROOT/aidl" --header_out="$GEN_NFC" -o "$GEN_NFC" \
    "$ROOT/aidl/vendor/oplus/hardware/nfc/IOplusNfc.aidl" \
    "$ROOT/aidl/vendor/oplus/hardware/nfc/OplusNfcChipVersion.aidl" \
    "$ROOT/aidl/vendor/oplus/hardware/nfc/OplusNfcStatus.aidl"

"$AIDL_BIN" --lang=ndk --structured --stability=vintf \
    --version="$EXT_VERSION" --hash="$EXT_HASH" \
    -I "$ROOT/aidl" --header_out="$GEN_EXT" -o "$GEN_EXT" \
    "$ROOT/aidl/vendor/oplus/hardware/nfcExtns/INfcExtns.aidl" \
    "$ROOT/aidl/vendor/oplus/hardware/nfcExtns/PnscrResultParcel.aidl"

COMMON_FLAGS=(
    --target=aarch64-linux-android${API}
    -std=c++20 -fno-exceptions -fno-rtti -fPIC -fvisibility=hidden
    -ffunction-sections -fdata-sections -DBINDER_STABILITY_SUPPORT -O2
    -I"$HERE/src" -I"$HERE/src/compat_include" -I"$HERE/include"
    -I"$GEN_NFC" -I"$GEN_EXT"
    --sysroot="$SYSROOT"
)
STRICT_FLAGS=(-Wall -Wextra -Werror -Wno-unused-parameter -Wno-deprecated-declarations)

echo "== compiling service sources =="
compile_own() { # compile_own <source> <object>
    "$CXX" "${COMMON_FLAGS[@]}" "${STRICT_FLAGS[@]}" -c "$1" -o "$2"
}
compile_own "$HERE/src/NfcChipDetector.cpp" "$OBJ/NfcChipDetector.o"
compile_own "$HERE/src/OplusNfcService.cpp" "$OBJ/OplusNfcService.o"
compile_own "$HERE/src/NfcExtnsService.cpp" "$OBJ/NfcExtnsService.o"
compile_own "$HERE/src/bin/nfc_service.cpp" "$OBJ/nfc_service.o"
compile_own "$HERE/src/bin/nfcextns_service.cpp" "$OBJ/nfcextns_service.o"

compile_gen() { # compile_gen <source> <object>
    "$CXX" "${COMMON_FLAGS[@]}" -Wno-deprecated-declarations -c "$1" -o "$2"
}
i=0
while IFS= read -r src; do
    compile_gen "$src" "$OBJ/nfc_gen_$i.o"; i=$((i+1))
done < <(find "$GEN_NFC" -name '*.cpp' | sort)
i=0
while IFS= read -r src; do
    compile_gen "$src" "$OBJ/ext_gen_$i.o"; i=$((i+1))
done < <(find "$GEN_EXT" -name '*.cpp' | sort)

link_binary() { # link_binary <output> <objects...>
    local output="$1"; shift
    local binder_dir
    binder_dir="$(dirname "$LIBBINDER_NDK_PATH")"
    "$CXX" "${COMMON_FLAGS[@]}" -fPIC -pie \
        -Wl,-z,relro,-z,now -Wl,--gc-sections -Wl,--as-needed -Wl,--no-undefined \
        "$@" \
        "$SYSROOT/usr/lib/aarch64-linux-android/libc++_static.a" \
        "$SYSROOT/usr/lib/aarch64-linux-android/libc++abi.a" \
        -L"$binder_dir" -Wl,--no-as-needed -lbinder_ndk -llog -Wl,--as-needed -ldl \
        -o "$output"
    "$LLVM_STRIP" --strip-unneeded "$output"
}

echo "== linking =="
NFC_OBJS=("$OBJ/NfcChipDetector.o" "$OBJ/OplusNfcService.o" "$OBJ/nfc_service.o")
EXT_OBJS=("$OBJ/NfcExtnsService.o" "$OBJ/nfcextns_service.o")
while IFS= read -r src; do :; done < /dev/null
NFC_OBJS+=($(find "$OBJ" -name 'nfc_gen_*.o' | sort))
EXT_OBJS+=($(find "$OBJ" -name 'ext_gen_*.o' | sort))
link_binary "$OUTDIR/$BIN_NFC" "${NFC_OBJS[@]}"
link_binary "$OUTDIR/$BIN_EXT" "${EXT_OBJS[@]}"

echo "== emitting init rc + vintf manifests (donor-exact) =="
cat > "$DIST/vendor/etc/init/vendor.oplus.hardware.nfc_aidl-service.rc" <<'EOF'
service oplusnfc_aidl_hal_service /vendor/bin/hw/vendor.oplus.hardware.nfc_aidl-service
    class hal
    user nfc
    group nfc
EOF

cat > "$DIST/vendor/etc/init/vendor.oplus.hardware.nfcExtns-service.rc" <<'EOF'
service nfcExtnsService /vendor/bin/hw/vendor.oplus.hardware.nfcExtns-service
    class hal
    user  system
    group nfc system
EOF

cat > "$DIST/vendor/etc/vintf/manifest/manifest_oplus_nfc_aidl.xml" <<'EOF'
<?xml version="1.0" encoding="utf-8"?>
<manifest version="1.0" type="device">
    <hal format="aidl">
        <name>vendor.oplus.hardware.nfc</name>
        <transport>hwbinder</transport>
        <version>3</version>
        <interface>
            <name>IOplusNfc</name>
            <instance>default</instance>
        </interface>
    </hal>
</manifest>
EOF

cat > "$DIST/vendor/etc/vintf/manifest/manifest_oplus_nfcExtns.xml" <<'EOF'
<?xml version="1.0" encoding="utf-8"?>
<manifest version="1.0" type="device">
    <hal format="aidl">
        <name>vendor.oplus.hardware.nfcExtns</name>
        <version>1</version>
        <interface>
            <name>INfcExtns</name>
            <instance>default</instance>
        </interface>
    </hal>
</manifest>
EOF

echo "== host unit tests (fake filesystem only) =="
HOST_CXX=""
for c in g++ clang++ "$TOOLCHAIN/bin/clang++"; do
    if [ -x "$c" ] || command -v "$c" >/dev/null 2>&1; then HOST_CXX="$c"; break; fi
done
if [ -n "$HOST_CXX" ]; then
    "$HOST_CXX" -std=c++20 -Wall -Wextra -Werror -O2 \
        -I"$HERE/tests/host_include" -I"$HERE/include" -I"$HERE/src" \
        "$HERE/src/NfcChipDetector.cpp" \
        "$HERE/tests/host_log.cpp" \
        "$HERE/tests/nfc_test.cpp" \
        -o "$BUILD/nfc_test_host"
    "$BUILD/nfc_test_host"
else
    echo "SKIP  no host compiler found"
fi

echo "== verifying artifacts =="
"$HERE/verify.sh"

echo "OK: $OUTDIR/$BIN_NFC"
echo "OK: $OUTDIR/$BIN_EXT"
