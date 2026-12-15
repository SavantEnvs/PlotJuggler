// Fuzz pj_scripting's Luau filter engine (pj_scripting/src/luau_engine.cpp): filter modules arrive embedded in
// layout files and from the filter catalogue, and the app compiles them with inspectModule() to list their
// classes, then instantiates one with createInstance() and steps it with calculate(). Input: the Luau source.
// A fresh engine (its own sandboxed VMs, upstream's default memory cap and instruction fuel, both deterministic
// counters, not clocks) is built per input; nothing persists between inputs.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "pj_scripting/script_engine.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const std::string source(reinterpret_cast<const char*>(data), size);
  auto engine = PJ::scripting::makeLuauEngine();
  auto classes = engine->inspectModule(source, "fuzz.luau");
  if (!classes.has_value()) {
    return 0;
  }
  for (const auto& klass : *classes) {
    auto instance = engine->createInstance(klass, "{}");
    if (!instance.has_value() || !*instance) {
      continue;
    }
    auto& f = **instance;
    f.setTimeOrigin(0);
    (void)f.calculate(0.0, PJ::scripting::FilterInstance::InputValue{1.5});
    (void)f.calculate(0.25, PJ::scripting::FilterInstance::InputValue{std::string_view("x")});
    f.reset();
    (void)f.calculate(0.5, PJ::scripting::FilterInstance::InputValue{-3.0});
  }
  return 0;
}
