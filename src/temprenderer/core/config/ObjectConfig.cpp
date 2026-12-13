#include "core/config/ObjectConfig.hpp"

#include "core/config/utils.hpp"
#include "core/parsers/ParserPort.hpp"
#include <algorithm>
#include <stdexcept>

namespace temprenderer::core::config {
namespace {

math::Material materialByType(const std::string &type) {
  if (type == "custom") {
    return {};
  }
  if (type == "ceramic") {
    return math::Material::ceramic();
  }
  if (type == "rubber") {
    return math::Material::rubber();
  }
  if (type == "galvanized_steel") {
    return math::Material::galvanizedSteel();
  }
  if (type == "wood") {
    return math::Material::wood();
  }
  throw std::runtime_error("Unsupported material type: " + type);
}

} // namespace

[[nodiscard]] ObjectConfig
ObjectConfig::loadConfig(const parsers::ConfigValue &config,
                         const std::filesystem::path &baseDirectory) {
  LC_LOG_VERBOSE(logging::LogLevel::INFO, "Loading objects config");
  ObjectConfig object;
  if (const auto *name = config.get("name")) {
    object.name = name->asString();
  }
  object.type = stringToObjectType(config.get("type")->asString());
  object.props = createDefaultObjectProps(object.type);
  setObjectProps(object, config, baseDirectory);
  LC_LOG_VERBOSE(logging::LogLevel::INFO, "Objects config loaded successfully");
  return object;
}

[[nodiscard]] ObjectType
ObjectConfig::stringToObjectType(const std::string &objectType) noexcept {
  if (objectType == "sphere") {
    return ObjectType::SPHERE;
  }
  if (objectType == "cone") {
    return ObjectType::CONE;
  }
  if (objectType == "plane") {
    return ObjectType::PLANE;
  }
  if (objectType == "cylinder") {
    return ObjectType::CYLINDER;
  }
  LC_LOG(logging::LogLevel::WARNING,
         "Unknown object type '" + objectType + "'");
  return ObjectType::UNKNOWN;
}

[[nodiscard]] ObjectProps
ObjectConfig::createDefaultObjectProps(const ObjectType type) noexcept {
  switch (type) {
  case ObjectType::SPHERE:
    return SphereConfig{};
  case ObjectType::CONE:
    return ConeConfig{};
  case ObjectType::PLANE:
    return PlaneConfig{};
  case ObjectType::CYLINDER:
    return CylinderConfig{};
  default:;
    return std::monostate{};
  }
}

/**
 * @brief TODO
 *
 * @param object
 * @param propsConfig
 */
void ObjectConfig::setObjectProps(ObjectConfig &object,
                                  const parsers::ConfigValue &propsConfig,
                                  const std::filesystem::path &baseDirectory) {
  if (object.type == ObjectType::UNKNOWN) {
    exit(1);
  }
  if (object.type == ObjectType::SPHERE) {
    auto &sphere = std::get<SphereConfig>(object.props);
    if (const auto position = propsConfig.get("center")) {
      sphere.center = parsePoint3DDataFromConfig(*position);
    }
    if (const auto radiusOpt = propsConfig.get("radius")) {
      sphere.radius = radiusOpt->asFloat(sphere.radius);
    }
  } else if (object.type == ObjectType::CONE) {
    auto &cone = std::get<ConeConfig>(object.props);
    if (const auto position = propsConfig.get("base_center")) {
      cone.baseCenter = parsePoint3DDataFromConfig(*position);
    }
    if (const auto position = propsConfig.get("vertex")) {
      cone.vertex = parsePoint3DDataFromConfig(*position);
    }
    if (const auto radiusOpt = propsConfig.get("base_radius")) {
      cone.baseRadius = radiusOpt->asFloat(cone.baseRadius);
    }
  } else if (object.type == ObjectType::PLANE) {
    auto &plane = std::get<PlaneConfig>(object.props);
    if (const auto position = propsConfig.get("point")) {
      plane.point = parsePoint3DDataFromConfig(*position);
    }
    if (const auto vector = propsConfig.get("normal")) {
      plane.normal = parseVector3DDataFromConfig(*vector);
    }
  } else if (object.type == ObjectType::CYLINDER) {
    auto &cylinder = std::get<CylinderConfig>(object.props);
    if (const auto position = propsConfig.get("base_center")) {
      cylinder.baseCenter = parsePoint3DDataFromConfig(*position);
    }
    if (const auto radiusOpt = propsConfig.get("base_radius")) {
      cylinder.baseRadius = radiusOpt->asFloat(cylinder.baseRadius);
    }
    if (const auto position = propsConfig.get("top_center")) {
      cylinder.topCenter = parsePoint3DDataFromConfig(*position);
    }
  }
  const auto *textureConfig = propsConfig.get("texture");
  if (const auto *materialConfig = propsConfig.get("material")) {
    const auto *type = materialConfig->get("type");
    if (type) {
      object.material = materialByType(type->asString());
    }
    if (const auto diffuseConfig = materialConfig->get("kd")) {
      object.material.kd = parseColorDataFromConfig(*diffuseConfig);
    }
    if (const auto specularConfig = materialConfig->get("ks")) {
      object.material.ks = parseColorDataFromConfig(*specularConfig);
    }
    if (const auto ambientConfig = materialConfig->get("ka")) {
      object.material.ka = parseColorDataFromConfig(*ambientConfig);
    }
    if (const auto alphaConfig = materialConfig->get("alpha")) {
      object.material.alpha = alphaConfig->asFloat();
    }
    if (const auto metallicConfig = materialConfig->get("metallic")) {
      object.material.metallic =
          std::clamp(metallicConfig->asFloat(), 0.0F, 1.0F);
    } else if (!type && !textureConfig) {
      // Preserve the metallic default of older, untyped materials.
      if (const auto *legacyTexture = materialConfig->get("texture")) {
        const auto *textureType = legacyTexture->get("type");
        if (textureType && textureType->asString() == "metal") {
          object.material.metallic = 1.0F;
        }
      }
    }
    if (const auto roughnessConfig = materialConfig->get("roughness")) {
      object.material.roughness = std::clamp(
          roughnessConfig->asFloat(object.material.roughness), 0.04F, 1.0F);
    }
    if (const auto *glazeRoughness = materialConfig->get("glaze_roughness");
        object.material.glaze && glazeRoughness) {
      auto &roughness = object.material.glaze->roughness;
      roughness = std::clamp(glazeRoughness->asFloat(roughness), 0.04F, 1.0F);
    }
    if (!textureConfig) {
      textureConfig = materialConfig->get("texture");
    }
  }
  if (textureConfig) {
    object.material.texture =
        parseTextureFromConfig(*textureConfig, baseDirectory);
  }
}
} // namespace temprenderer::core::config
