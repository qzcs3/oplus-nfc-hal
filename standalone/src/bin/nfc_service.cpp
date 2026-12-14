// vendor.oplus.hardware.nfc.IOplusNfc/default service entry point.
//
// Donor main(): setThreadPoolMaxThreadCount(0), register the instance,
// join the thread pool. The donor also set vendor.nfc_se.config_ready after
// the pool returned; that property has no reader on the target and setting
// it would only add an unlabelled-property AVC, so it is deliberately not
// reproduced (documented in RE_SUMMARY.md).
#define LOG_TAG "vendor.oplus.hardware.nfc_aidl-V1-service"

#include <aidl/vendor/oplus/hardware/nfc/IOplusNfc.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <log/log.h>

#include <memory>
#include <string>

#include "NfcChipDetector.h"
#include "OplusNfcService.h"

int main() {
  ABinderProcess_setThreadPoolMaxThreadCount(0);

  std::shared_ptr<oplus::nfc::OplusNfcService> service =
      ::ndk::SharedRefBase::make<oplus::nfc::OplusNfcService>(
          oplus::nfc::MakePosixPlatformProbe());

  const std::string instance =
      std::string(::aidl::vendor::oplus::hardware::nfc::IOplusNfc::descriptor) + "/default";
  const binder_status_t status =
      AServiceManager_addService(service->asBinder().get(), instance.c_str());
  if (status != STATUS_OK) {
    ALOGE("Error while registering oplusnfc vendor service: %d", status);
    return 1;
  }

  ALOGI("registered %s", instance.c_str());
  ABinderProcess_joinThreadPool();
  return 0;
}
