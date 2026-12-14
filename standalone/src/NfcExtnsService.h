#pragma once

#include <aidl/vendor/oplus/hardware/nfcExtns/BnNfcExtns.h>
#include <aidl/vendor/oplus/hardware/nfcExtns/PnscrResultParcel.h>

#include <mutex>

namespace oplus::nfc {

// vendor.oplus.hardware.nfcExtns.INfcExtns/default
//
// The donor links libpnscr2_aidl.so for the four engineer queries and fills
// PnscrResultParcel with the last two reply bytes (status 0) or with an
// empty payload (status 1) when the engine fails. That library does not
// exist on the A52s target (and the A52s NFC controller is Samsung S3NRN4V,
// not NXP PN5xx/PN557), so every operation answers with the donor's own
// failure parcel: empty data, status 1. This is a normal AIDL success; the
// failure is carried inside the parcelable, exactly as in the donor.
class NfcExtnsService final
    : public aidl::vendor::oplus::hardware::nfcExtns::BnNfcExtns {
 public:
  ndk::ScopedAStatus oplusEngineerNxpPnscrCurrent(
      aidl::vendor::oplus::hardware::nfcExtns::PnscrResultParcel* out_result) override;
  ndk::ScopedAStatus oplusEngineerNxpPnscrFreq(
      aidl::vendor::oplus::hardware::nfcExtns::PnscrResultParcel* out_result) override;
  ndk::ScopedAStatus oplusEngineer_NxpPnscrEse_3(
      aidl::vendor::oplus::hardware::nfcExtns::PnscrResultParcel* out_result) override;
  ndk::ScopedAStatus oplusEngineer_NxpPnscrSpc(
      aidl::vendor::oplus::hardware::nfcExtns::PnscrResultParcel* out_result) override;

 private:
  ndk::ScopedAStatus fail(const char* operation,
                          aidl::vendor::oplus::hardware::nfcExtns::PnscrResultParcel* out_result);

  std::mutex mutex_;
};

}  // namespace oplus::nfc
