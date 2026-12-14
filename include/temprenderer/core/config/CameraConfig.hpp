#pragma once
#include "core/parsers/ParserPort.hpp"
#include "kwp/Point3.hpp"
#include "kwp/Vec3.hpp"

namespace temprenderer::core::config {
enum class CameraProjection { PERSPECTIVE, ORTHOGRAPHIC, OBLIQUE };

/**
 * @brief Camera configuration.
 */
struct CameraConfig {
  std::string name;
  kwp::Point3 eye{0, 0, 0};
  kwp::Point3 lookAt{0, 0, -1};
  kwp::Vec3 up{0, 1, 0};
  float focalLength = 1.0F;
  float fov = 60.0F;
  float nearPlane = 0.1F;
  float farPlane = 1000.0F;
  float azimuth = 0.0F;
  float elevation = 0.0F;
  float roll = 0.0F;
  CameraProjection projection = CameraProjection::PERSPECTIVE;
  float obliqueHorizontal = 0.0F;
  float obliqueVertical = 0.0F;
  bool fovConfigured = false; // Explicit FOV-configured flag

  [[nodiscard]] static CameraConfig
  loadConfig(const parsers::ConfigValue &cameraConfig) noexcept;
};
} // namespace temprenderer::core::config
