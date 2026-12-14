#include "core/config/SceneConfig.hpp"
#include "core/logging/LoggerManager.hpp"

#include <cmath>

namespace temprenderer::core::config {

SceneConfig
SceneConfig::loadConfig(const parsers::ConfigValue &config,
                        const std::filesystem::path &baseDirectory) {
  LC_LOG_VERBOSE(logging::LogLevel::INFO, "Loading scene config");
  SceneConfig scene;
  if (const auto *worldConfig = config.get("world")) {
    scene.world = WorldConfig::loadConfig(*worldConfig);
  }
  if (const auto *cameraConfig = config.get("camera")) {
    scene.camera = CameraConfig::loadConfig(*cameraConfig);
  }

  if (const auto *projectionConfig = config.get("projection")) {
    if (const auto typeConfig = projectionConfig->get("type")) {
      const std::string type = typeConfig->asString("perspective");
      if (type == "orthographic") {
        scene.camera.projection = CameraProjection::ORTHOGRAPHIC;
      } else if (type == "oblique") {
        scene.camera.projection = CameraProjection::OBLIQUE;
      } else {
        scene.camera.projection = CameraProjection::PERSPECTIVE;
      }
    }
    if (const auto fovConfig = projectionConfig->get("fov")) {
      scene.camera.fov = fovConfig->asFloat(scene.camera.fov);
    }
    if (const auto nearConfig = projectionConfig->get("near")) {
      scene.camera.nearPlane = nearConfig->asFloat(scene.camera.nearPlane);
    }
    if (const auto farConfig = projectionConfig->get("far")) {
      scene.camera.farPlane = farConfig->asFloat(scene.camera.farPlane);
    }
  }

  if (const auto *orientationConfig = config.get("orientation")) {
    if (const auto azimuthConfig = orientationConfig->get("azimuth")) {
      scene.camera.azimuth = azimuthConfig->asFloat(0.0F);
    }
    if (const auto elevationConfig = orientationConfig->get("elevation")) {
      scene.camera.elevation = elevationConfig->asFloat(0.0F);
    }
    if (const auto rollConfig = orientationConfig->get("roll")) {
      scene.camera.roll = rollConfig->asFloat(0.0F);
    }

    const float azimuth = scene.camera.azimuth * 3.14159265358979323846F / 180.0F;
    const float elevation = scene.camera.elevation * 3.14159265358979323846F / 180.0F;
    const float cosElevation = std::cos(elevation);
    const kwp::Vec3 direction{
        std::sin(azimuth) * cosElevation,
        std::sin(elevation),
        -std::cos(azimuth) * cosElevation};
    scene.camera.lookAt = scene.camera.eye + direction * 100.0F;
  }

  if (const auto lightsValue = config.get("lights")) {
    for (const auto &lightConfig : lightsValue->asArray()) {
      scene.lights.push_back(LightConfig::loadConfig(lightConfig));
    }
  }
  if (const auto objectsValue = config.get("objects")) {
    for (const auto &objectConfig : objectsValue->asArray()) {
      scene.objects.push_back(
          ObjectConfig::loadConfig(objectConfig, baseDirectory));
    }
  }
  LC_LOG_VERBOSE(logging::LogLevel::INFO, "Scene config loaded successfully");
  return scene;
}
} // namespace temprenderer::core::config
