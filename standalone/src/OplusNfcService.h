#pragma once

#include <aidl/vendor/oplus/hardware/nfc/BnOplusNfc.h>

#include <memory>
#include <mutex>

#include "NfcChipDetector.h"

namespace oplus::nfc {

// vendor.oplus.hardware.nfc.IOplusNfc/default
//
// Donor behaviour (see patches/Decompilation/oplus-nfc/oplus-nfc_V1):
//   - getChipVersion(): procfs node -> legacy oppo node -> ODM ref file ->
//     driver-node chain; 16 when no OPlus NFC driver exists.
//   - initialize(): stage /odm/etc/nfc/nfc_conf_ref and nfc_fw_ref through
//     ONfcConfigUtil::replaceConfigsIfNeeded, then return 0 unconditionally.
class OplusNfcService final
    : public aidl::vendor::oplus::hardware::nfc::BnOplusNfc {
 public:
  explicit OplusNfcService(std::shared_ptr<const PlatformProbe> probe);

  ndk::ScopedAStatus getChipVersion(
      aidl::vendor::oplus::hardware::nfc::OplusNfcChipVersion* _aidl_return) override;
  ndk::ScopedAStatus initialize(
      aidl::vendor::oplus::hardware::nfc::OplusNfcStatus* _aidl_return) override;

 private:
  std::shared_ptr<const PlatformProbe> probe_;
  ChipDetector detector_;
  std::mutex mutex_;
};

}  // namespace oplus::nfc
