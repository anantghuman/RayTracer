#pragma once

#include "../core/Math.h"
#include "../core/Ray.h"
#include "../core/Sampler.h"

#include <limits>

namespace rt {

class Scene;

struct LightSample {
    glm::dvec3 direction;
    double distance;
    glm::dvec3 color;
};

class Light {
public:
    Light(glm::dvec3 color) : color_(color) {}
    virtual ~Light() = default;

    glm::dvec3 color() const { return color_; }

    virtual int numSamples() const = 0;
    virtual LightSample sample(const glm::dvec3& P, int idx, Rng& rng) const = 0;

protected:
    glm::dvec3 color_{1.0};
};

class DirectionalLight : public Light {
public:
    DirectionalLight(glm::dvec3 dir, glm::dvec3 color)
        : Light(color), dir_(glm::normalize(dir)) {}

    int numSamples() const override { return 1; }
    LightSample sample(const glm::dvec3&, int, Rng&) const override {
        return { -dir_, std::numeric_limits<double>::infinity(), color_ };
    }

private:
    glm::dvec3 dir_;
};

class PointLight : public Light {
public:
    PointLight(glm::dvec3 pos, glm::dvec3 color, double k0, double k1, double k2)
        : Light(color), pos_(pos), k0_(k0), k1_(k1), k2_(k2) {}

    int numSamples() const override { return 1; }
    LightSample sample(const glm::dvec3& P, int, Rng&) const override {
        glm::dvec3 d = pos_ - P;
        double dist = glm::length(d);
        glm::dvec3 dir = (dist > 0.0) ? d / dist : glm::dvec3(0.0, 1.0, 0.0);
        double a = k0_ + k1_ * dist + k2_ * dist * dist;
        double atten = (a <= 0.0) ? 1.0 : std::min(1.0, 1.0 / a);
        return { dir, dist, color_ * atten };
    }

private:
    glm::dvec3 pos_;
    double k0_, k1_, k2_;
};

class AreaLight : public Light {
public:
    AreaLight(glm::dvec3 center, glm::dvec3 uVec, glm::dvec3 vVec,
              glm::dvec3 color, int samples, double k0, double k1, double k2)
        : Light(color),
          center_(center), u_(uVec), v_(vVec),
          k0_(k0), k1_(k1), k2_(k2),
          gridN_(stratifiedGridFromCount(samples)) {
        glm::dvec3 n = glm::cross(u_, v_);
        double nl = glm::length(n);
        normal_ = (nl > 0.0) ? n / nl : glm::dvec3(0.0, -1.0, 0.0);
    }

    int numSamples() const override { return gridN_ * gridN_; }

    LightSample sample(const glm::dvec3& P, int idx, Rng& rng) const override {
        int i = idx % gridN_;
        int j = (idx / gridN_) % gridN_;
        double inv = 1.0 / double(gridN_);
        double s = ((double(i) + rng.uniform()) * inv) * 2.0 - 1.0;
        double t = ((double(j) + rng.uniform()) * inv) * 2.0 - 1.0;

        glm::dvec3 Q = center_ + s * u_ + t * v_;
        glm::dvec3 d = Q - P;
        double dist = glm::length(d);
        glm::dvec3 dir = (dist > 0.0) ? d / dist : normal_;

        double a = k0_ + k1_ * dist + k2_ * dist * dist;
        double atten = (a <= 0.0) ? 1.0 : std::min(1.0, 1.0 / a);

        double facing = glm::dot(normal_, -dir);
        if (facing <= 0.0) {
            return { dir, dist, glm::dvec3(0.0) };
        }

        return { dir, dist, color_ * atten };
    }

    const glm::dvec3& center() const { return center_; }
    const glm::dvec3& uVec()   const { return u_; }
    const glm::dvec3& vVec()   const { return v_; }
    int gridN() const { return gridN_; }

private:
    glm::dvec3 center_;
    glm::dvec3 u_;
    glm::dvec3 v_;
    glm::dvec3 normal_{0.0, -1.0, 0.0};
    double k0_, k1_, k2_;
    int gridN_;
};

}
