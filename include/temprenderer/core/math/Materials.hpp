#pragma once
#include "Textures.hpp"

#include <memory>
#include <optional>

namespace temprenderer::core::math {

[[nodiscard]] ColorF evaluateMicrofacetSpecular(const ColorF &f0, float nDotL,
                                                float nDotV, float nDotH,
                                                float vDotH,
                                                float roughness) noexcept;

struct Glaze {
  float roughness = 0.24F;
  static constexpr float normalReflectance = 0.04F;

  [[nodiscard]] float transmission(float cosine) const noexcept;
};

struct Material {
  [[nodiscard]] static Material ceramic() noexcept;
  [[nodiscard]] static Material rubber() noexcept;
  [[nodiscard]] static Material galvanizedSteel() noexcept;
  [[nodiscard]] static Material wood() noexcept;

  std::shared_ptr<const Texture> texture;
  ColorF kd = ColorF{0, 0, 0};
  std::optional<ColorF> ks;
  std::optional<ColorF> ka;
  std::optional<float> alpha;
  float metallic = 0.0F;
  float roughness = 0.5F;
  std::optional<Glaze> glaze;

  [[nodiscard]] ColorF
  sampleColor(const TextureContext &context) const noexcept {
    if (texture) {
      return texture->sample(context);
    }
    return kd;
  }

  [[nodiscard]] float
  sampleRoughness(const TextureContext &context) const noexcept {
    return texture ? texture->sampleRoughness(context, roughness) : roughness;
  }

  [[nodiscard]] kwp::Vec3 sampleNormal(const TextureContext &context,
                                       const kwp::Vec3 &normal) const noexcept {
    return texture ? texture->sampleNormal(context, normal) : normal;
  }

  [[nodiscard]] ColorF sampleColor(const kwp::Point3 &point) const noexcept {
    TextureContext context;
    context.worldPosition = point;
    context.localPosition = point;
    return sampleColor(context);
  }
};
} // namespace temprenderer::core::math
