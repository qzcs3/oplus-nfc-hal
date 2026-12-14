// OPlus NFC HAL, donor version 3.
//
// Identity: descriptor `vendor.oplus.hardware.nfc.IOplusNfc`, version 3,
// hash `fa68fb84c45376427b58e6a6e8bfd98c5b6dee5a` (from the donor
// `odm/lib64/vendor.oplus.hardware.nfc_aidl-V3-ndk.so` and its VINTF
// manifest).  Version 3 is wire-identical to version 2: both client stubs
// send transaction 1 (getChipVersion) / 2 (initialize) with no arguments and
// read a byte / int32 reply.  The ColorOS 17 client was generated from an
// even older snapshot and only calls transaction 1.
//
// The V2->V3 bump renamed the plain byte/int results to the enums declared
// in this directory (the donor V3 library exports
// `BpOplusNfc::getChipVersion(OplusNfcChipVersion*)` and
// `BpOplusNfc::initialize(OplusNfcStatus*)`); the parcel payload is unchanged.
package vendor.oplus.hardware.nfc;

import vendor.oplus.hardware.nfc.OplusNfcChipVersion;
import vendor.oplus.hardware.nfc.OplusNfcStatus;

@VintfStability
interface IOplusNfc {
    /** Chip identity as detected from procfs/ODM/driver evidence. */
    OplusNfcChipVersion getChipVersion();

    /** Stage controller config references; the donor returns 0 unconditionally. */
    OplusNfcStatus initialize();
}
