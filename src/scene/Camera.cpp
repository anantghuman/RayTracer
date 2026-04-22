#include "Camera.h"

#include <cmath>

namespace rt {

Camera::Camera() { recompute(); }

void Camera::setEye(const glm::dvec3& eye) {
    eye_ = eye;
}

void Camera::setLook(const glm::dvec3& viewDir, const glm::dvec3& upDir) {
    viewIn_ = viewDir;
    upIn_ = upDir;
    recompute();
}

void Camera::setFOV(double fovDegrees) {
    fov_ = fovDegrees;
    recompute();
}

void Camera::setAspectRatio(double ratio) {
    aspect_ = ratio;
    recompute();
}

void Camera::recompute() {
    look_ = glm::normalize(viewIn_);
    glm::dvec3 right = glm::normalize(glm::cross(look_, upIn_));
    glm::dvec3 up    = glm::normalize(glm::cross(right, look_));

    double halfFovRad = fov_ * 0.5 * 3.14159265358979323846 / 180.0;
    halfH_ = std::tan(halfFovRad);
    halfW_ = halfH_ * aspect_;

    u_ = right * halfW_;
    v_ = up    * halfH_;
}

Ray Camera::generateRay(double u, double v) const {
    double sx = 2.0 * u - 1.0;
    double sy = 2.0 * v - 1.0;
    glm::dvec3 dir = glm::normalize(look_ + sx * u_ + sy * v_);
    return Ray(eye_, dir);
}

}
