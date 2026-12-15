// Fuzz PlotJuggler's Arrow IPC import into the columnar datastore (pj_datastore).
// Input: byte 0 picks the timestamp column (-1 = row index, else an Arrow column index); the rest is an
// Arrow IPC stream, as a DataSource plugin hands it to the host. The flow is the one
// pj_datastore/tests/arrow_import_test.cpp uses: schemaFromIpc -> register schema/topic ->
// importIpcStream -> flush/commit -> read every row back through a range query.
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>

#include "pj_base/span.hpp"
#include "pj_datastore/arrow_import.hpp"
#include "pj_datastore/engine.hpp"
#include "pj_datastore/query.hpp"
#include "pj_datastore/reader.hpp"
#include "pj_datastore/writer.hpp"

using namespace PJ;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) {
    return -1;
  }
  const int ts_col = static_cast<int>(data[0] % 5) - 1;
  PJ::Span<const uint8_t> ipc(data + 1, size - 1);

  auto schema_or = arrow_import::schemaFromIpc(ipc);
  if (!schema_or) {
    return 0;
  }
  auto& [type_tree, mappings] = *schema_or;

  DataEngine engine;
  auto ds_or = engine.createDataset(DatasetDescriptor{.source_name = "fuzz", .time_domain_id = 0});
  if (!ds_or) {
    return 0;
  }
  DataWriter writer = engine.createWriter();
  auto sid = writer.registerSchema("fuzz_schema", type_tree);
  if (!sid) {
    return 0;
  }
  TopicDescriptor desc;
  desc.name = "fuzz_topic";
  desc.schema_id = *sid;
  auto tid = writer.registerTopic(*ds_or, desc);
  if (!tid) {
    return 0;
  }

  auto status = arrow_import::importIpcStream(writer, *tid, ipc, mappings, ts_col);
  engine.commitChunks(writer.flushAll());
  if (!status) {
    return 0;
  }

  DataReader reader = engine.createReader();
  auto cursor = reader.rangeQuery(QueryRange{.topic_id = *tid,
                                             .t_min = std::numeric_limits<Timestamp>::min(),
                                             .t_max = std::numeric_limits<Timestamp>::max()});
  if (!cursor) {
    return 0;
  }
  volatile double sink = 0;
  cursor->forEach([&](const SampleRow& row) {
    const auto& chunk = *row.chunk;
    sink = sink + static_cast<double>(chunk.readTimestamp(row.row_index));
    for (std::size_t c = 0; c < chunk.columns.size(); ++c) {
      if (chunk.isNull(c, row.row_index)) {
        continue;
      }
      const auto* d = chunk.columns[c].descriptor.get();
      if (d == nullptr) {
        continue;
      }
      switch (d->logical_type) {
        case PrimitiveType::kUnspecified:
          break;
        case PrimitiveType::kString:
          sink = sink + static_cast<double>(chunk.readString(c, row.row_index).size());
          break;
        case PrimitiveType::kBool:
          sink = sink + (chunk.readBool(c, row.row_index) ? 1.0 : 0.0);
          break;
        default:
          sink = sink + chunk.readNumericAsDouble(c, row.row_index);
          break;
      }
    }
  });
  return 0;
}
