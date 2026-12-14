// OPlus NFC extensions HAL, donor version 1.
//
// Identity: descriptor `vendor.oplus.hardware.nfcExtns.INfcExtns`, version 1,
// hash `7315cc2a1bd9a2d5ad60fc9763adc46e0734a15d` (donor
// `odm/lib64/vendor.oplus.hardware.nfcExtns-V1-ndk.so`).
//
// Transaction order is declaration order (1..4), matching the donor
// `BpNfcExtns` exports and the ColorOS client stub.  All four methods return
// void; failure is reported inside PnscrResultParcel (empty data + status 1),
// never as an AIDL exception.
//
// The donor links `libpnscr2_aidl.so` for the NXP PNSCR engine.  That library
// is absent from the A52s target, so the A52s implementation answers all four
// calls with the donor's own failure parcel.
package vendor.oplus.hardware.nfcExtns;

import vendor.oplus.hardware.nfcExtns.PnscrResultParcel;

@VintfStability
interface INfcExtns {
    void oplusEngineerNxpPnscrCurrent(out PnscrResultParcel result);
    void oplusEngineerNxpPnscrFreq(out PnscrResultParcel result);
    void oplusEngineer_NxpPnscrEse_3(out PnscrResultParcel result);
    void oplusEngineer_NxpPnscrSpc(out PnscrResultParcel result);
}
