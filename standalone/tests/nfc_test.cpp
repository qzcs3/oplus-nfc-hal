// Host unit tests for the donor chipset-detection chain.
//
// The filesystem is fully faked, so these tests prove the *order and
// semantics* recovered from the donor service without needing any OPlus
// node, /proc file or NFC device.
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>

#include "NfcChipDetector.h"

namespace {

using oplus::nfc::ChipDetector;
using oplus::nfc::chip::kCdx2248;
using oplus::nfc::chip::kCdx2252;
using oplus::nfc::chip::kGsn11;
using oplus::nfc::chip::kNq310;
using oplus::nfc::chip::kNq330;
using oplus::nfc::chip::kPn557;
using oplus::nfc::chip::kPn560;
using oplus::nfc::chip::kSn100t;
using oplus::nfc::chip::kSn100u;
using oplus::nfc::chip::kSn110t;
using oplus::nfc::chip::kSn220f;
using oplus::nfc::chip::kSn220p;
using oplus::nfc::chip::kSn220t;
using oplus::nfc::chip::kSn220u;
using oplus::nfc::chip::kSn300s;
using oplus::nfc::chip::kSt21h;
using oplus::nfc::chip::kSt54h;
using oplus::nfc::chip::kSt54j;
using oplus::nfc::chip::kThn31;
using oplus::nfc::chip::kUnknown;

class FakeProbe final : public oplus::nfc::PlatformProbe {
 public:
  bool Exists(std::string_view path) const override {
    return files.count(std::string(path)) != 0;
  }

  std::string ReadFirstLine(std::string_view path) const override {
    const auto it = first_lines.find(std::string(path));
    return it == first_lines.end() ? "" : it->second;
  }

  std::string ReadFile(std::string_view path) const override {
    const auto it = contents.find(std::string(path));
    return it == contents.end() ? "" : it->second;
  }

  int ReadNqNciChipId() const override { return nq_chip_id; }

