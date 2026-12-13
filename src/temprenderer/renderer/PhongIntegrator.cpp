#include "renderer/PhongIntegrator.hpp"
#include "temprenderer/core/math/Materials.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace temprenderer::renderer {

core::math::Color PhongIntegrator::li(const core::math::Ray &ray,
                                      const scene::Scene &scene) const {
  scene::SurfaceInteraction isect{};
  if (scene.intersect(ray, &isect)) {
    const auto &normal = isect.normal;
    core::math::ColorF ambientLightColor{0.0F, 0.0F, 0.0F};
    for (const auto &light : scene.getLights()) {
      if (light->getLightType() == core::config::LightType::AMBIENT) {
        ambientLightColor += light->getColor() * light->getIntensity();
      }
      result += accumulated;
    }
    const core::math::ColorF ambientCoefficient =
        isect.material.ka.value_or(core::math::ColorF{0.0F, 0.0F, 0.0F});
    core::math::ColorF result = ambientLightColor * ambientCoefficient;
    kwp::Vec3 v = (ray.getOrigin() - isect.point).normalize();
    const kwp::Scalar alpha = isect.material.alpha.value_or(32.0F);
    const core::math::ColorF specularTerm =
        isect.material.ks.value_or(core::math::ColorF{0.0F, 0.0F, 0.0F});
    constexpr unsigned int areaSamplesPerAxis = 4;
    for (const auto &light : scene.getLights()) {
      using core::config::LightType;
      const auto type = light->getLightType();
      if (type == LightType::AMBIENT || type == LightType::UNKNOWN) {
        continue;
      }
      const unsigned int sampleCount =
          light->isAreaLight() ? areaSamplesPerAxis * areaSamplesPerAxis : 1U;
      core::math::ColorF accumulated{0.0F, 0.0F, 0.0F};
      for (unsigned int sample = 0; sample < sampleCount; ++sample) {
        const float u =
            light->isAreaLight()
                ? (static_cast<float>(sample % areaSamplesPerAxis) + 0.5F) /
                      areaSamplesPerAxis
                : 0.5F;
        const float vSample =
            light->isAreaLight()
                ? (static_cast<float>(sample / areaSamplesPerAxis) + 0.5F) /
                      areaSamplesPerAxis
                : 0.5F;
        const bool directional = type == LightType::DIRECTIONAL;
        kwp::Vec3 direction = -light->getDirection();
        kwp::Point3 lightPosition{};
        if (!directional) {
          lightPosition = light->samplePosition(u, vSample);
          const kwp::Vec3 toLight = lightPosition - isect.point;
          const kwp::Scalar distanceToLight = toLight.length();
          if (distanceToLight <= kwp::epsilon) {
            continue;
          }
          direction = toLight / distanceToLight;
        }
        const float falloff =
            type == LightType::SPOT ? light->spotFalloff(direction) : 1.0F;
        if (falloff <= 0.0F) {
          continue;
        }
        const kwp::Scalar nDotL = std::max(kwp::dot(normal, direction), 0.0F);
        if (nDotL <= 0.0F) {
          continue;
        }
        if (this->shadows_) {
          const kwp::Point3 shadowOrigin = isect.point + isect.normal * 5e-3F;
          kwp::Vec3 shadowDirection = direction;
          auto shadowLimit = std::numeric_limits<kwp::Scalar>::infinity();
          if (!directional) {
            const auto toLight = lightPosition - shadowOrigin;
            shadowLimit = toLight.length();
            if (shadowLimit > kwp::epsilon) {
              shadowDirection = toLight / shadowLimit;
            }
          }
          scene::SurfaceInteraction shadowIsect{};
          if (scene.intersect(core::math::Ray{shadowOrigin, shadowDirection},
                              &shadowIsect) &&
              (shadowIsect.point - shadowOrigin).length() < shadowLimit) {
            continue;
          }
        }
        const core::math::ColorF incident =
            light->getColor() *
            (light->getIntensity() * falloff / static_cast<float>(sampleCount));
        const kwp::Vec3 reflection = 2.0F * nDotL * normal - direction;
        const float highlight =
            std::pow(std::max(kwp::dot(v, reflection), 0.0F), alpha);
        accumulated +=
            incident * nDotL * (isect.material.kd + specularTerm * highlight);
      }
      result += accumulated;
    }
    return core::math::Color::fromFloat(result);
  }
  return backgroundColor_;
}

} // namespace temprenderer::renderer
