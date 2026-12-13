#include "temprenderer/core/config/ProjectConfig.hpp"
#include "temprenderer/renderer/Sphere.hpp"
#include "temprenderer/scene/SceneComposer.hpp"

#include <doctest/doctest.h>
#include <memory>

namespace {
using temprenderer::core::config::ObjectType;
using temprenderer::core::config::ProjectConfig;
using temprenderer::core::config::RenderConfig;
using temprenderer::scene::Scene;
using temprenderer::scene::SceneComposer;
using temprenderer::scene::Sphere;

TEST_CASE("picking returns the nearest object even if the far object is last") {
  Scene scene;
  const auto makeSphere = [](float z) {
    return std::make_shared<Sphere>(kwp::Point3{0, 0, z}, 1.0F,
                                    temprenderer::core::math::Material{});
  };
  scene.addObject(makeSphere(-3.0F), "frente", ObjectType::SPHERE);
  scene.addObject(makeSphere(-6.0F), "fundo", ObjectType::SPHERE);

  const auto *hit = scene.pick({{0, 0, 0}, {0, 0, -1}});
  REQUIRE(hit);
  CHECK(hit->name == "frente");
  CHECK(hit->type == ObjectType::SPHERE);
  CHECK(scene.pick({{0, 0, 0}, {0, 1, 0}}) == nullptr);
}

TEST_CASE("picking uses the names and types configured in both projects") {
  RenderConfig render;
  render.resolutionWidth = 640;
  render.resolutionHeight = 360;

  SUBCASE("default project sphere and rear plane") {
    const auto project = ProjectConfig::loadFromFile("tarefa03.json");
    auto scene = SceneComposer::compose(project.scene, render);
    const auto camera = scene.getCamera();
    const auto *hit = scene.pick(camera->generateRay(320, 180));
    REQUIRE(hit);
    REQUIRE_FALSE(project.scene.objects.empty());
    CHECK(hit->name == project.scene.objects.front().name);
    CHECK_FALSE(hit->name.empty());
    CHECK(hit->type == ObjectType::SPHERE);
    const auto *rear = scene.pick(camera->generateRay(0, 0));
    REQUIRE(rear);
    CHECK(rear->name == "plano fundo");
    CHECK(rear->type == ObjectType::PLANE);
  }

  SUBCASE("sanctuary blade and pedestal") {
    const auto project =
        ProjectConfig::loadFromFile("santuario_da_clareira.json");
    auto scene = SceneComposer::compose(project.scene, render);
    const auto camera = scene.getCamera();
    const auto *blade = scene.pick(camera->generateRay(347, 188));
    REQUIRE(blade);
    CHECK(blade->name == "lâmina_provisoria");
    CHECK(blade->type == ObjectType::CYLINDER);
    const auto *pedestal = scene.pick(camera->generateRay(345, 232));
    REQUIRE(pedestal);
    CHECK(pedestal->name == "bloco_da_reliquia");
    CHECK(pedestal->type == ObjectType::CYLINDER);
  }
}
} // namespace
