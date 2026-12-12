#include "core/config/CameraConfig.hpp"
#include "core/config/utils.hpp"
#include "core/logging/LoggerManager.hpp"

namespace temprenderer::core::config {
[[nodiscard]] CameraConfig
CameraConfig::loadConfig(const parsers::ConfigValue &cameraConfig) noexcept {
  LC_LOG_VERBOSE(logging::LogLevel::INFO, "Loading camera config");
  CameraConfig config;
  config.name = cameraConfig.get("name")
                    ? cameraConfig.get("name")->asString("")
                    : "";
  if (const auto eyeConfig = cameraConfig.get("eye")) {
    config.eye = parsePoint3DDataFromConfig(*eyeConfig);
  }
  if (const auto lookAtConfig = cameraConfig.get("look_at")) {
    config.lookAt = parsePoint3DDataFromConfig(*lookAtConfig);
  }
  if (const auto upConfig = cameraConfig.get("up")) {
    config.up = parseVector3DDataFromConfig(*upConfig);
  }
  config.focalLength =
      cameraConfig.get("focal_length")
          ? cameraConfig.get("focal_length")->asFloat(config.focalLength)
          : config.focalLength;

  if (const auto projectionConfig = cameraConfig.get("projection")) {
    const std::string projection = projectionConfig->asString("perspective");
    if (projection == "orthographic") {
      config.projection = CameraProjection::ORTHOGRAPHIC;
    } else if (projection == "oblique") {
      config.projection = CameraProjection::OBLIQUE;
    } else {
      config.projection = CameraProjection::PERSPECTIVE;
    }
  }

  config.obliqueHorizontal =
      cameraConfig.get("oblique_x")
          ? cameraConfig.get("oblique_x")->asFloat(0.0F)
          : 0.0F;
  config.obliqueVertical =
      cameraConfig.get("oblique_y")
          ? cameraConfig.get("oblique_y")->asFloat(0.0F)
          : 0.0F;

  LC_LOG_VERBOSE(logging::LogLevel::INFO, "Camera config loaded successfully");
  return config;
}
} // namespace temprenderer::core::config
