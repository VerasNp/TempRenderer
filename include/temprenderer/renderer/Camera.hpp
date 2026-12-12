#pragma once
#include "core/config/ApplicationConfig.hpp"
#include "core/config/CameraConfig.hpp"
#include "kwp/Point3.hpp"
#include "kwp/Vec3.hpp"
#include "temprenderer/core/math/Ray.hpp"

namespace temprenderer::renderer {
enum class ProjectionType { PERSPECTIVE, ORTHOGRAPHIC, OBLIQUE };

/**
 * @brief Represents the camera used to generate rays for rendering.
 */
class Camera {
public:
  Camera(std::string name, const kwp::Point3 &eye, float focalLength,
         std::uint16_t resolutionWidth, std::uint16_t resolutionHeight,
         float viewportWidth, float viewportHeight,
         ProjectionType projection = ProjectionType::PERSPECTIVE,
         const kwp::Point3 &lookAt = kwp::Point3{0, 0, -1},
         const kwp::Vec3 &up = kwp::Vec3{0, 1, 0},
         float obliqueHorizontal = 0.0F, float obliqueVertical = 0.0F);

  /**
   * @brief Generates a ray passing through a pixel.
   *
   * @param col Horizontal pixel coordinate.
   * @param row Vertical pixel coordinate.
   * @return The ray corresponding to the specified pixel
   */
  core::math::Ray generateRay(unsigned int col,
                              unsigned int row) const noexcept;

  /**
   * @brief Set new value to camera eye
   *
   * @param eye New Position
   */
  void setEye(const kwp::Point3 &eye);

  /**
   * @brief Set the point the camera is looking at
   *
   * @param lookAt New look-at point
   */
  void setLookAt(const kwp::Point3 &lookAt);

  /**
   * @brief Set the up direction for the camera
   *
   * @param up New up direction
   */
  void setUp(const kwp::Vec3 &up);

  /**
   * @brief Set the projection type for the camera
   *
   * @param projection New projection type
   */
  void setProjection(ProjectionType projection);

  /**
   * @brief Set the oblique projection angles
   *
   * @param horizontal New horizontal oblique angle
   * @param vertical New vertical oblique angle
   */
  void setOblique(float horizontal, float vertical);

  /**
   * @brief Set a new focal length
   *
   * @param focalLength New focal length
   */
  void setFocalLength(float focalLength);

  /**
   * @brief Zoom in the camera
   *
   * @param amount Zoom factor (default is 1.25)
   */
  void zoomIn(float amount = 1.25F);

  /**
   * @brief Zoom out the camera
   *
   * @param amount Zoom factor (default is 1.25)
   */
  void zoomOut(float amount = 1.25F);

  /**
   * @brief Get camera position
   *
   *
   * @return Camera Position
   */
  [[nodiscard]] kwp::Point3 getEye() const noexcept { return this->eye_; }
  [[nodiscard]] ProjectionType getProjection() const noexcept {
    return this->projection_;
  }
  [[nodiscard]] float getFocalLength() const noexcept {
    return this->focalLength_;
  }

private:
  void rebuildView() noexcept;

  std::string name_;
  kwp::Point3 eye_;
  kwp::Point3 lookAt_;
  kwp::Vec3 up_;
  kwp::Vec3 forward_;
  kwp::Vec3 right_;
  kwp::Vec3 cameraUp_;
  kwp::Vec3 obliqueDirection_;
  float viewPortPixelDx_;
  float viewPortPixelDy_;
  float viewportWidth_;
  float viewportHeight_;
  float focalLength_;
  float resolutionWidth_;
  float resolutionHeight_;
  float obliqueHorizontal_;
  float obliqueVertical_;
  ProjectionType projection_;
};
} // namespace temprenderer::renderer
