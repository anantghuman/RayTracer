#include "Scene.h"

namespace rt {

bool Scene::intersect(const Ray& r, Isect& isect) const {
    bool hit = false;
    Isect best;
    for (const auto& g : geoms_) {
        Isect cur;
        if (g->intersect(r, cur)) {
            if (!hit || cur.t < best.t) {
                best = cur;
                hit = true;
            }
        }
    }
    if (hit) isect = best;
    return hit;
}

}
