#pragma once

#include "Math.h"
#include "Ray.h"

namespace rt {

class BoundingBox {
public:
    BoundingBox() = default;
    BoundingBox(const glm::dvec3& mn, const glm::dvec3& mx) : min_(mn), max_(mx), empty_(false) {}

    void setMin(const glm::dvec3& v) { min_ = v; empty_ = false; }
    void setMax(const glm::dvec3& v) { max_ = v; empty_ = false; }
    const glm::dvec3& getMin() const { return min_; }
    const glm::dvec3& getMax() const { return max_; }
    bool empty() const { return empty_; }

    void expand(const glm::dvec3& p);
    bool intersect(const Ray& r, double& tmin, double& tmax) const;

private:
    glm::dvec3 min_{0.0};
    glm::dvec3 max_{0.0};
    bool empty_ = true;
};

}
