#include "NfcChipDetector.h"

#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>

#include <log/log.h>

namespace oplus::nfc {
namespace {

constexpr const char* kOplusChipsetNode = "/proc/oplus_nfc/chipset";
constexpr const char* kOppoChipsetNode = "/proc/oppo_nfc/chipset";
constexpr const char* kChipsetRef = "/odm/etc/nfc/nfc_chipset_ref";
constexpr const char* kPrjName = "/proc/oplusVersion/prjName";
constexpr const char* kPrjVersion = "/proc/oplusVersion/prjVersion";

constexpr const char* kNqNci = "/dev/nq-nci";
constexpr const char* kPn553 = "/dev/pn553";
constexpr const char* kSt54spi = "/dev/st54spi";
constexpr const char* kSt21nfc = "/dev/st21nfc";
constexpr const char* kTmsNfc = "/dev/tms_nfc";

// Donor table, quoted from the string table of the donor
// vendor.oplus.hardware.nfc_aidl-service binary.
constexpr std::pair<std::string_view, int8_t> kChipNames[] = {
    {"nq330", chip::kNq330},   {"nq310", chip::kNq310},   {"sn100t", chip::kSn100t},
    {"sn100f", chip::kSn100f}, {"sn100u", chip::kSn100u}, {"st21h", chip::kSt21h},
    {"st54h", chip::kSt54h},   {"st54j", chip::kSt54j},   {"cdx2248", chip::kCdx2248},
    {"cdx2252", chip::kCdx2252}, {"pn557", chip::kPn557}, {"sn110t", chip::kSn110t},
    {"pn560", chip::kPn560},   {"pn560dz", chip::kPn560}, {"sn220t", chip::kSn220t},
    {"thn31", chip::kThn31},   {"thn31dz", chip::kThn31}, {"gsn11", chip::kGsn11},
    {"sn220f", chip::kSn220f}, {"sn220p", chip::kSn220p}, {"sn220u", chip::kSn220u},
};

class PosixPlatformProbe final : public PlatformProbe {
 public:
  bool Exists(std::string_view path) const override {
    struct stat st {};
    return ::stat(std::string(path).c_str(), &st) == 0;
  }

  std::string ReadFirstLine(std::string_view path) const override {
    FILE* file = ::fopen(std::string(path).c_str(), "re");
    if (file == nullptr) {
      return {};
    }
    char buffer[512];
    std::string line;
    if (::fgets(buffer, sizeof(buffer), file) != nullptr) {
      line.assign(buffer);
      const auto newline = line.find('\n');
      if (newline != std::string::npos) {
        line.resize(newline);
      }
    }
    ::fclose(file);
    return line;
  }

  std::string ReadFile(std::string_view path) const override {
    FILE* file = ::fopen(std::string(path).c_str(), "re");
    if (file == nullptr) {
      return {};
    }
    std::string content;
    char buffer[4096];
    size_t count = 0;
    while (content.size() < (64 * 1024) &&
           (count = ::fread(buffer, 1, sizeof(buffer), file)) > 0) {
      content.append(buffer, count);
    }
    ::fclose(file);
    return content;
  }

