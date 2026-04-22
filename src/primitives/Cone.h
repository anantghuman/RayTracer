#pragma once

#include "../scene/Geometry.h"

namespace rt {

class Cone : public Geometry {
public:
    Cone(double height, double bottomRadius, double topRadius, bool capped);

    bool intersectLocal(const Ray& r, Isect& i) const override;
    BoundingBox localBounds() const override;

private:
    bool isGoodRoot(const glm::dvec3& p) const;

    double height_;
    double bRadius_;
    double tRadius_;
    bool capped_;
    double beta_;
    double betaSq_;
    double gamma_;
};

}
