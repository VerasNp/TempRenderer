#include "scene/SceneComposer.hpp"
#include "core/logging/LoggerManager.hpp"
#include "renderer/Cone.hpp"
#include "renderer/Cylinder.hpp"
#include "renderer/Light.hpp"
#include "renderer/Plane.hpp"
#include "renderer/Sphere.hpp"
#include <cmath>

namespace temprenderer::scene {

namespace {
std::shared_ptr<Hittable>
buildObject(const core::config::ObjectConfig &objectConfig) {
  if (objectConfig.type == core::config::ObjectType::SPHERE) {
    const auto [position, radius] =
        std::get<core::config::SphereConfig>(objectConfig.props);
    return std::make_shared<Sphere>(position, radius, objectConfig.material);
  }
  if (objectConfig.type == core::config::ObjectType::CONE) {
    const auto [baseCenter, baseRadius, vertex] =
        std::get<core::config::ConeConfig>(objectConfig.props);
    return std::make_shared<renderer::Cone>(baseCenter, baseRadius, vertex,
                                            objectConfig.material);
  }
  if (objectConfig.type == core::config::ObjectType::PLANE) {
    const auto [point, normal] =
        std::get<core::config::PlaneConfig>(objectConfig.props);
    return std::make_shared<renderer::Plane>(point, normal,
                                             objectConfig.material);
  }
  if (objectConfig.type == core::config::ObjectType::CYLINDER) {
    const auto [baseCenter, baseRadius, height] =
        std::get<core::config::CylinderConfig>(objectConfig.props);
    return std::make_shared<renderer::Cylinder>(baseCenter, baseRadius, height,
                                                objectConfig.material);
  }
  LC_LOG(core::logging::LogLevel::WARNING, "Object type not recognized");
  return nullptr;
}
} // namespace

Scene SceneComposer::compose(const core::config::SceneConfig &sceneConfig,
                             const core::config::RenderConfig &renderConfig) {
  LC_LOG_VERBOSE(core::logging::LogLevel::INFO, "Scene being composed");
  Scene scene;
  scene.setBackgroundColor(sceneConfig.world.background.color);
  renderer::ProjectionType projection =
      renderer::ProjectionType::PERSPECTIVE;
  if (sceneConfig.camera.projection ==
      core::config::CameraProjection::ORTHOGRAPHIC) {
    projection = renderer::ProjectionType::ORTHOGRAPHIC;
  } else if (sceneConfig.camera.projection ==
             core::config::CameraProjection::OBLIQUE) {
    projection = renderer::ProjectionType::OBLIQUE;
  }
  float focalLength = sceneConfig.camera.focalLength;
  if (sceneConfig.camera.fovConfigured) {
    const float radians =
        sceneConfig.camera.fov * 3.14159265358979323846F / 180.0F;
    focalLength =
        renderConfig.viewportHeight / (2.0F * std::tan(radians / 2.0F));
  }
  scene.addCamera(std::make_shared<renderer::Camera>(
      sceneConfig.camera.name, sceneConfig.camera.eye, focalLength,
      renderConfig.resolutionWidth, renderConfig.resolutionHeight,
      renderConfig.viewportWidth, renderConfig.viewportHeight, projection,
      sceneConfig.camera.lookAt, sceneConfig.camera.up,
      sceneConfig.camera.obliqueHorizontal,
      sceneConfig.camera.obliqueVertical, sceneConfig.camera.nearPlane,
      sceneConfig.camera.farPlane, sceneConfig.camera.roll));
  for (const auto &lightConfig : sceneConfig.lights) {
    scene.addLight(std::make_shared<renderer::Light>(
        lightConfig.name, lightConfig.type, lightConfig.position,
        lightConfig.color, lightConfig.intensity, lightConfig.width,
        lightConfig.height));
  }
  for (auto objectConfig : sceneConfig.objects) {
    scene.addObject(buildObject(objectConfig));
  }
  LC_LOG_VERBOSE(core::logging::LogLevel::INFO, "Scene composed successfully");
  return scene;
}
} // namespace temprenderer::scene
