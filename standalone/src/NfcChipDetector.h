#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace oplus::nfc {

// Donor byte values, mirrored by
// aidl/vendor/oplus/hardware/nfc/OplusNfcChipVersion.aidl.
namespace chip {
constexpr int8_t kNq330 = 0;
constexpr int8_t kNq310 = 1;
constexpr int8_t kSn100t = 2;
constexpr int8_t kSn100f = 3;
constexpr int8_t kSn100u = 4;
constexpr int8_t kSt21h = 5;
constexpr int8_t kSt54h = 6;
constexpr int8_t kSt54j = 7;
constexpr int8_t kCdx2248 = 8;
constexpr int8_t kCdx2252 = 9;
constexpr int8_t kPn557 = 10;
constexpr int8_t kSn110t = 11;
constexpr int8_t kPn560 = 12;
constexpr int8_t kSn220t = 13;
constexpr int8_t kThn31 = 14;
constexpr int8_t kGsn11 = 15;
constexpr int8_t kUnknown = 16;
constexpr int8_t kSn220f = 18;
constexpr int8_t kSn220p = 19;
constexpr int8_t kSn220u = 20;
constexpr int8_t kSn300s = 21;
}  // namespace chip

// ioctl request used by the donor on /dev/nq-nci (getChipsetVersionInternal).
constexpr unsigned long kNqNciIoctl = 0x4004e909UL;

// Every filesystem access of the detector goes through this seam so the
// detection order is unit-testable on the host without /proc or /dev.
class PlatformProbe {
 public:
  virtual ~PlatformProbe() = default;

  virtual bool Exists(std::string_view path) const = 0;

  // First line of a text file (the trailing '\n' is stripped), or "" when
  // the file cannot be opened.
  virtual std::string ReadFirstLine(std::string_view path) const = 0;

  // Whole file, or "" when it cannot be opened.
  virtual std::string ReadFile(std::string_view path) const = 0;

  // Value returned by ioctl(kNqNciIoctl) on /dev/nq-nci, or -1 when the
  // open/ioctl fails. Only called after Exists("/dev/nq-nci") is true.
  virtual int ReadNqNciChipId() const = 0;
};

std::shared_ptr<const PlatformProbe> MakePosixPlatformProbe();

// Donor chipset-name table (strings of the donor nfc_aidl service). Values
// 17 and 21 are not produced by any name; 21 only comes from the ioctl.
std::optional<int8_t> ChipFromName(std::string_view name);

// Port of the donor getChipsetVersionInternal() chain:
//   1. /proc/oplus_nfc/chipset
//   2. /proc/oppo_nfc/chipset
//   3. /odm/etc/nfc/nfc_chipset_ref, looked up by /proc/oplusVersion device
//   4. driver nodes: /dev/nq-nci (ioctl), /dev/pn553, /dev/st54spi,
//      /dev/st21nfc, /dev/tms_nfc
//   5. 16 (donor "no recognised OPlus NFC driver" sentinel)
class ChipDetector {
 public:
  explicit ChipDetector(std::shared_ptr<const PlatformProbe> probe);

  int8_t Detect() const;

 private:
  std::optional<int8_t> FromChipsetNode(std::string_view path) const;
  std::optional<int8_t> FromRefFile() const;
  std::string DeviceName() const;
  int8_t FromDriverNodes() const;

  std::shared_ptr<const PlatformProbe> probe_;
};

}  // namespace oplus::nfc
