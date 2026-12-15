// Fuzz the 3D scene's URDF parser (pj::scene3d::parseUrdf, QDomDocument based): robot descriptions arrive from
// data sources (ROS /robot_description) and from files the user opens. Input: the URDF XML text.
// No package resolver (nullptr is the parser's documented "skip mesh resolution" mode) and no limits (the native
// desktop path). Each call parses into a fresh RobotModel; nothing persists between inputs.
#include <cstddef>
#include <cstdint>
#include <string>

#include "urdf_parser.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  const std::string xml(reinterpret_cast<const char*>(data), size);
  (void)pj::scene3d::looksLikeXacro(xml, "robot.urdf");
  auto [model, error] = pj::scene3d::parseUrdf(xml, nullptr, "fuzz_robot", false, "robot.urdf");
  if (model) {
    volatile std::size_t n = model->links.size() + model->joints.size();
    (void)n;
  }
  return 0;
}
