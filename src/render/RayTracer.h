#pragma once

#include "../core/Ray.h"
#include "../core/Sampler.h"
#include "../scene/Scene.h"
#include "Image.h"
#include "RenderSettings.h"

namespace rt {

class RayTracer {
public:
    explicit RayTracer(Scene& s) : scene_(s) {}

    void render(Image& out, const RenderSettings& cfg);
    glm::dvec3 trace(const Ray& r, int depth, Rng& rng) const;

private:
    glm::dvec3 shade(const Ray& r, const Isect& i, int depth, Rng& rng) const;
    glm::dvec3 visibility(const glm::dvec3& p, const glm::dvec3& toLight,
                          double lightDist) const;

    Scene& scene_;
    RenderSettings cfg_{};
};

}
