#include "RayTracer.h"

#include "../scene/Light.h"
#include "../scene/Material.h"

#include <algorithm>
#include <cmath>

namespace rt {

void RayTracer::render(Image& out, const RenderSettings& cfg) const {
    out.resize(cfg.width, cfg.height);

    const Camera& cam = scene_.camera();

    for (int y = 0; y < cfg.height; ++y) {
        double v = (cfg.height == 1) ? 0.5 : (double(y) + 0.5) / double(cfg.height);
        for (int x = 0; x < cfg.width; ++x) {
            double u = (cfg.width == 1) ? 0.5 : (double(x) + 0.5) / double(cfg.width);
            Ray r = cam.generateRay(u, v);
            glm::dvec3 c = trace(r, cfg.maxDepth);
            out.at(x, cfg.height - 1 - y) = c;
        }
    }
}

glm::dvec3 RayTracer::trace(const Ray& r, int depth) const {
    Isect i;
    if (!scene_.intersect(r, i)) return glm::dvec3(0.0);
    return shade(r, i, depth);
}

bool RayTracer::shadowed(const glm::dvec3& p, const glm::dvec3& toLight, double lightDist) const {
    Ray s(p + toLight * RAY_EPSILON, toLight);
    Isect hit;
    if (!scene_.intersect(s, hit)) return false;
    return hit.t < lightDist - RAY_EPSILON;
}

glm::dvec3 RayTracer::shade(const Ray& r, const Isect& i, int depth) const {
    if (!i.mat) return glm::dvec3(0.0);
    const Material& m = *i.mat;

    glm::dvec3 P = r.at(i.t);
    glm::dvec3 N = i.N;
    // Face the normal toward the viewer for two-sided shading.
    if (glm::dot(N, r.dir) > 0.0) N = -N;
    glm::dvec3 V = -r.dir;

    glm::dvec3 kd = i.hasDiffuseOverride ? i.diffuseOverride : m.diffuse(i);
    glm::dvec3 color = m.emissive(i) + m.ambient(i) * scene_.ambient();

    for (const auto& light : scene_.lights()) {
        glm::dvec3 L = light->directionFrom(P);
        double d = light->distanceTo(P);
        if (shadowed(P, L, d)) continue;

        double atten = light->attenuation(P);
        glm::dvec3 Lc = light->color() * atten;

        double nDotL = std::max(0.0, glm::dot(N, L));
        color += kd * nDotL * Lc;

        glm::dvec3 R = glm::reflect(-L, N);
        double rDotV = std::max(0.0, glm::dot(R, V));
        if (rDotV > 0.0) {
            color += m.specular(i) * std::pow(rDotV, m.shininess()) * Lc;
        }
    }

    glm::dvec3 kr = m.reflective(i);
    if (depth > 0 && (kr.x + kr.y + kr.z) > 0.0) {
        glm::dvec3 Rdir = glm::normalize(glm::reflect(r.dir, N));
        Ray refl(P + Rdir * RAY_EPSILON, Rdir);
        color += kr * trace(refl, depth - 1);
    }

    return color;
}

}
