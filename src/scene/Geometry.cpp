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

    // Convert local t back to world t. local.dir was normalized from world dir
    // scaled by `scale`, so world_t = local_t / scale.
    double worldT = localI.t / scale;
    if (worldT <= RAY_EPSILON) return false;

    isect = localI;
    isect.t = worldT;
    isect.N = glm::normalize(normalXform_ * localI.N);
    if (!isect.mat) isect.mat = material_;
    if (!isect.obj) isect.obj = this;
    return true;
}

BoundingBox Geometry::worldBounds() const {
    BoundingBox lb = localBounds();
    if (lb.empty()) return lb;
    BoundingBox wb;
    const glm::dvec3& mn = lb.getMin();
    const glm::dvec3& mx = lb.getMax();
    for (int i = 0; i < 8; ++i) {
        glm::dvec3 corner(
            (i & 1) ? mx.x : mn.x,
            (i & 2) ? mx.y : mn.y,
            (i & 4) ? mx.z : mn.z);
        glm::dvec3 w = glm::dvec3(xform_ * glm::dvec4(corner, 1.0));
        wb.expand(w);
    }
    return wb;
}

}