  std::set<std::string> files;
  std::map<std::string, std::string> first_lines;
  std::map<std::string, std::string> contents;
  int nq_chip_id = -1;
};

int failures = 0;

void expectChip(const char* test, int8_t actual, int8_t expected) {
  if (actual != expected) {
    std::fprintf(stderr, "FAIL %s: got %d, want %d\n", test, actual, expected);
    ++failures;
  } else {
    std::printf("PASS %s\n", test);
  }
}

int8_t detect(const FakeProbe& probe) {
  return ChipDetector(std::make_shared<FakeProbe>(probe)).Detect();
}

void testNothingFound() {
  FakeProbe probe;
  expectChip("a52s: no OPlus node -> 16", detect(probe), kUnknown);
}

void testChipsetNodes() {
  FakeProbe probe;
  probe.files.insert("/proc/oplus_nfc/chipset");
  probe.first_lines["/proc/oplus_nfc/chipset"] = "nq330";
  expectChip("chipset node nq330 -> 0", detect(probe), kNq330);

  probe.first_lines["/proc/oplus_nfc/chipset"] = "st54h";
  expectChip("chipset node st54h -> 6", detect(probe), kSt54h);

  // Unknown node content falls through to the next plan, it does not return
  // the sentinel.
  probe.first_lines["/proc/oplus_nfc/chipset"] = "bogus";
  probe.files.insert("/dev/pn553");
  expectChip("unknown node string falls through to driver", detect(probe), kNq330);

  // The legacy /proc/oppo_nfc node is only consulted when the oplus node is
  // absent.
  FakeProbe legacy;
  legacy.files.insert("/proc/oppo_nfc/chipset");
  legacy.first_lines["/proc/oppo_nfc/chipset"] = "sn100u";
  expectChip("legacy oppo node sn100u -> 4", detect(legacy), kSn100u);

  FakeProbe both;
  both.files.insert("/proc/oplus_nfc/chipset");
  both.files.insert("/proc/oppo_nfc/chipset");
  both.first_lines["/proc/oplus_nfc/chipset"] = "st21h";
  both.first_lines["/proc/oppo_nfc/chipset"] = "st54h";
  expectChip("oplus node wins over oppo node", detect(both), kSt21h);
}

void testRefFile() {
  FakeProbe probe;
  probe.first_lines["/proc/oplusVersion/prjName"] = "SM7325";
  probe.contents["/odm/etc/nfc/nfc_chipset_ref"] =
      "# device:chipset\nSM7325:sn220u\nOTHER:pn557\n";
  expectChip("ref file lookup by prjName -> 20", detect(probe), kSn220u);

  FakeProbe versionFallback;
  versionFallback.first_lines["/proc/oplusVersion/prjVersion"] = "19811";
  versionFallback.contents["/odm/etc/nfc/nfc_chipset_ref"] = "19811:sn220f";
  expectChip("ref file lookup by prjVersion -> 18", detect(versionFallback), kSn220f);

  FakeProbe wrongDevice;
  wrongDevice.first_lines["/proc/oplusVersion/prjName"] = "SM7325";
  wrongDevice.contents["/odm/etc/nfc/nfc_chipset_ref"] = "OTHER:pn557";
  wrongDevice.files.insert("/dev/st54spi");
  expectChip("ref file miss falls back to driver", detect(wrongDevice), kSt54h);

  FakeProbe noDeviceName;
  noDeviceName.contents["/odm/etc/nfc/nfc_chipset_ref"] = "SM7325:sn110t";
  noDeviceName.files.insert("/dev/st21nfc");
  expectChip("no device name skips ref file", detect(noDeviceName), kSt21h);

  FakeProbe commentOnly;
  commentOnly.first_lines["/proc/oplusVersion/prjName"] = "SM7325";
  commentOnly.contents["/odm/etc/nfc/nfc_chipset_ref"] = "SM7325:sn110t # comment\n";
  expectChip("ref value ends at space", detect(commentOnly), kSn110t);
}

void testDriverChain() {
  FakeProbe nq;
  nq.files.insert("/dev/nq-nci");
  nq.nq_chip_id = 0xd3;
  expectChip("/dev/nq-nci ioctl 0xd3 -> 21", detect(nq), kSn300s);

  nq.nq_chip_id = 0xc1;
  expectChip("/dev/nq-nci ioctl 0xc1 -> 13", detect(nq), kSn220t);

  nq.nq_chip_id = 0xca;
  expectChip("/dev/nq-nci ioctl 0xca -> 12", detect(nq), kPn560);

  nq.nq_chip_id = 0x42;
  expectChip("/dev/nq-nci ioctl other -> 2", detect(nq), kSn100t);

  nq.nq_chip_id = -1;
  expectChip("/dev/nq-nci ioctl failure -> 2", detect(nq), kSn100t);

  // Driver order: nq-nci, pn553, st54spi, st21nfc, tms_nfc.
  FakeProbe ordered;
  ordered.files.insert("/dev/nq-nci");
  ordered.files.insert("/dev/pn553");
  ordered.files.insert("/dev/st54spi");
  ordered.nq_chip_id = 0x42;
  expectChip("nq-nci wins over later nodes", detect(ordered), kSn100t);

  FakeProbe st54;
  st54.files.insert("/dev/st54spi");
  expectChip("/dev/st54spi -> 6", detect(st54), kSt54h);

  FakeProbe st21;
  st21.files.insert("/dev/st21nfc");
  expectChip("/dev/st21nfc -> 5", detect(st21), kSt21h);

  FakeProbe tms;
  tms.files.insert("/dev/tms_nfc");
  expectChip("/dev/tms_nfc -> 14", detect(tms), kThn31);
}

void testNameTable() {
  struct Case {
    const char* name;
    int8_t value;
  };
  const Case cases[] = {
      {"nq330", kNq330},   {"nq310", kNq310},   {"sn100t", kSn100t},
      {"sn100f", oplus::nfc::chip::kSn100f}, {"sn100u", kSn100u},
      {"st21h", kSt21h},   {"st54h", kSt54h},   {"st54j", kSt54j},
      {"cdx2248", kCdx2248}, {"cdx2252", kCdx2252}, {"pn557", kPn557},
      {"sn110t", kSn110t}, {"pn560", kPn560},  {"pn560dz", kPn560},
      {"sn220t", kSn220t}, {"thn31", kThn31},  {"thn31dz", kThn31},
      {"gsn11", kGsn11},   {"sn220f", kSn220f}, {"sn220p", kSn220p},
      {"sn220u", kSn220u},
  };
  for (const auto& item : cases) {
    const auto value = oplus::nfc::ChipFromName(item.name);
    if (!value.has_value() || *value != item.value) {
      std::fprintf(stderr, "FAIL name table %s: got %d, want %d\n", item.name,
                   value.has_value() ? *value : -1, item.value);
      ++failures;
    }
  }
  std::printf("PASS name table (21 donor names)\n");

  if (oplus::nfc::ChipFromName("SN100T").has_value() ||
      oplus::nfc::ChipFromName("").has_value() ||
      oplus::nfc::ChipFromName("sn300s").has_value()) {
    std::fprintf(stderr, "FAIL name table: unexpected match\n");
    ++failures;
  } else {
    std::printf("PASS name table rejects case/empty/unmapped\n");
  }
}

}  // namespace

int main() {
  testNothingFound();
  testChipsetNodes();
  testRefFile();
  testDriverChain();
  testNameTable();

  if (failures != 0) {
    std::fprintf(stderr, "%d test(s) failed\n", failures);
    return 1;
  }
  std::printf("all NFC detector tests passed\n");
  return 0;
}
