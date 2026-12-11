#include "temprenderer/core/math/Materials.hpp"

#include <algorithm>
#include <cmath>

namespace temprenderer::core::math {

Material Material::ceramic() noexcept {
  Material material;
  material.ka = Color{22, 64, 86}.toFloat();
  material.kd = Color{26, 134, 186}.toFloat();
  material.glaze = Glaze{};
  return material;
}

Material Material::rubber() noexcept {
  Material material;
  material.ka = Color{58, 23, 16}.toFloat();
  material.kd = Color{147, 49, 32}.toFloat();
  material.ks = Color{8, 8, 8}.toFloat();
  material.alpha = 8.0F;
  return material;
}

Material Material::galvanizedSteel() noexcept {
  Material material;
  material.kd = Color{110, 110, 110}.toFloat();
  material.metallic = 1.0F;
  material.roughness = 0.48F;
  return material;
}

Material Material::wood() noexcept {
  Material material;
  material.ka = Color{30, 20, 10}.toFloat();
  material.kd = Color{180, 120, 70}.toFloat();
  material.ks = Color{10, 10, 10}.toFloat();
  material.alpha = 8.0F;
  return material;
}

float Glaze::transmission(float cosine) const noexcept {
  const float grazing = 1.0F - std::clamp(cosine, 0.0F, 1.0F);
  return (1.0F - normalReflectance) * (1.0F - std::pow(grazing, 5.0F));
}

ColorF evaluateMicrofacetSpecular(const ColorF &f0, float nDotL, float nDotV,
                                  float nDotH, float vDotH,
                                  float roughness) noexcept {
  constexpr float pi = 3.14159265358979323846F;
  nDotL = std::clamp(nDotL, 0.0F, 1.0F);
  nDotV = std::clamp(nDotV, 0.0F, 1.0F);
  nDotH = std::clamp(nDotH, 0.0F, 1.0F);
  vDotH = std::clamp(vDotH, 0.0F, 1.0F);
  roughness = std::clamp(roughness, 0.04F, 1.0F);
  if (nDotL <= 0.0F || nDotV <= 0.0F) {
    return {0.0F, 0.0F, 0.0F};
  }

  const float alpha = roughness * roughness;
  const float alphaSquared = alpha * alpha;
  const float denominator = nDotH * nDotH * (alphaSquared - 1.0F) + 1.0F;
  const float distribution = alphaSquared / (pi * denominator * denominator);
  const float k = (roughness + 1.0F) * (roughness + 1.0F) / 8.0F;
  const float geometryL = nDotL / (nDotL * (1.0F - k) + k);
  const float geometryV = nDotV / (nDotV * (1.0F - k) + k);
  const float fresnelWeight = std::pow(1.0F - vDotH, 5.0F);
  const ColorF fresnel{f0.r + (1.0F - f0.r) * fresnelWeight,
                       f0.g + (1.0F - f0.g) * fresnelWeight,
                       f0.b + (1.0F - f0.b) * fresnelWeight};
  return fresnel * (distribution * geometryL * geometryV /
                    std::max(4.0F * nDotL * nDotV, 1.0e-5F));
}

} // namespace temprenderer::core::math
