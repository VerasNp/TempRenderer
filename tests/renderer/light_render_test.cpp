#include "temprenderer/renderer/Camera.hpp"
#include "temprenderer/renderer/Light.hpp"
#include "temprenderer/renderer/PhongIntegrator.hpp"
#include "temprenderer/renderer/Plane.hpp"
#include "temprenderer/renderer/Sphere.hpp"
#include "temprenderer/scene/Scene.hpp"

#include <doctest/doctest.h>
#include <memory>

namespace {
using temprenderer::core::config::LightType;
using temprenderer::core::math::ColorF;
using temprenderer::core::math::Material;
using temprenderer::renderer::Camera;
using temprenderer::renderer::Light;
using temprenderer::renderer::PhongIntegrator;
using temprenderer::renderer::Plane;
using temprenderer::scene::Scene;
using temprenderer::scene::Sphere;

struct LightScene {
  Camera camera{"test", {0.0F, 0.0F, 0.0F}, 1.0F, 5, 1, 2.0F, 1.0F};
  Scene scene;

  LightScene() {
    Material white;
    white.kd = ColorF{1.0F, 1.0F, 1.0F};
    scene.addObject(std::make_shared<Plane>(
        kwp::Point3{0.0F, 0.0F, -5.0F}, kwp::Vec3{0.0F, 0.0F, 1.0F}, white));
  }

  void addLight(LightType type, kwp::Point3 position, kwp::Vec3 direction) {
    scene.addLight(std::make_shared<Light>("test", type, position,
                                           ColorF{1.0F, 1.0F, 1.0F}, 1.0F, 0.0F,
                                           0.0F, direction, 10.0F, 35.0F));
  }

  auto render(bool shadows = true) const {
    PhongIntegrator integrator{camera, 5, 1, {0, 0, 0}, shadows};
    return integrator.render(scene);
  }
};

TEST_CASE("spot fades between its inner and outer angles") {
  LightScene fixture;
  fixture.addLight(LightType::SPOT, {0.0F, 0.0F, 0.0F}, {0.0F, 0.0F, -3.0F});
  const auto image = fixture.render();
  CHECK(image.get(2, 0).r == 255);
  CHECK(image.get(1, 0).r < image.get(2, 0).r);
  CHECK(image.get(1, 0).r > 0);
  CHECK(image.get(0, 0).r == 0);
}

TEST_CASE("directional light illuminates a plane uniformly") {
  LightScene fixture;
  fixture.addLight(LightType::DIRECTIONAL, {80.0F, 0.0F, -80.0F},
                   {-1.0F, 0.0F, -1.0F});
  const auto image = fixture.render();
  CHECK(image.get(2, 0).r > 0);
  CHECK(image.get(0, 0).r == image.get(2, 0).r);
  CHECK(image.get(4, 0).r == image.get(2, 0).r);
}

TEST_CASE("shadow rays extend past a spot source only for directional light") {
  LightScene fixture;
  fixture.scene.addObject(std::make_shared<Sphere>(
      kwp::Point3{1.0F, 0.0F, -4.0F}, 0.25F, Material{}));

  SUBCASE("directional light is blocked") {
    fixture.addLight(LightType::DIRECTIONAL, {0.5F, 0.0F, -4.5F},
                     {-1.0F, 0.0F, -1.0F});
    CHECK(fixture.render().get(2, 0).r == 0);
    CHECK(fixture.render(false).get(2, 0).r > 0);
  }
  SUBCASE("spot light is visible before the blocker") {
    fixture.addLight(LightType::SPOT, {0.5F, 0.0F, -4.5F},
                     {-1.0F, 0.0F, -1.0F});
    CHECK(fixture.render().get(2, 0).r > 0);
  }
}
} // namespace
