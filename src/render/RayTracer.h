#pragma once

#include "../core/Ray.h"
#include "../scene/Scene.h"
#include "Image.h"
#include "RenderSettings.h"

namespace rt {

class RayTracer {
public:
    explicit RayTracer(const Scene& s) : scene_(s) {}

    void render(Image& out, const RenderSettings& cfg) const;
    glm::dvec3 trace(const Ray& r, int depth) const;

private:
    glm::dvec3 shade(const Ray& r, const Isect& i, int depth) const;
    bool shadowed(const glm::dvec3& p, const glm::dvec3& toLight, double lightDist) const;

    const Scene& scene_;
};

}
