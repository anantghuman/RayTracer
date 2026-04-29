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

    u_hat_ = right;
    v_hat_ = up;
    u_ = right * halfW_;
    v_ = up    * halfH_;
}

// Sample a point on the unit disk using polar coordinates.
static std::pair<double,double> sampleUnitDisk(Rng& rng) {
    double r   = std::sqrt(rng.uniform());
    double theta = 2.0 * 3.14159265358979323846 * rng.uniform();
    return { r * std::cos(theta), r * std::sin(theta) };
}

Ray Camera::generateRay(double u, double v, Rng& rng) const {
    double sx = 2.0 * u - 1.0;
    double sy = 2.0 * v - 1.0;
    glm::dvec3 dir = glm::normalize(look_ + sx * u_ + sy * v_);

    if (aperture_ <= 0.0) return Ray(eye_, dir);

    glm::dvec3 focusP = eye_ + focalDist_ * dir;
    auto [dx, dy] = sampleUnitDisk(rng);
    glm::dvec3 origin = eye_ + aperture_ * (dx * u_hat_ + dy * v_hat_);
    return Ray(origin, glm::normalize(focusP - origin));
}

}
