// Fuzz the marketplace's plugin-archive admission: PJ::ArchiveExtractor::extract (libarchive ZIP streaming plus
// PlotJuggler's path/type/quota policy) followed by inspectContentManifest on what it wrote, the same sequence
// the artifact store runs on a downloaded extension. Input: the archive bytes.
// Quotas are the defaults scaled down (same policy, smaller caps) so one input cannot fill the disk.
#include <unistd.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>

#include "ArchiveExtractor.hpp"
#include "pj_marketplace/content_manifest.hpp"
#include "pj_marketplace/store_policy.hpp"

namespace fs = std::filesystem;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const char* tmp = std::getenv("TMPDIR");
  std::string base = std::string(tmp != nullptr && *tmp != '\0' ? tmp : "/tmp") + "/pj_archive_XXXXXX";
  if (mkdtemp(base.data()) == nullptr) {
    return 0;
  }
  const fs::path root(base);
  const fs::path archive = root / "plugin.zip";
  if (FILE* f = std::fopen(archive.c_str(), "wb")) {
    if (size > 0) {
      std::fwrite(data, 1, size, f);
    }
    std::fclose(f);

    PJ::StoreQuotas quotas;
    quotas.maximum_compressed_bytes = 1U << 20;
    quotas.maximum_entry_expanded_bytes = 4U << 20;
    quotas.maximum_total_expanded_bytes = 8U << 20;
    quotas.maximum_file_count = 256;

    PJ::ArchiveExtractor extractor;
    auto result = extractor.extract(archive, root / "out", quotas);
    if (result) {
      auto manifest = PJ::inspectContentManifest(root / "out");
      if (manifest) {
        (void)PJ::aggregateContentManifestDigest(*manifest);
      }
    }
  }
  std::error_code ec;
  fs::remove_all(root, ec);
  return 0;
}
