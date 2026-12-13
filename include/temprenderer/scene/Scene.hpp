#pragma once
#include "Hittable.hpp"
#include "core/config/ObjectConfig.hpp"
#include "renderer/Camera.hpp"
#include "renderer/Light.hpp"

#include <algorithm>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace temprenderer::scene {
class Scene : public Hittable {
public:
  struct ObjectInfo {
    std::string name;
    core::config::ObjectType type = core::config::ObjectType::UNKNOWN;
  };

  void
  addObject(std::shared_ptr<Hittable> object, std::string name = {},
            core::config::ObjectType type = core::config::ObjectType::UNKNOWN) {
    objects_.push_back({std::move(object), {std::move(name), type}});
  }

  [[nodiscard]] bool
  intersect(const core::math::Ray &ray,
            SurfaceInteraction *isec) const noexcept override {
    bool hitAnything = false;
    kwp::Scalar closestSoFar = std::numeric_limits<kwp::Scalar>::max();
    SurfaceInteraction tempIsect{};

    for (std::size_t i = 0; i < objects_.size(); ++i) {
      if (objects_[i].geometry->intersect(ray, &tempIsect)) {
        kwp::Scalar dist = (tempIsect.point - ray.getOrigin()).length();
        if (dist < closestSoFar) {
          closestSoFar = dist;
          *isec = tempIsect;
          isec->objectIndex = i;
          hitAnything = true;
        }
      }
    }
    return hitAnything;
  }

  [[nodiscard]] const ObjectInfo *
  pick(const core::math::Ray &ray) const noexcept {
    SurfaceInteraction hit{};
    return intersect(ray, &hit) ? &objects_[*hit.objectIndex].info : nullptr;
  }

  void addLight(const std::shared_ptr<renderer::Light> &light) {
    this->light_.push_back(light);
  }

  [[nodiscard]] const std::vector<std::shared_ptr<renderer::Light>> &
  getLights() const noexcept {
    return light_;
  }

  void addCamera(const std::shared_ptr<renderer::Camera> &camera) {
    this->camera_ = camera;
  };

  void setBackgroundColor(const core::math::ColorF &color) {
    this->backgroundColor_ = color;
  }

  core::math::ColorF getBackgroundColor() const {
    return this->backgroundColor_;
  }

  std::shared_ptr<renderer::Camera> getCamera() { return this->camera_; }

  [[nodiscard]] std::shared_ptr<renderer::Light> getSpecificLightByType(
      const core::config::LightType &lightType) const noexcept {
    auto it =
        std::find_if(this->light_.begin(), this->light_.end(),
                     [lightType](const std::shared_ptr<renderer::Light> &l) {
                       return l.get()->getLightType() == lightType;
                     });
    return (it != this->light_.end()) ? *it : nullptr;
  }

private:
  std::shared_ptr<renderer::Camera> camera_;
  std::vector<std::shared_ptr<renderer::Light>> light_;
  struct Object {
    std::shared_ptr<Hittable> geometry;
    ObjectInfo info;
  };
  std::vector<Object> objects_;
  core::math::ColorF backgroundColor_;
};
} // namespace temprenderer::scene
