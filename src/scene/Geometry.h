#pragma once

#include "../core/BoundingBox.h"
#include "../core/Math.h"
#include "../core/Ray.h"

namespace rt {

class Material;

class Geometry {
public:
    Geometry() = default;
    virtual ~Geometry() = default;

    void setTransform(const glm::dmat4& m);
    const glm::dmat4& transform() const { return xform_; }

    void setMaterial(const Material* m) { material_ = m; }
    const Material* material() const { return material_; }

    bool intersect(const Ray& world, Isect& isect) const;
    BoundingBox worldBounds() const;

    virtual bool intersectLocal(const Ray& local, Isect& isect) const = 0;
    virtual BoundingBox localBounds() const = 0;

protected:
    glm::dmat4 xform_{1.0};
    glm::dmat4 xformInv_{1.0};
    glm::dmat3 normalXform_{1.0};
    const Material* material_ = nullptr;
};

}
