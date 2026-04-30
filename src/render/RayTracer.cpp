#include "RayTracer.h"

#include "../scene/Light.h"
#include "../scene/Material.h"

#include <algorithm>
#include <cmath>

namespace rt {

namespace {

glm::dvec3 perturbInCone(const glm::dvec3& dir, double halfAngle, Rng& rng) {
    if (halfAngle <= 0.0) return dir;

    double u1 = rng.uniform();
    double u2 = rng.uniform();
    double cosTheta = 1.0 - u1 * (1.0 - std::cos(halfAngle));
    double sinTheta = std::sqrt(std::max(0.0, 1.0 - cosTheta * cosTheta));
    double phi = 2.0 * M_PI * u2;

    glm::dvec3 w = dir;
    glm::dvec3 a = (std::abs(w.x) > 0.9) ? glm::dvec3(0, 1, 0) : glm::dvec3(1, 0, 0);
    glm::dvec3 v = glm::normalize(glm::cross(w, a));
    glm::dvec3 u = glm::cross(w, v);

    return glm::normalize(u * (std::cos(phi) * sinTheta)
                       + v * (std::sin(phi) * sinTheta)
                       + w * cosTheta);
}

} // namespace

void RayTracer::render(Image& out, const RenderSettings& cfg) {
    cfg_ = cfg;
    out.resize(cfg.width, cfg.height);

    Camera cam = scene_.camera();
    cam.setAperture(cfg.aperture);
    cam.setFocalDist(cfg.focalDist);

    int spp = std::max(1, cfg.samplesPerPixel);

    for (int y = 0; y < cfg.height; ++y) {
        for (int x = 0; x < cfg.width; ++x) {
            Rng rng(static_cast<uint64_t>(y) * 0x9E3779B97F4A7C15ull
                  ^ (static_cast<uint64_t>(x) + 0xDEADBEEFCAFEBABEull));

            glm::dvec3 accum(0.0);
            for (int s = 0; s < spp; ++s) {
                double u = (cfg.width  == 1) ? 0.5 : (double(x) + rng.uniform()) / double(cfg.width);
                double v = (cfg.height == 1) ? 0.5 : (double(y) + rng.uniform()) / double(cfg.height);
                Ray r = cam.generateRay(u, v, rng);
                accum += trace(r, cfg.maxDepth, rng);
            }
            out.at(x, cfg.height - 1 - y) = accum / double(spp);
        }
    }
}

glm::dvec3 RayTracer::trace(const Ray& r, int depth, Rng& rng) const {
    Isect i;
    if (!scene_.intersect(r, i)) return glm::dvec3(0.0);
    return shade(r, i, depth, rng);
}

glm::dvec3 RayTracer::visibility(const glm::dvec3& p, const glm::dvec3& toLight, double lightDist) const {
    Ray s(p + toLight * RAY_EPSILON, toLight);
    Isect hit;
    if (!scene_.intersect(s, hit)) return glm::dvec3(1.0);
    if (hit.t >= lightDist - RAY_EPSILON) return glm::dvec3(1.0);
    if (hit.mat) {
        glm::dvec3 kt = hit.mat->transmissive(hit);
        if (kt.x + kt.y + kt.z > 0.0) return kt;
    }
    return glm::dvec3(0.0);
}

glm::dvec3 RayTracer::shade(const Ray& r, const Isect& i, int depth, Rng& rng) const {
    if (!i.mat) return glm::dvec3(0.0);
    const Material& m = *i.mat;

    glm::dvec3 P = r.at(i.t);
    glm::dvec3 N = i.N;
    bool exiting = glm::dot(N, r.dir) > 0.0;
    if (exiting) N = -N;
    glm::dvec3 V = -r.dir;

    glm::dvec3 kd = i.hasDiffuseOverride ? i.diffuseOverride : m.diffuse(i);
    glm::dvec3 ks = m.specular(i);
    double shininess = m.shininess();

    glm::dvec3 color = m.emissive(i) + m.ambient(i) * scene_.ambient();

    for (const auto& light : scene_.lights()) {
        int nSamples = std::max(1, light->numSamples());
        if (dynamic_cast<const AreaLight*>(light.get()) != nullptr) {
            nSamples = std::max(1, cfg_.shadowSamples);
        }
        glm::dvec3 accum(0.0);

        for (int sIdx = 0; sIdx < nSamples; ++sIdx) {
            LightSample ls = light->sample(P, sIdx, rng);
            if (ls.color.x + ls.color.y + ls.color.z <= 0.0) continue;

            glm::dvec3 vis = visibility(P, ls.direction, ls.distance);
            if (vis.x + vis.y + vis.z <= 0.0) continue;

            glm::dvec3 Lc = ls.color * vis;

            double nDotL = std::max(0.0, glm::dot(N, ls.direction));
            accum += kd * nDotL * Lc;

            glm::dvec3 R = glm::reflect(-ls.direction, N);
            double rDotV = std::max(0.0, glm::dot(R, V));
            if (rDotV > 0.0) {
                accum += ks * std::pow(rDotV, shininess) * Lc;
            }
        }

        color += accum / double(nSamples);
    }

    glm::dvec3 kr = m.reflective(i);
    glm::dvec3 kt = m.transmissive(i);
    bool hasRefl = (kr.x + kr.y + kr.z) > 0.0;
    bool hasRefr = (kt.x + kt.y + kt.z) > 0.0;

    if (depth > 0 && hasRefr) {
        double matIdx = (m.index() > 0.0) ? m.index() : 1.0;
        double eta = exiting ? matIdx : (1.0 / matIdx);
        glm::dvec3 Tdir = glm::refract(r.dir, N, eta);
        if (glm::dot(Tdir, Tdir) > 0.0) {
            Tdir = glm::normalize(Tdir);
            Ray refr(P + Tdir * RAY_EPSILON, Tdir);
            color += kt * trace(refr, depth - 1, rng);
        } else if (!hasRefl) {
            glm::dvec3 Rdir = glm::normalize(glm::reflect(r.dir, N));
            Ray refl(P + Rdir * RAY_EPSILON, Rdir);
            color += kt * trace(refl, depth - 1, rng);
        }
    }

    if (depth > 0 && hasRefl) {
        glm::dvec3 Rdir = glm::normalize(glm::reflect(r.dir, N));
        double rough = std::clamp(m.roughness(), 0.0, 1.0);
        // Branch only at the primary hit so cost stays linear in glossySamples.
        bool primary = (depth == cfg_.maxDepth);
        int samples = (rough > 0.0 && primary) ? std::max(1, cfg_.glossySamples) : 1;
        double halfAngle = rough * 0.5 * M_PI;

        glm::dvec3 reflColor(0.0);
        for (int s = 0; s < samples; ++s) {
            glm::dvec3 dir = (rough > 0.0) ? perturbInCone(Rdir, halfAngle, rng) : Rdir;
            // Reject below-surface samples; fall back to mirror.
            if (glm::dot(dir, N) <= 0.0) dir = Rdir;
            Ray refl(P + dir * RAY_EPSILON, dir);
            reflColor += trace(refl, depth - 1, rng);
        }
        color += kr * (reflColor / double(samples));
    }

    return color;
}

}
