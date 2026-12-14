#!/usr/bin/env bash
# Offline verification of the built NFC HAL binaries and their packaging.
#
# Checks: ELF/PIE, strict LL-NDK dependencies, donor interface
# descriptor/hash/version strings, the recovered node/driver strings, donor
# failure semantics, absence of libpnscr2_aidl, donor-exact rc and manifest
# shapes, and the generated AIDL constants.
set -uo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_NFC="${1:-$HERE/dist/vendor/bin/hw/vendor.oplus.hardware.nfc_aidl-service}"
BIN_EXT="${2:-$HERE/dist/vendor/bin/hw/vendor.oplus.hardware.nfcExtns-service}"
MAN_NFC="$HERE/dist/vendor/etc/vintf/manifest/manifest_oplus_nfc_aidl.xml"
MAN_EXT="$HERE/dist/vendor/etc/vintf/manifest/manifest_oplus_nfcExtns.xml"
RC_NFC="$HERE/dist/vendor/etc/init/vendor.oplus.hardware.nfc_aidl-service.rc"
RC_EXT="$HERE/dist/vendor/etc/init/vendor.oplus.hardware.nfcExtns-service.rc"
NFC_GEN_H="$HERE/build/aidl_gen_nfc/aidl/vendor/oplus/hardware/nfc/IOplusNfc.h"
EXT_GEN_H="$HERE/build/aidl_gen_ext/aidl/vendor/oplus/hardware/nfcExtns/INfcExtns.h"

fail=0
check() { # check <description> <command...>
    local desc="$1"; shift
    if "$@" >/dev/null 2>&1; then echo "PASS  $desc"; else echo "FAIL  $desc"; fail=1; fi
}
has_string() { # has_string <file> <needle>
    # grep -F (not -q): with pipefail, -q's early exit can SIGPIPE strings.
    strings -a "$1" | grep -F -- "$2" >/dev/null
}

READELF="$(command -v llvm-readelf || command -v readelf || true)"

echo "== artifacts =="
ls -l "$BIN_NFC" "$BIN_EXT"
file "$BIN_NFC" "$BIN_EXT"
check "nfc binary is AArch64 PIE" bash -c "file '$BIN_NFC' | grep -q 'ELF 64-bit LSB pie executable, ARM aarch64'"
check "extns binary is AArch64 PIE" bash -c "file '$BIN_EXT' | grep -q 'ELF 64-bit LSB pie executable, ARM aarch64'"
check "nfc uses Android linker64" bash -c "file '$BIN_NFC' | grep -q '/system/bin/linker64'"
check "extns uses Android linker64" bash -c "file '$BIN_EXT' | grep -q '/system/bin/linker64'"

echo "== dynamic dependencies (strict LL-NDK) =="
ALLOWED=" libc.so libdl.so libm.so liblog.so libbinder_ndk.so "
for bin in "$BIN_NFC" "$BIN_EXT"; do
    NEEDED=""
    if [ -n "$READELF" ]; then
        NEEDED="$("$READELF" -d "$bin" 2>/dev/null | awk '/NEEDED/ {gsub(/[\[\]]/,"",$NF); print $NF}')"
    fi
    echo "$(basename "$bin"): $NEEDED"
    for lib in $NEEDED; do
        case "$ALLOWED" in
            *" $lib "*) check "$(basename "$bin"): $lib is LL-NDK / bionic core" true ;;
            *) check "$(basename "$bin"): $lib is LL-NDK / bionic core" false ;;
        esac
    done
done
check "extns does not link libpnscr2_aidl" bash -c "! ('$READELF' -d '$BIN_EXT' 2>/dev/null | grep -q libpnscr2)"
check "nfc does not link libc++.so (static libc++)" bash -c "! ('$READELF' -d '$BIN_NFC' 2>/dev/null | grep -q 'libc++')"

