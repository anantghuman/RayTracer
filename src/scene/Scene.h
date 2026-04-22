#pragma once

#include "Camera.h"
#include "Geometry.h"
#include "Light.h"
#include "Material.h"

#include <memory>
#include <vector>

namespace rt {

class Scene {
public:
    Scene() = default;

    Camera& camera() { return camera_; }
    const Camera& camera() const { return camera_; }

    void addGeometry(std::unique_ptr<Geometry> g) { geoms_.push_back(std::move(g)); }
    void addLight(std::unique_ptr<Light> l)       { lights_.push_back(std::move(l)); }

    // Used by the parser: sink ownership for raw pointers returned from parseX helpers.
    void addGeometryRaw(Geometry* g) { geoms_.emplace_back(g); }
    void addLightRaw(Light* l)       { lights_.emplace_back(l); }

    Material* interMaterial(Material m) {
        materials_.push_back(std::make_unique<Material>(std::move(m)));
        return materials_.back().get();
    }

    void setAmbient(const glm::dvec3& c) { ambient_ = c; }
    const glm::dvec3& ambient() const { return ambient_; }

    const std::vector<std::unique_ptr<Geometry>>& geometries() const { return geoms_; }
    const std::vector<std::unique_ptr<Light>>& lights() const { return lights_; }

    bool intersect(const Ray& r, Isect& isect) const;

private:
    Camera camera_;
    std::vector<std::unique_ptr<Geometry>> geoms_;
    std::vector<std::unique_ptr<Light>> lights_;
    std::vector<std::unique_ptr<Material>> materials_;
    glm::dvec3 ambient_{0.1};
};

}
