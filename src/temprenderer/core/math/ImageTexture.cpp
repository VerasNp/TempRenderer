#include "temprenderer/core/math/ImageTexture.hpp"

#include <algorithm>
#include <cmath>
#include <csetjmp>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>

#include <jpeglib.h>

namespace temprenderer::core::math {
namespace {

constexpr std::uint64_t maxImagePixels = 100000000;

struct JpegError {
  jpeg_error_mgr manager{};
  std::jmp_buf recovery;
  char message[JMSG_LENGTH_MAX]{};
};

struct JpegDecoder {
  jpeg_decompress_struct info{};
  JpegError error;

  ~JpegDecoder() { jpeg_destroy_decompress(&info); }
};

void failJpeg(j_common_ptr info) {
  auto &error = *reinterpret_cast<JpegError *>(info->err);
  info->err->format_message(info, error.message);
  std::longjmp(error.recovery, 1);
}

void checkJpegMessage(j_common_ptr info, int level) {
  if (level < 0) {
    failJpeg(info);
  }
}

} // namespace

ImageTexture::ImageTexture(const std::filesystem::path &path, float scale,
                           ImageProjection projection)
    : scale_(scale), projection_(projection) {
  if (!std::isfinite(scale_) || scale_ <= 0.0F) {
    throw std::runtime_error("Image texture scale must be positive and finite");
  }
  load(path);
}

ColorF ImageTexture::sample(const TextureContext &context) const noexcept {
  constexpr float spherePreviewRadius = 0.435F;
  const bool spherePreview = projection_ == ImageProjection::SPHERE_PREVIEW;
  const float u = spherePreview
                      ? 0.5F + std::clamp(context.normal.x, -1.0F, 1.0F) *
                                   spherePreviewRadius
                      : context.uv.u * scale_;
  const float v = spherePreview
                      ? 0.5F - std::clamp(context.normal.y, -1.0F, 1.0F) *
                                   spherePreviewRadius
                      : context.uv.v * scale_;
  const bool repeatU = !spherePreview && context.repeatU;
  const bool repeatV = !spherePreview && context.repeatV;
  const float mappedU = repeatU ? u - std::floor(u) : std::clamp(u, 0.0F, 1.0F);
  const float mappedV = repeatV ? v - std::floor(v) : std::clamp(v, 0.0F, 1.0F);
  const float x = mappedU * static_cast<float>(width_) - 0.5F;
  const float y = mappedV * static_cast<float>(height_) - 0.5F;
  const int x0 = static_cast<int>(std::floor(x));
  const int y0 = static_cast<int>(std::floor(y));
  const float tx = x - static_cast<float>(x0);
  const float ty = y - static_cast<float>(y0);
  const ColorF top = mix(pixel(mapX(x0, repeatU), mapY(y0, repeatV)),
                         pixel(mapX(x0 + 1, repeatU), mapY(y0, repeatV)), tx);
  const ColorF bottom =
      mix(pixel(mapX(x0, repeatU), mapY(y0 + 1, repeatV)),
          pixel(mapX(x0 + 1, repeatU), mapY(y0 + 1, repeatV)), tx);
  return mix(top, bottom, ty);
}

void ImageTexture::load(const std::filesystem::path &path) {
  const std::string filename = path.string();
  const std::unique_ptr<std::FILE, decltype(&std::fclose)> input(
      std::fopen(filename.c_str(), "rb"), &std::fclose);
  if (!input) {
    throw std::runtime_error("Unable to open image texture: " + filename);
  }

  // Keep mutable decoder state on the heap across libjpeg's error jump.
  const auto decoder = std::make_unique<JpegDecoder>();
  auto &info = decoder->info;
  auto &error = decoder->error;
  info.err = jpeg_std_error(&error.manager);
  error.manager.error_exit = failJpeg;
  error.manager.emit_message = checkJpegMessage;
  if (setjmp(error.recovery)) {
    throw std::runtime_error("Invalid JPEG texture '" + filename +
                             "': " + error.message);
  }

  jpeg_create_decompress(&info);
  jpeg_stdio_src(&info, input.get());
  jpeg_read_header(&info, TRUE);
  if (info.image_width == 0 || info.image_height == 0 ||
      static_cast<std::uint64_t>(info.image_width) * info.image_height >
          maxImagePixels) {
    throw std::runtime_error("Invalid JPEG dimensions: " + filename);
  }

  info.out_color_space = JCS_RGB;
  jpeg_start_decompress(&info);
  width_ = static_cast<int>(info.output_width);
  height_ = static_cast<int>(info.output_height);
  pixels_.reserve(static_cast<std::size_t>(width_) * height_);
  auto row = info.mem->alloc_sarray(reinterpret_cast<j_common_ptr>(&info),
                                    JPOOL_IMAGE, info.output_width * 3, 1);
  constexpr float channelScale = 1.0F / MAXJSAMPLE;
  while (info.output_scanline < info.output_height) {
    jpeg_read_scanlines(&info, row, 1);
    for (int x = 0; x < width_; ++x) {
      const auto *rgb = row[0] + x * 3;
      pixels_.push_back({rgb[0] * channelScale, rgb[1] * channelScale,
                         rgb[2] * channelScale});
    }
  }
  jpeg_finish_decompress(&info);
}

int ImageTexture::mapX(int x, bool repeat) const noexcept {
  if (!repeat) {
    return std::clamp(x, 0, width_ - 1);
  }
  const int wrapped = x % width_;
  return wrapped < 0 ? wrapped + width_ : wrapped;
}

int ImageTexture::mapY(int y, bool repeat) const noexcept {
  if (!repeat) {
    return std::clamp(y, 0, height_ - 1);
  }
  const int wrapped = y % height_;
  return wrapped < 0 ? wrapped + height_ : wrapped;
}

ColorF ImageTexture::pixel(int x, int y) const noexcept {
  return pixels_[static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width_) +
                 static_cast<std::size_t>(x)];
}

ColorF ImageTexture::mix(const ColorF &a, const ColorF &b,
                         float amount) noexcept {
  return a * (1.0F - amount) + b * amount;
}

} // namespace temprenderer::core::math
