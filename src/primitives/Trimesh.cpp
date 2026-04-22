#include "Trimesh.h"

namespace rt {

TrimeshFace::TrimeshFace(Trimesh* parent, int a, int b, int c) : parent_(parent) {
    ids_[0] = a; ids_[1] = b; ids_[2] = c;
    const auto& V = parent_->vertices();
    glm::dvec3 A = V[a], B = V[b], C = V[c];
    glm::dvec3 AB = B - A;
    glm::dvec3 AC = C - A;
    glm::dvec3 CB = B - C;
    if (glm::length(AB) == 0.0 || glm::length(AC) == 0.0 || glm::length(CB) == 0.0) {
        degenerate_ = true;
    } else {
        normal_ = glm::normalize(glm::cross(AB, AC));
    }
}

bool TrimeshFace::intersectLocal(const Ray& r, Isect& i) const {
    const auto& V = parent_->vertices();
    glm::dvec3 A = V[ids_[0]];
    glm::dvec3 B = V[ids_[1]];
    glm::dvec3 C = V[ids_[2]];

    glm::dvec3 AB = B - A;
    glm::dvec3 AC = C - A;
    glm::dvec3 DxAC = glm::cross(r.dir, AC);
    double det = glm::dot(AB, DxAC);
    if (det > -RAY_EPSILON && det < RAY_EPSILON) return false;

    glm::dvec3 PA = r.origin - A;
    double b = glm::dot(PA, DxAC) / det;
    if (b < 0.0 || b > 1.0) return false;

    glm::dvec3 PAxAB = glm::cross(PA, AB);
    double c = glm::dot(r.dir, PAxAB) / det;
    if (c < 0.0 || b + c > 1.0) return false;

    double t = glm::dot(AC, PAxAB) / det;
    if (t <= RAY_EPSILON) return false;

    double a = 1.0 - b - c;

    i.t = t;
    i.bary = glm::dvec3(a, b, c);

    if (parent_->hasVertexNormals() && !parent_->normals().empty()) {
        glm::dvec3 n = a * parent_->normals()[ids_[0]]
                     + b * parent_->normals()[ids_[1]]
                     + c * parent_->normals()[ids_[2]];
        i.N = glm::normalize(n);
    } else {
        i.N = normal_;
    }

    if (!parent_->uvs().empty()) {
        i.uv = a * parent_->uvs()[ids_[0]]
             + b * parent_->uvs()[ids_[1]]
             + c * parent_->uvs()[ids_[2]];
    } else if (!parent_->colors().empty()) {
        i.diffuseOverride = a * parent_->colors()[ids_[0]]
                          + b * parent_->colors()[ids_[1]]
                          + c * parent_->colors()[ids_[2]];
        i.hasDiffuseOverride = true;
    }
    return true;
}

Trimesh::~Trimesh() {
    for (auto* f : faces_) delete f;
}

bool Trimesh::addFace(int a, int b, int c) {
    int n = static_cast<int>(vertices_.size());
    if (a >= n || b >= n || c >= n || a < 0 || b < 0 || c < 0) return false;
    auto* f = new TrimeshFace(this, a, b, c);
    if (f->degenerate()) { delete f; return true; }
    faces_.push_back(f);
    return true;
}

const char* Trimesh::validate() const {
    if (!colors_.empty() && colors_.size() != vertices_.size())
        return "Wrong number of vertex colors";
    if (!uvs_.empty() && uvs_.size() != vertices_.size())
        return "Wrong number of UV coordinates";
    if (!normals_.empty() && normals_.size() != vertices_.size())
        return "Wrong number of vertex normals";
    return nullptr;
}

void Trimesh::generateNormals() {
    int n = static_cast<int>(vertices_.size());
    normals_.assign(n, glm::dvec3(0.0));
    std::vector<int> count(n, 0);
    for (auto* f : faces_) {
        glm::dvec3 fn = f->normal();
        for (int k = 0; k < 3; ++k) {
            normals_[(*f)[k]] += fn;
            ++count[(*f)[k]];
        }
    }
    for (int k = 0; k < n; ++k) {
        if (count[k] > 0) normals_[k] = glm::normalize(normals_[k] / double(count[k]));
    }
    hasVertexNormals_ = true;
}

bool Trimesh::intersectLocal(const Ray& r, Isect& i) const {
    bool hit = false;
    Isect best;
    for (auto* f : faces_) {
        Isect cur;
        if (f->intersectLocal(r, cur)) {
            if (!hit || cur.t < best.t) {
                best = cur;
                hit = true;
            }
        }
    }
    if (hit) i = best;
    return hit;
}

BoundingBox Trimesh::localBounds() const {
    BoundingBox b;
    for (const auto& v : vertices_) b.expand(v);
    return b;
}

}
