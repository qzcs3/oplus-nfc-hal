#include "OplusNfcService.h"

#include <cstdint>
#include <mutex>
#include <utility>

#include <log/log.h>

namespace oplus::nfc {
namespace {

using ::aidl::vendor::oplus::hardware::nfc::OplusNfcChipVersion;
using ::aidl::vendor::oplus::hardware::nfc::OplusNfcStatus;

constexpr const char* kConfRef = "/odm/etc/nfc/nfc_conf_ref";
constexpr const char* kFwRef = "/odm/etc/nfc/nfc_fw_ref";

}  // namespace

OplusNfcService::OplusNfcService(std::shared_ptr<const PlatformProbe> probe)
    : probe_(std::move(probe)), detector_(probe_) {}

ndk::ScopedAStatus OplusNfcService::getChipVersion(OplusNfcChipVersion* _aidl_return) {
  const int8_t value = detector_.Detect();
  ALOGI("getChipVersion: %d", value);
  *_aidl_return = static_cast<OplusNfcChipVersion>(value);
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus OplusNfcService::initialize(OplusNfcStatus* _aidl_return) {
  std::lock_guard<std::mutex> lock(mutex_);

  // The donor creates one ONfcConfigUtil per reference and lets
  // replaceConfigsIfNeeded() populate /data/vendor/nfc/* from it. Those
  // reference files belong to the OPlus NXP/TMS stacks; the A52s runs
  // Samsung's sec-nfc stack with its own configuration, so staging would
  // only corrupt it. The A52s image ships neither reference, making the
  // donor path a no-op here anyway.
  for (const char* ref : {kConfRef, kFwRef}) {
    if (probe_->Exists(ref)) {
      ALOGW("%s is present but OPlus config staging is disabled on this target", ref);
    } else {
      ALOGD("%s absent, nothing to stage", ref);
    }
  }

  // Donor returns 0 on every path (the vendor framework never inspects it).
  *_aidl_return = OplusNfcStatus::OK;
  return ndk::ScopedAStatus::ok();
}

}  // namespace oplus::nfc
