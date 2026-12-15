// Fuzz pj_datastore's marker-topic metadata parser: the JSON a plugin or a recorded file attaches to an
// object topic. Input: the metadata JSON. Parses it with markerTopicInfo / isDerivedOfKind and, on success,
// round-trips it through markerTopicMetadataJson; the re-serialized form must parse back to the same info.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>

#include "pj_datastore/marker_topic_metadata.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  std::string_view json(reinterpret_cast<const char*>(data), size);
  (void)PJ::isDerivedOfKind(json, PJ::kDerivedMarkers);
  // A legacy "__markers__/<key>" topic gets its metadata stamped; the result must then read as a marker topic.
  PJ::ObjectTopicDescriptor legacy{.dataset_id = 1, .topic_name = "__markers__/fuzz", .metadata_json = std::string(json)};
  PJ::stampLegacyMarkerMetadata(legacy);
  (void)PJ::markerTopicInfo(legacy.metadata_json);
  auto info = PJ::markerTopicInfo(json);
  if (!info) {
    return 0;
  }
  auto again = PJ::markerTopicInfo(PJ::markerTopicMetadataJson(*info));
  if (!again || !(*again == *info)) {
    abort();  // the serializer's output must parse back to the same marker topic info
  }
  return 0;
}
