#pragma once
#include "core/config/SceneConfig.hpp"
#include "core/math/Materials.hpp"
#include "kwp/Point3.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace temprenderer::renderer {
class Light {
public:
  Light(std::string name, core::config::LightType lightType,
        kwp::Point3 position, core::math::ColorF color, kwp::Scalar intensity,
        kwp::Scalar width = 0.0F, kwp::Scalar height = 0.0F,
        kwp::Vec3 direction = {0.0F, 0.0F, -1.0F}, float innerAngle = 20.0F,
        float outerAngle = 30.0F)
      : name_(name), lightType_(lightType), position_(position), color_(color),
        intensity_(intensity), width_(width), height_(height) {
    const auto length = direction.length();
    if (std::isfinite(length) && length > kwp::epsilon) {
      direction_ = direction / length;
    }
    constexpr float degreesToRadians = std::numbers::pi_v<float> / 180.0F;
    const float outer = std::clamp(outerAngle, 0.0F, 90.0F);
    innerCosine_ =
        std::cos(std::clamp(innerAngle, 0.0F, outer) * degreesToRadians);
    outerCosine_ = std::cos(outer * degreesToRadians);
  }
  ~Light() = default;
  /**
   * @brief TODO
   *
   * @return
   */
  [[nodiscard]] kwp::Point3 getPosition() const noexcept {
    return this->position_;
  }

  /**
   * @brief TODO
   *
   * @return
   */
  [[nodiscard]] core::math::ColorF getColor() const noexcept {
    return this->color_;
  }

  /**
   * @brief TODO
   *
   * @return
   */
  [[nodiscard]] kwp::Scalar getIntensity() const noexcept {
    return this->intensity_;
  }

  [[nodiscard]] core::config::LightType getLightType() const noexcept {
    return this->lightType_;
  }

  [[nodiscard]] kwp::Point3 samplePosition(float u, float v) const noexcept {
    return position_ +
           kwp::Vec3{(u - 0.5F) * width_, (v - 0.5F) * height_, 0.0F};
  }

  [[nodiscard]] kwp::Vec3 getDirection() const noexcept { return direction_; }

  [[nodiscard]] float spotFalloff(const kwp::Vec3 &towardLight) const noexcept {
    const float cosine = kwp::dot(direction_, -towardLight);
    if (cosine >= innerCosine_) {
      return 1.0F;
    }
    if (cosine <= outerCosine_) {
      return 0.0F;
    }
    const float t = (cosine - outerCosine_) / (innerCosine_ - outerCosine_);
    return t * t * (3.0F - 2.0F * t);
  }

  [[nodiscard]] bool isAreaLight() const noexcept {
    return lightType_ == core::config::LightType::AREA && width_ > 0.0F &&
           height_ > 0.0F;
  }

private:
  std::string name_;
  core::config::LightType lightType_;
  kwp::Point3 position_;
  core::math::ColorF color_;
  kwp::Scalar intensity_;
  kwp::Scalar width_;
  kwp::Scalar height_;
  kwp::Vec3 direction_{0.0F, 0.0F, -1.0F};
  float innerCosine_;
  float outerCosine_;
};
} // namespace temprenderer::renderer
