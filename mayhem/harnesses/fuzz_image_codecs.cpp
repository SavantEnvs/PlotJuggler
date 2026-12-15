// Fuzz pj_scene2D's image codecs (turbojpeg + libpng behind PlotJuggler's own header peek, size limits and
// Mono16 normalisation): image topic payloads from any data source (ROS sensor_msgs/CompressedImage, MCAP,
// Mosaico) reach AutoImageCodec through ImageMediaSource, and depth frames wrapped in a PNG reach
// recoverContainerRawSamples. Input: byte 0 selects the colour output (RGB / RGBA), the rest is the payload.
// Every codec object is built per input; nothing persists between inputs.
#include <cstddef>
#include <cstdint>
#include <memory>

#include "pj_scene2d_core/codecs.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) {
    return -1;
  }
  const PJ::ColorOutput output = (data[0] & 1) ? PJ::ColorOutput::kRgba : PJ::ColorOutput::kRgb;
  const uint8_t* payload = data + 1;
  const size_t n = size - 1;

  // The header peek the app runs before decoding (SceneImageDecoder) to bound what the codec allocates.
  const PJ::ImageContainer container = PJ::sniffImageContainer(payload, n);
  const PJ::ImageHeader header = PJ::peekImageHeader(payload, n, container);
  volatile size_t bound = PJ::codecWorkspaceBound(header, container);
  (void)bound;

  // The production decode: AutoImageCodec over the raw bytes, as ImageMediaSource stages them.
  PJ::DecodedFrame staged;
  staged.pixels = std::make_shared<std::vector<uint8_t>>(payload, payload + n);
  PJ::AutoImageCodec codec(output);
  auto decoded = codec.decode(staged);
  if (decoded.has_value() && decoded->pixels) {
    volatile size_t px = decoded->pixels->size() + static_cast<size_t>(decoded->width) * decoded->height;
    (void)px;
  }

  // The PNG/JPEG-wrapped raw-buffer path (depth frames stored as an 8-bit grayscale PNG).
  auto raw = PJ::recoverContainerRawSamples(payload, n);
  if (raw.has_value() && *raw) {
    volatile size_t r = (*raw)->size();
    (void)r;
  }
  return 0;
}
