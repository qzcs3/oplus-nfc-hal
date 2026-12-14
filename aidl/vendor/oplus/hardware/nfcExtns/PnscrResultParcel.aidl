// PNSCR engineer query result, donor version 1.
//
// Structured parcelable wire layout, proven from
// `PnscrResultParcel::writeToParcel` / `BpNfcExtns::*` in
// `vendor.oplus.hardware.nfcExtns-V1-ndk.so` and from the donor's own
// in-process filling code:
//
//   int32   data length
//   uint8[] data
//   uint8   oplusPnscrStatus
//
// Success: `data` holds the last two bytes of the PNSCR reply, status 0.
// Failure: `data` is empty, status 1.
package vendor.oplus.hardware.nfcExtns;

@VintfStability
parcelable PnscrResultParcel {
    byte[] data;
    byte oplusPnscrStatus;
}
