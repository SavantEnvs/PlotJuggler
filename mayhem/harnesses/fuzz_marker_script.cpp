// Fuzz pj_scripting's whole-series marker engine (pj_scripting/src/marker_engine.cpp): marker rules are Luau
// scripts embedded in layout files and run by the app and the headless runner. The app first syntax-checks a rule
// with validateScript(), then runs it with runMarkerScript() over the loaded series. Input: the Luau source.
// The rule runs over a small fixed set of series (the names upstream's marker_engine_test uses), with upstream's
// default budget: memory cap and instruction fuel, both deterministic counters, not clocks. No cancellation callback.
// Each call builds its own sandboxed VM; the series are read-only constants, so nothing persists between inputs.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "pj_scripting/marker_engine.h"

namespace {

using PJ::scripting::SeriesView;

const std::map<std::string, SeriesView>& fixedSeries() {
  static const std::map<std::string, SeriesView> series = [] {
    constexpr double kSec = 1e9;
    std::map<std::string, SeriesView> m;
    SeriesView v, sine, mode, flag;
    for (int i = 0; i < 64; ++i) {
      const double t = i * 0.05 * kSec;
      v.timestamps.push_back(t);
      v.values.push_back((i % 7 == 3) ? 3.0 : 0.1 * (i % 5));
      sine.timestamps.push_back(t);
      sine.values.push_back(std::sin(2.0 * 3.14159265358979 * 5.0 * i * 0.05));
      mode.timestamps.push_back(t);
      mode.values.push_back(static_cast<double>((i / 8) % 3));
      flag.timestamps.push_back(t);
      flag.values.push_back((i / 5) % 2 ? 1.0 : 0.0);
    }
    m.emplace("v", std::move(v));
    m.emplace("sine", std::move(sine));
    m.emplace("mode", std::move(mode));
    m.emplace("flag", std::move(flag));
    m.emplace("empty", SeriesView{});
    return m;
  }();
  return series;
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const std::string source(reinterpret_cast<const char*>(data), size);
  std::string error;
  if (!PJ::scripting::validateScript(source, &error)) {
    return 0;
  }
  const auto& series = fixedSeries();
  PJ::scripting::SeriesProvider provider;
  for (const auto& [name, view] : series) {
    provider.names.push_back(name);
  }
  provider.get = [&series](const std::string& name) -> const SeriesView* {
    auto it = series.find(name);
    return it == series.end() ? nullptr : &it->second;
  };
  std::size_t output_bytes = 0;
  auto markers = PJ::scripting::runMarkerScript(source, provider, &error, {}, {},
                                                PJ::scripting::kMaxMarkerOutputBytes, &output_bytes);
  (void)markers;
  return 0;
}
