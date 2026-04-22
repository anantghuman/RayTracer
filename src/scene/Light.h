#pragma once

#include "../core/Math.h"
#include "../core/Ray.h"

namespace rt {

class Scene;

class Light {
public:
    Light(glm::dvec3 color) : color_(color) {}
    virtual ~Light() = default;

    virtual glm::dvec3 color() const { return color_; }
    virtual glm::dvec3 directionFrom(const glm::dvec3& p) const = 0;
    virtual double distanceTo(const glm::dvec3& p) const = 0;
    virtual double attenuation(const glm::dvec3& p) const = 0;

protected:
    glm::dvec3 color_{1.0};
};

class DirectionalLight : public Light {
public:
    DirectionalLight(glm::dvec3 dir, glm::dvec3 color)
        : Light(color), dir_(glm::normalize(dir)) {}

    glm::dvec3 directionFrom(const glm::dvec3&) const override { return -dir_; }
    double distanceTo(const glm::dvec3&) const override { return std::numeric_limits<double>::infinity(); }
    double attenuation(const glm::dvec3&) const override { return 1.0; }

private:
    glm::dvec3 dir_;
};

class PointLight : public Light {
public:
    PointLight(glm::dvec3 pos, glm::dvec3 color, double k0, double k1, double k2)
        : Light(color), pos_(pos), k0_(k0), k1_(k1), k2_(k2) {}

    glm::dvec3 directionFrom(const glm::dvec3& p) const override {
        return glm::normalize(pos_ - p);
    }
    double distanceTo(const glm::dvec3& p) const override {
        return glm::length(pos_ - p);
    }
    double attenuation(const glm::dvec3& p) const override {
        double d = distanceTo(p);
        double a = k0_ + k1_ * d + k2_ * d * d;
        if (a <= 0.0) return 1.0;
        return std::min(1.0, 1.0 / a);
    }

private:
    glm::dvec3 pos_;
    double k0_, k1_, k2_;
};

}