  int ReadNqNciChipId() const override {
    const int fd = ::open(kNqNci, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
      ALOGE("NQ open error retcode = %d, errno = %d\n", fd, errno);
      return -1;
    }
    const int value = ::ioctl(fd, kNqNciIoctl, 0);
    if (value < 0) {
      ALOGE("Ioctl call fail with errno = %d\n", errno);
      ::close(fd);
      return -1;
    }
    ::close(fd);
    return value;
  }
};

std::string_view FirstToken(std::string_view value, char separator) {
  const auto position = value.find(separator);
  return position == std::string_view::npos ? value : value.substr(0, position);
}

}  // namespace

std::shared_ptr<const PlatformProbe> MakePosixPlatformProbe() {
  return std::make_shared<const PosixPlatformProbe>();
}

std::optional<int8_t> ChipFromName(std::string_view name) {
  if (name.empty()) {
    return std::nullopt;
  }
  for (const auto& [candidate, value] : kChipNames) {
    if (name == candidate) {
      return value;
    }
  }
  return std::nullopt;
}

ChipDetector::ChipDetector(std::shared_ptr<const PlatformProbe> probe)
    : probe_(std::move(probe)) {}

std::optional<int8_t> ChipDetector::FromChipsetNode(std::string_view path) const {
  if (!probe_->Exists(path)) {
    ALOGI("Onfc chipset node %s, don't exist, using next plan", std::string(path).c_str());
    return std::nullopt;
  }
  return ChipFromName(probe_->ReadFirstLine(path));
}

std::string ChipDetector::DeviceName() const {
  std::string name = probe_->ReadFirstLine(kPrjName);
  if (name.empty()) {
    name = probe_->ReadFirstLine(kPrjVersion);
  }
  return name;
}

// Donor format of /odm/etc/nfc/nfc_chipset_ref:
//   <device>:<chipset>      ('#' starts a comment; chipset ends at a space)
std::optional<int8_t> ChipDetector::FromRefFile() const {
  const std::string device = DeviceName();
  if (device.empty()) {
    ALOGI("Ref file is null, return");
    return std::nullopt;
  }
  const std::string content = probe_->ReadFile(kChipsetRef);
  if (content.empty()) {
    ALOGI("Ref file is null, return");
    return std::nullopt;
  }

  size_t position = 0;
  while (position < content.size()) {
    auto newline = content.find('\n', position);
    std::string line = content.substr(
        position, newline == std::string::npos ? std::string::npos : newline - position);
    position = newline == std::string::npos ? content.size() : newline + 1;

    const auto comment = line.find('#');
    if (comment != std::string::npos) {
      line.resize(comment);
    }
    const auto colon = line.find(':');
    if (colon == std::string::npos || line.substr(0, colon) != device) {
      continue;
    }
    const std::string_view value = FirstToken(std::string_view(line).substr(colon + 1), ' ');
    if (const auto chip = ChipFromName(value)) {
      ALOGI("getChipset without cdt, chipset = %s", std::string(value).c_str());
      return chip;
    }
  }
  return std::nullopt;
}

int8_t ChipDetector::FromDriverNodes() const {
  if (probe_->Exists(kNqNci)) {
    const int value = probe_->ReadNqNciChipId();
    if (value < 0) {
      return chip::kSn100t;
    }
    const int id = value & 0xff;
    ALOGI("/dev/nq-nci exist, chip type is 0x%02x", id);
    switch (id) {
      case 0xc1:
        return chip::kSn220t;
      case 0xca:
        return chip::kPn560;
      case 0xd3:
        return chip::kSn300s;
      default:
        ALOGI("/dev/nq-nci exist, chip type is SN100T");
        return chip::kSn100t;
    }
  }
  if (probe_->Exists(kPn553)) {
    ALOGI("/dev/pn553 exist, chip type is NQ330");
    return chip::kNq330;
  }
  if (probe_->Exists(kSt54spi)) {
    ALOGI("/dev/st54spi exist, chip type is ST54H");
    return chip::kSt54h;
  }
  if (probe_->Exists(kSt21nfc)) {
    ALOGI("/dev/st21nfc exist, chip type is ST21H");
    return chip::kSt21h;
  }
  if (probe_->Exists(kTmsNfc)) {
    ALOGI("/dev/tms_nfc exist, chip type is tms31f");
    return chip::kThn31;
  }
  ALOGE("No nfc driver found, device not support nfc!!!");
  return chip::kUnknown;
}

int8_t ChipDetector::Detect() const {
  if (const auto chip = FromChipsetNode(kOplusChipsetNode)) {
    return *chip;
  }
  if (const auto chip = FromChipsetNode(kOppoChipsetNode)) {
    return *chip;
  }
  ALOGI("Chipset node not found, using ref file");
  if (const auto chip = FromRefFile()) {
    return *chip;
  }
  ALOGI("Didn't find any chipset, return from driver");
  return FromDriverNodes();
}

}  // namespace oplus::nfc
