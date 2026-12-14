#include "NfcExtnsService.h"

#include <cstdint>
#include <mutex>

#include <log/log.h>

namespace oplus::nfc {
namespace {

using ::aidl::vendor::oplus::hardware::nfcExtns::PnscrResultParcel;

// Donor PnscrResultParcel::oplusPnscrStatus values, observed in
// NfcExtns::oplusEngineer* (success branch writes 0, failure branch 1).
constexpr int8_t kPnscrOk = 0;
constexpr int8_t kPnscrFailure = 1;

}  // namespace

ndk::ScopedAStatus NfcExtnsService::fail(const char* operation,
                                         PnscrResultParcel* out_result) {
  std::lock_guard<std::mutex> lock(mutex_);
  out_result->data.clear();
  out_result->oplusPnscrStatus = kPnscrFailure;
  ALOGE("%s: PNSCR engine unavailable (libpnscr2_aidl.so is not present on this target)",
        operation);
  return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus NfcExtnsService::oplusEngineerNxpPnscrCurrent(
    PnscrResultParcel* out_result) {
  return fail("oplusEngineerNxpPnscrCurrent", out_result);
}

ndk::ScopedAStatus NfcExtnsService::oplusEngineerNxpPnscrFreq(
    PnscrResultParcel* out_result) {
  return fail("oplusEngineerNxpPnscrFreq", out_result);
}

ndk::ScopedAStatus NfcExtnsService::oplusEngineer_NxpPnscrEse_3(
    PnscrResultParcel* out_result) {
  return fail("oplusEngineer_NxpPnscrEse_3", out_result);
}

ndk::ScopedAStatus NfcExtnsService::oplusEngineer_NxpPnscrSpc(
    PnscrResultParcel* out_result) {
  return fail("oplusEngineer_NxpPnscrSpc", out_result);
}

static_assert(kPnscrOk == 0, "donor success status is 0");
static_assert(kPnscrFailure == 1, "donor failure status is 1");

}  // namespace oplus::nfc