echo "== donor identity strings =="
for needle in \
    "vendor.oplus.hardware.nfc.IOplusNfc" \
    "fa68fb84c45376427b58e6a6e8bfd98c5b6dee5a" \
    "/proc/oplus_nfc/chipset" \
    "/proc/oppo_nfc/chipset" \
    "/odm/etc/nfc/nfc_chipset_ref" \
    "/dev/nq-nci" \
    "/dev/pn553" \
    "/dev/st54spi" \
    "/dev/st21nfc" \
    "/dev/tms_nfc" \
    "No nfc driver found, device not support nfc!!!"; do
    check "nfc binary carries: $needle" has_string "$BIN_NFC" "$needle"
done

for needle in \
    "vendor.oplus.hardware.nfcExtns.INfcExtns" \
    "7315cc2a1bd9a2d5ad60fc9763adc46e0734a15d" \
    "PNSCR engine unavailable"; do
    check "extns binary carries: $needle" has_string "$BIN_EXT" "$needle"
done

echo "== recovered chip table (spot checks) =="
for name in nq330 nq310 sn100t sn100f sn100u st21h st54h st54j cdx2248 cdx2252 \
            pn557 sn110t pn560 pn560dz sn220t thn31 thn31dz gsn11 sn220f sn220p sn220u; do
    check "nfc binary carries chip name: $name" has_string "$BIN_NFC" "$name"
done
check "nfc binary does not fabricate an sn300s name mapping" bash -c "! (strings -a '$BIN_NFC' | grep -qx sn300s)"

echo "== generated AIDL constants =="
check "generated IOplusNfc declares version 3" grep -q 'version = 3' "$NFC_GEN_H"
check "generated IOplusNfc declares donor hash" grep -q 'fa68fb84c45376427b58e6a6e8bfd98c5b6dee5a' "$NFC_GEN_H"
check "generated INfcExtns declares version 1" grep -q 'version = 1' "$EXT_GEN_H"

echo "== donor-exact rc =="
check "nfc rc service name" grep -q '^service oplusnfc_aidl_hal_service ' "$RC_NFC"
check "nfc rc runs as nfc:nfc" bash -c "grep -q '^    user nfc$' '$RC_NFC' && grep -q '^    group nfc$' '$RC_NFC'"
check "extns rc service name" grep -q '^service nfcExtnsService ' "$RC_EXT"
check "extns rc runs as system:nfc,system" bash -c "grep -q '^    user  system$' '$RC_EXT' && grep -q '^    group nfc system$' '$RC_EXT'"
check "nfc rc points at /vendor/bin/hw" grep -q '^service oplusnfc_aidl_hal_service /vendor/bin/hw/' "$RC_NFC"
check "extns rc points at /vendor/bin/hw" grep -q '^service nfcExtnsService /vendor/bin/hw/' "$RC_EXT"

echo "== donor-exact VINTF manifests =="
check "nfc manifest name" grep -q '<name>vendor.oplus.hardware.nfc</name>' "$MAN_NFC"
check "nfc manifest version 3" grep -q '<version>3</version>' "$MAN_NFC"
check "nfc manifest transport hwbinder" grep -q '<transport>hwbinder</transport>' "$MAN_NFC"
check "nfc manifest interface IOplusNfc/default" bash -c "grep -q '<name>IOplusNfc</name>' '$MAN_NFC' && grep -q '<instance>default</instance>' '$MAN_NFC'"
check "extns manifest name" grep -q '<name>vendor.oplus.hardware.nfcExtns</name>' "$MAN_EXT"
check "extns manifest version 1" grep -q '<version>1</version>' "$MAN_EXT"
check "extns manifest interface INfcExtns/default" bash -c "grep -q '<name>INfcExtns</name>' '$MAN_EXT' && grep -q '<instance>default</instance>' '$MAN_EXT'"

if [ "$fail" -ne 0 ]; then
    echo "VERIFY FAILED"
    exit 1
fi
echo "VERIFY OK"
