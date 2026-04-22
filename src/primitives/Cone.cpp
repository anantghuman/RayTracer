#include "Cone.h"

#include <algorithm>
#include <cmath>

namespace rt {

Cone::Cone(double height, double bottomRadius, double topRadius, bool capped)
    : height_(height), bRadius_(std::fabs(bottomRadius)),
      tRadius_(std::fabs(topRadius)), capped_(capped)
{
    if (bRadius_ < 0.0001) bRadius_ = 0.0001;
    if (tRadius_ < 0.0001) tRadius_ = 0.0001;

    beta_ = (tRadius_ - bRadius_) / height_;
    if (std::fabs(beta_) < 0.001) beta_ = 0.001;

    gamma_ = (beta_ < 0.0) ? (tRadius_ / beta_) : (bRadius_ / beta_);
    if (gamma_ < 0.0) gamma_ = gamma_ - height_;

    betaSq_ = beta_ * beta_;
}

bool Cone::isGoodRoot(const glm::dvec3& p) const {
    return !(p.z < 0.0 || p.z > height_);
}

bool Cone::intersectLocal(const Ray& r, Isect& i) const {
    glm::dvec3 R0 = r.origin;
    glm::dvec3 Rd = r.dir;
    double pz = R0.z;
    double dz = Rd.z;

    double a = Rd.x * Rd.x + Rd.y * Rd.y - betaSq_ * Rd.z * Rd.z;
    if (a == 0.0) return false;

    double b = 2.0 * (R0.x * Rd.x + R0.y * Rd.y - betaSq_ * ((R0.z + gamma_) * Rd.z));
    double c = -betaSq_ * (gamma_ + R0.z) * (gamma_ + R0.z) + R0.x * R0.x + R0.y * R0.y;

    double disc = b * b - 4.0 * a * c;
    if (disc <= 0.0) return false;
    disc = std::sqrt(disc);

    double nearRoot = (-b + disc) / (2.0 * a);
    double farRoot  = (-b - disc) / (2.0 * a);

    double theRoot = RAY_EPSILON;
    glm::dvec3 normal(0.0);

    bool nearGood = isGoodRoot(r.at(nearRoot));
    if (nearGood && nearRoot > theRoot) {
        theRoot = nearRoot;
        glm::dvec3 p = r.at(theRoot);
        normal = glm::dvec3(p.x, p.y, -2.0 * betaSq_ * (p.z + gamma_));
    }
    bool farGood = isGoodRoot(r.at(farRoot));
    if (farGood && ((nearGood && farRoot < theRoot) || farRoot > RAY_EPSILON)) {
        theRoot = farRoot;
        glm::dvec3 p = r.at(theRoot);
        normal = glm::dvec3(p.x, p.y, -2.0 * betaSq_ * (p.z + gamma_));
    }

    if (!capped_ && glm::dot(normal, r.dir) > 0.0) normal = -normal;

    if (capped_) {
        double t1 = (dz == 0.0) ? -1.0 : (-pz) / dz;
        double t2 = (dz == 0.0) ? -1.0 : (height_ - pz) / dz;
        glm::dvec3 p1 = r.at(t1);
        if (p1.x * p1.x + p1.y * p1.y <= bRadius_ * bRadius_ && t1 > RAY_EPSILON && t1 < theRoot) {
            theRoot = t1;
            normal = (dz > 0.0) ? glm::dvec3(0, 0, -1) : glm::dvec3(0, 0, 1);
        }
        glm::dvec3 p2 = r.at(t2);
        if (p2.x * p2.x + p2.y * p2.y <= tRadius_ * tRadius_ && t2 > RAY_EPSILON && t2 < theRoot) {
            theRoot = t2;
            normal = (dz > 0.0) ? glm::dvec3(0, 0, 1) : glm::dvec3(0, 0, -1);
        }
    }

    if (theRoot <= RAY_EPSILON) return false;
    if (glm::length(normal) < 1e-20) return false;

    i.t = theRoot;
    i.N = glm::normalize(normal);
    return true;
}

BoundingBox Cone::localBounds() const {
    double rMax = std::max(bRadius_, tRadius_);
    double zMin = (height_ < 0.0) ? height_ : 0.0;
    double zMax = (height_ < 0.0) ? 0.0 : height_;
    return BoundingBox(glm::dvec3(-rMax, -rMax, zMin), glm::dvec3(rMax, rMax, zMax));
}

}
