#pragma once

#include "../scene/Geometry.h"

namespace rt {

class Cylinder : public Geometry {
public:
    void setCapped(bool c) { capped_ = c; }

    bool intersectLocal(const Ray& r, Isect& i) const override;
    BoundingBox localBounds() const override;

private:
    bool intersectBody(const Ray& r, Isect& i) const;
    bool intersectCaps(const Ray& r, Isect& i) const;

    bool capped_ = true;
};

}
