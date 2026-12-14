// OPlus NFC controller identity, recovered from the shipped artifacts.
//
// Wire type is a single byte (Java `byte getChipVersion()`, donor NDK
// `BpOplusNfc::getChipVersion(OplusNfcChipVersion*)`).  Values come from the
// donor service's chipset-name table (`strings` of
// odm/bin/hw/vendor.oplus.hardware.nfc_aidl-service) and the ColorOS 17
// client's `NfcChipManager.chipVersionByteToName` packed switch:
//
//   0  nq330     1  nq310     2  sn100t    3  sn100f   4  sn100u
//   5  st21h     6  st54h     7  st54j     8  cdx2248  9  cdx2252
//   10 pn557    11  sn110t   12  pn560*   13  sn220t  14  thn31*
//   15 gsn11    16  fallback 18  sn220f   19  sn220p  20  sn220u  21 sn300s
//
// (* pn560dz and thn31dz share the value of pn560 / thn31.)  Value 16 is the
// donor's own "no recognised OPlus NFC driver" result; the client renders it
// as "unknown" and keeps core NFC on the platform stack.  17 is never produced
// and is not a member.  Value 21 is only produced by the /dev/nq-nci ioctl
// (0xd3); no chipset-name string maps to it.
package vendor.oplus.hardware.nfc;

@VintfStability
@Backing(type="byte")
enum OplusNfcChipVersion {
    NQ330 = 0,
    NQ310 = 1,
    SN100T = 2,
    SN100F = 3,
    SN100U = 4,
    ST21H = 5,
    ST54H = 6,
    ST54J = 7,
    CDX2248 = 8,
    CDX2252 = 9,
    PN557 = 10,
    SN110T = 11,
    PN560 = 12,
    SN220T = 13,
    THN31 = 14,
    GSN11 = 15,
    UNKNOWN = 16,
    SN220F = 18,
    SN220P = 19,
    SN220U = 20,
    SN300S = 21,
}
