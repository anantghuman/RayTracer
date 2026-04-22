#include "Square.h"

namespace rt {

bool Square::intersectLocal(const Ray& r, Isect& i) const {
    const glm::dvec3& p = r.origin;
    const glm::dvec3& d = r.dir;

    if (d[2] == 0.0) return false;

    double t = -p[2] / d[2];
    if (t <= RAY_EPSILON) return false;

    glm::dvec3 P = r.at(t);
    if (P[0] < -0.5 || P[0] > 0.5) return false;
    if (P[1] < -0.5 || P[1] > 0.5) return false;

    i.t = t;
    i.N = (d[2] > 0.0) ? glm::dvec3(0.0, 0.0, -1.0) : glm::dvec3(0.0, 0.0, 1.0);
    i.uv = glm::dvec2(P[0] + 0.5, P[1] + 0.5);
    return true;
}

BoundingBox Square::localBounds() const {
    return BoundingBox(glm::dvec3(-0.5, -0.5, -RAY_EPSILON),
                       glm::dvec3(0.5, 0.5, RAY_EPSILON));
}

}
