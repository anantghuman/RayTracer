#pragma once

#include "../scene/Geometry.h"

namespace rt {

class Sphere : public Geometry {
public:
    bool intersectLocal(const Ray& r, Isect& i) const override;
    BoundingBox localBounds() const override;
};

}
