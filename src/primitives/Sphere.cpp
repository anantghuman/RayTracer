#include "Sphere.h"

#include <cmath>

namespace rt {

bool Sphere::intersectLocal(const Ray& r, Isect& i) const {
    glm::dvec3 v = -r.origin;
    double b = glm::dot(v, r.dir);
    double disc = b * b - glm::dot(v, v) + 1.0;
    if (disc < 0.0) return false;

    disc = std::sqrt(disc);
    double t2 = b + disc;
    if (t2 <= RAY_EPSILON) return false;

    double t1 = b - disc;
    double t = (t1 > RAY_EPSILON) ? t1 : t2;

    i.t = t;
    i.N = glm::normalize(r.at(t));
    return true;
}

BoundingBox Sphere::localBounds() const {
    return BoundingBox(glm::dvec3(-1.0), glm::dvec3(1.0));
}

}
