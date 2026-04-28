#include "Geometry.h"

namespace rt {

void Geometry::setTransform(const glm::dmat4& m) {
    xform_ = m;
    xformInv_ = glm::inverse(m);
    normalXform_ = glm::transpose(glm::dmat3(xformInv_));
}

bool Geometry::intersect(const Ray& world, Isect& isect) const {
    Ray local;
    local.origin = glm::dvec3(xformInv_ * glm::dvec4(world.origin, 1.0));
    local.dir    = glm::dvec3(xformInv_ * glm::dvec4(world.dir,    0.0));
    double scale = glm::length(local.dir);
    if (scale < 1e-30) return false;
    local.dir /= scale;

    Isect localI;
    if (!intersectLocal(local, localI)) return false;

    double worldT = localI.t / scale;
    if (worldT <= RAY_EPSILON) return false;

    isect = localI;
    isect.t = worldT;
    isect.N = glm::normalize(normalXform_ * localI.N);
    if (!isect.mat) isect.mat = material_;
    if (!isect.obj) isect.obj = this;
    return true;
}

}
