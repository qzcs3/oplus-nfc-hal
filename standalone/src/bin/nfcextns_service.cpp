// vendor.oplus.hardware.nfcExtns.INfcExtns/default service entry point.
//
// Donor main() set the thread pool maximum to 1; the extns engine is
// single-threaded in the donor and the A52s implementation keeps the same
// shape (a mutex serialises the four engineer queries).
#define LOG_TAG "NfcExtns_HAL"

#include <aidl/vendor/oplus/hardware/nfcExtns/INfcExtns.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <log/log.h>

#include <memory>
#include <string>

#include "NfcExtnsService.h"

int main() {
  ABinderProcess_setThreadPoolMaxThreadCount(1);

  std::shared_ptr<oplus::nfc::NfcExtnsService> service =
      ::ndk::SharedRefBase::make<oplus::nfc::NfcExtnsService>();

  const std::string instance =
      std::string(::aidl::vendor::oplus::hardware::nfcExtns::INfcExtns::descriptor) + "/default";
  const binder_status_t status =
      AServiceManager_addService(service->asBinder().get(), instance.c_str());
  if (status != STATUS_OK) {
    ALOGE("failed to register %s (binder status %d)", instance.c_str(), status);
    return 1;
  }

  ALOGI("registered %s", instance.c_str());
  ABinderProcess_joinThreadPool();
  return 0;
}
