#include "Cylinder.h"

#include <cmath>

namespace rt {

bool Cylinder::intersectLocal(const Ray& r, Isect& i) const {
    Isect capHit;
    bool gotCap = intersectCaps(r, capHit);

    Isect bodyHit;
    bool gotBody = intersectBody(r, bodyHit);

    if (!gotCap && !gotBody) return false;
    if (gotCap && (!gotBody || capHit.t <= bodyHit.t)) { i = capHit; return true; }
    i = bodyHit;
    return true;
}

bool Cylinder::intersectBody(const Ray& r, Isect& i) const {
    double x0 = r.origin.x, y0 = r.origin.y;
    double x1 = r.dir.x, y1 = r.dir.y;

    double a = x1 * x1 + y1 * y1;
    double b = 2.0 * (x0 * x1 + y0 * y1);
    double c = x0 * x0 + y0 * y0 - 1.0;
    if (a == 0.0) return false;

    double disc = b * b - 4.0 * a * c;
    if (disc < 0.0) return false;
    disc = std::sqrt(disc);

    double t2 = (-b + disc) / (2.0 * a);
    if (t2 <= RAY_EPSILON) return false;

    double t1 = (-b - disc) / (2.0 * a);

    if (t1 > RAY_EPSILON) {
        glm::dvec3 P = r.at(t1);
        if (P.z >= 0.0 && P.z <= 1.0) {
            i.t = t1;
            i.N = glm::normalize(glm::dvec3(P.x, P.y, 0.0));
            return true;
        }
    }

    glm::dvec3 P = r.at(t2);
    if (P.z >= 0.0 && P.z <= 1.0) {
        i.t = t2;
        glm::dvec3 n(P.x, P.y, 0.0);
        if (!capped_ && glm::dot(n, r.dir) > 0.0) n = -n;
        i.N = glm::normalize(n);
        return true;
    }
    return false;
}

bool Cylinder::intersectCaps(const Ray& r, Isect& i) const {
    if (!capped_) return false;

    double pz = r.origin.z;
    double dz = r.dir.z;
    if (dz == 0.0) return false;

    double t1, t2;
    if (dz > 0.0) { t1 = (-pz) / dz; t2 = (1.0 - pz) / dz; }
    else          { t1 = (1.0 - pz) / dz; t2 = (-pz) / dz; }
    if (t2 < RAY_EPSILON) return false;

    if (t1 >= RAY_EPSILON) {
        glm::dvec3 p = r.at(t1);
        if (p.x * p.x + p.y * p.y <= 1.0) {
            i.t = t1;
            i.N = (dz > 0.0) ? glm::dvec3(0, 0, -1) : glm::dvec3(0, 0, 1);
            return true;
        }
    }
    glm::dvec3 p = r.at(t2);
    if (p.x * p.x + p.y * p.y <= 1.0) {
        i.t = t2;
        i.N = (dz > 0.0) ? glm::dvec3(0, 0, 1) : glm::dvec3(0, 0, -1);
        return true;
    }
    return false;
}

BoundingBox Cylinder::localBounds() const {
    return BoundingBox(glm::dvec3(-1.0, -1.0, 0.0), glm::dvec3(1.0, 1.0, 1.0));
}

}
