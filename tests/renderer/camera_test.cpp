#include "../../include/temprenderer/renderer/Camera.hpp"

#include <doctest/doctest.h>

#include <cmath>

TEST_SUITE("camera") {
  TEST_CASE("perspective camera keeps center ray along look-at direction") {
    temprenderer::renderer::Camera camera{
        "perspective", {0, 0, 0}, 2.0F, 100, 100, 2.0F, 2.0F,
        temprenderer::renderer::ProjectionType::PERSPECTIVE,
        {0, 0, -10}, {0, 1, 0}};

    const auto ray = camera.generateRay(50, 50);
    CHECK(ray.getOrigin().x == doctest::Approx(0.0F));
    CHECK(ray.getOrigin().y == doctest::Approx(0.0F));
    CHECK(ray.getOrigin().z == doctest::Approx(0.0F));
    CHECK(ray.getDirection().z < 0.0F);
  }

  TEST_CASE("zoom changes the perspective field of view") {
    temprenderer::renderer::Camera camera{
        "zoom", {0, 0, 0}, 1.0F, 100, 100, 2.0F, 2.0F};
    const auto narrowAngle = camera.generateRay(100, 50).getDirection();

    camera.zoomIn(2.0F);
    const auto widerAngle = camera.generateRay(100, 50).getDirection();

    CHECK(camera.getFocalLength() == doctest::Approx(2.0F));
    CHECK(std::abs(narrowAngle.x) > std::abs(widerAngle.x));

    camera.zoomOut(2.0F);
    CHECK(camera.getFocalLength() == doctest::Approx(1.0F));
  }

  TEST_CASE("orthographic rays share a direction but use pixel origins") {
    temprenderer::renderer::Camera camera{
        "orthographic", {0, 0, 0}, 1.0F, 20, 20, 2.0F, 2.0F,
        temprenderer::renderer::ProjectionType::ORTHOGRAPHIC,
        {0, 0, -1}, {0, 1, 0}};

    const auto left = camera.generateRay(0, 10);
    const auto right = camera.generateRay(19, 10);

    CHECK(left.getDirection().x == doctest::Approx(right.getDirection().x));
    CHECK(left.getDirection().y == doctest::Approx(right.getDirection().y));
    CHECK(left.getDirection().z == doctest::Approx(right.getDirection().z));
    CHECK(left.getOrigin().x != right.getOrigin().x);
  }

  TEST_CASE("oblique rays share a tilted direction") {
    temprenderer::renderer::Camera camera{
        "oblique", {0, 0, 0}, 1.0F, 20, 20, 2.0F, 2.0F,
        temprenderer::renderer::ProjectionType::OBLIQUE,
        {0, 0, -1}, {0, 1, 0}, 0.5F, 0.25F};

    const auto top = camera.generateRay(10, 0);
    const auto bottom = camera.generateRay(10, 19);

    CHECK(top.getDirection().x == doctest::Approx(bottom.getDirection().x));
    CHECK(top.getDirection().y == doctest::Approx(bottom.getDirection().y));
    CHECK(top.getDirection().z == doctest::Approx(bottom.getDirection().z));
    CHECK(top.getOrigin().y != bottom.getOrigin().y);
  }
}
