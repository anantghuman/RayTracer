#pragma once

#include "../scene/Geometry.h"

#include <vector>

namespace rt {

class Trimesh;

class TrimeshFace {
public:
    TrimeshFace(Trimesh* parent, int a, int b, int c);

    int operator[](int k) const { return ids_[k]; }
    bool degenerate() const { return degenerate_; }
    const glm::dvec3& normal() const { return normal_; }

    bool intersectLocal(const Ray& r, Isect& i) const;

    Trimesh* parent() const { return parent_; }

private:
    Trimesh* parent_;
    int ids_[3];
    glm::dvec3 normal_{0.0};
    bool degenerate_ = false;
};

class Trimesh : public Geometry {
public:
    Trimesh() = default;
    ~Trimesh() override;

    bool intersectLocal(const Ray& r, Isect& i) const override;
    BoundingBox localBounds() const override;

    void addVertex(const glm::dvec3& v) { vertices_.push_back(v); }
    void addNormal(const glm::dvec3& n) { normals_.push_back(n); }
    void addColor(const glm::dvec3& c)  { colors_.push_back(c); }
    void addUV(const glm::dvec2& uv)    { uvs_.push_back(uv); }
    bool addFace(int a, int b, int c);

    const char* validate() const;
    void generateNormals();
    void setHasVertexNormals(bool b) { hasVertexNormals_ = b; }

    const std::vector<glm::dvec3>& vertices() const { return vertices_; }
    const std::vector<glm::dvec3>& normals()  const { return normals_; }
    const std::vector<glm::dvec3>& colors()   const { return colors_; }
    const std::vector<glm::dvec2>& uvs()      const { return uvs_; }
    bool hasVertexNormals() const { return hasVertexNormals_; }

private:
    std::vector<glm::dvec3> vertices_;
    std::vector<glm::dvec3> normals_;
    std::vector<glm::dvec3> colors_;
    std::vector<glm::dvec2> uvs_;
    std::vector<TrimeshFace*> faces_;
    bool hasVertexNormals_ = false;
};

}
