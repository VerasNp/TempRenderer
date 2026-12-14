#include "temprenderer/renderer/Camera.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace temprenderer::renderer {
Camera::Camera(std::string name, const kwp::Point3 &eye, float focalLength,
               std::uint16_t resolutionWidth, std::uint16_t resolutionHeight,
               float viewportWidth, float viewportHeight,
               ProjectionType projection, const kwp::Point3 &lookAt,
               const kwp::Vec3 &up, float obliqueHorizontal,
               float obliqueVertical, float nearPlane, float farPlane,
               float roll)
    : name_(std::move(name)), eye_(eye), lookAt_(lookAt), up_(up),
      viewPortPixelDx_(viewportWidth / resolutionWidth),
      viewPortPixelDy_(viewportHeight / resolutionHeight),
      viewportWidth_(viewportWidth), viewportHeight_(viewportHeight),
      focalLength_(std::max(focalLength, 0.001F)),
      resolutionWidth_(resolutionWidth), resolutionHeight_(resolutionHeight),
      obliqueHorizontal_(obliqueHorizontal),
      obliqueVertical_(obliqueVertical),
      nearPlane_(std::max(nearPlane, 0.001F)), farPlane_(farPlane),
      roll_(roll), projection_(projection) {
  rebuildView();
}

void Camera::rebuildView() noexcept {
  kwp::Vec3 forward = (this->lookAt_ - this->eye_).normalize();
  if (std::isfinite(forward.x) == false) {
    forward = kwp::Vec3{0, 0, -1};
  }

  kwp::Vec3 right = kwp::cross(forward, this->up_).normalize();
  if (std::isfinite(right.x) == false) {
    right = kwp::Vec3{1, 0, 0};
  }
  kwp::Vec3 cameraUp = kwp::cross(right, forward).normalize();

  // Apply roll by rotating the right/up camera basis.
  if (this->roll_ != 0.0F) {
    const float radians = this->roll_ * 3.14159265358979323846F / 180.0F;
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    const kwp::Vec3 rolledRight = right * cosine + cameraUp * sine;
    const kwp::Vec3 rolledUp = cameraUp * cosine - right * sine;
    right = rolledRight.normalize();
    cameraUp = rolledUp.normalize();
  }

  this->forward_ = forward;
  this->right_ = right;
  this->cameraUp_ = cameraUp;
  this->obliqueDirection_ =
      (forward + right * this->obliqueHorizontal_ +
       cameraUp * this->obliqueVertical_)
          .normalize();
}

void Camera::setEye(const kwp::Point3 &eye) {
  this->eye_ = eye;
  rebuildView();
}

void Camera::setLookAt(const kwp::Point3 &lookAt) {
  this->lookAt_ = lookAt;
  rebuildView();
}

void Camera::setUp(const kwp::Vec3 &up) {
  this->up_ = up.normalize();
  rebuildView();
}

void Camera::setProjection(ProjectionType projection) {
  this->projection_ = projection;
}

void Camera::setOblique(float horizontal, float vertical) {
  this->obliqueHorizontal_ = horizontal;
  this->obliqueVertical_ = vertical;
  rebuildView();
}

void Camera::setFocalLength(float focalLength) {
  this->focalLength_ = std::max(focalLength, 0.001F);
}

void Camera::setRoll(float roll) {
  this->roll_ = roll;
  rebuildView();
}

void Camera::zoomIn(float amount) {
  setFocalLength(this->focalLength_ * std::max(amount, 1.001F));
}

void Camera::zoomOut(float amount) {
  setFocalLength(this->focalLength_ / std::max(amount, 1.001F));
}

core::math::Ray Camera::generateRay(unsigned int col,
                                    unsigned int row) const noexcept {
  const kwp::Scalar pixelX =
      -(this->viewportWidth_ / 2.0F) +
      (this->viewPortPixelDx_ * (static_cast<kwp::Scalar>(col) + 0.5F));
  const kwp::Scalar pixelY =
      (this->viewportHeight_ / 2.0F) -
      (this->viewPortPixelDy_ * (static_cast<kwp::Scalar>(row) + 0.5F));

  if (this->projection_ == ProjectionType::PERSPECTIVE) {
    const kwp::Point3 target =
        this->eye_ + this->forward_ * this->focalLength_ +
        this->right_ * pixelX + this->cameraUp_ * pixelY;
    return core::math::Ray(this->eye_, (target - this->eye_).normalize());
  }

  const kwp::Point3 origin =
      this->eye_ + this->right_ * pixelX + this->cameraUp_ * pixelY;
  if (this->projection_ == ProjectionType::OBLIQUE) {
    return core::math::Ray(origin, this->obliqueDirection_);
  }
  return core::math::Ray(origin, this->forward_);
}

} // namespace temprenderer::renderer
