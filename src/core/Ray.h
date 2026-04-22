#pragma once

#include "Math.h"

#include <limits>

namespace rt {

class Geometry;
class Material;

struct Ray {
    glm::dvec3 origin{0.0};
    glm::dvec3 dir{0.0, 0.0, -1.0};

    Ray() = default;
    Ray(const glm::dvec3& o, const glm::dvec3& d) : origin(o), dir(d) {}

    glm::dvec3 at(double t) const { return origin + t * dir; }
};

struct Isect {
    double t = std::numeric_limits<double>::infinity();
    const Geometry* obj = nullptr;
    const Material* mat = nullptr;
    glm::dvec3 N{0.0};
    glm::dvec2 uv{0.0};
    glm::dvec3 bary{0.0};
    glm::dvec3 diffuseOverride{0.0};
    bool hasDiffuseOverride = false;
};

}
