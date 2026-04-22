#include "Box.h"

#include <algorithm>

namespace rt {

bool Box::intersectLocal(const Ray& r, Isect& i) const {
    const glm::dvec3& p = r.origin;
    const glm::dvec3& d = r.dir;

    double bestT = std::numeric_limits<double>::infinity();
    int bestIndex = -1;

    for (int it = 0; it < 6; ++it) {
        int ax = it % 3;
        if (d[ax] == 0.0) continue;

        double t = ((it / 3) - 0.5 - p[ax]) / d[ax];
        if (t < RAY_EPSILON || t > bestT) continue;

        int a1 = (ax + 1) % 3;
        int a2 = (ax + 2) % 3;
        double x = p[a1] + t * d[a1];
        double y = p[a2] + t * d[a2];
        if (x <= 0.5 && x >= -0.5 && y <= 0.5 && y >= -0.5) {
            bestT = t;
            bestIndex = it;
        }
    }

    if (bestIndex < 0) return false;

    i.t = bestT;
    glm::dvec3 hit = r.at(bestT);
    int i1 = (bestIndex + 1) % 3;
    int i2 = (bestIndex + 2) % 3;
    if (bestIndex < 3) {
        i.N = glm::dvec3(-double(bestIndex == 0),
                         -double(bestIndex == 1),
                         -double(bestIndex == 2));
        i.uv = glm::dvec2(0.5 - hit[std::min(i1, i2)],
                          0.5 + hit[std::max(i1, i2)]);
    } else {
        i.N = glm::dvec3(double(bestIndex == 3),
                         double(bestIndex == 4),
                         double(bestIndex == 5));
        i.uv = glm::dvec2(0.5 + hit[std::min(i1, i2)],
                          0.5 + hit[std::max(i1, i2)]);
    }
    return true;
}

BoundingBox Box::localBounds() const {
    return BoundingBox(glm::dvec3(-0.5), glm::dvec3(0.5));
}

}
