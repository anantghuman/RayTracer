#include "BoundingBox.h"

#include <algorithm>
#include <limits>

namespace rt {

void BoundingBox::expand(const glm::dvec3& p) {
    if (empty_) {
        min_ = max_ = p;
        empty_ = false;
    } else {
        min_ = glm::min(min_, p);
        max_ = glm::max(max_, p);
    }
}

bool BoundingBox::intersect(const Ray& r, double& tmin, double& tmax) const {
    if (empty_) return false;

    double tNear = -std::numeric_limits<double>::infinity();
    double tFar  =  std::numeric_limits<double>::infinity();

    for (int i = 0; i < 3; ++i) {
        double d = r.dir[i];
        double o = r.origin[i];
        if (std::abs(d) < 1e-20) {
            if (o < min_[i] || o > max_[i]) return false;
        } else {
            double t1 = (min_[i] - o) / d;
            double t2 = (max_[i] - o) / d;
            if (t1 > t2) std::swap(t1, t2);
            tNear = std::max(tNear, t1);
            tFar  = std::min(tFar,  t2);
            if (tNear > tFar) return false;
            if (tFar < 0.0) return false;
        }
    }
    tmin = tNear;
    tmax = tFar;
    return true;
}

}
