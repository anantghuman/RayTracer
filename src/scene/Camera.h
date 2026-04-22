#pragma once

#include "../core/Math.h"
#include "../core/Ray.h"

namespace rt {

class Camera {
public:
    Camera();

    void setEye(const glm::dvec3& eye);
    void setLook(const glm::dvec3& viewDir, const glm::dvec3& upDir);
    void setFOV(double fovDegrees);
    void setAspectRatio(double ratio);

    double aspectRatio() const { return aspect_; }

    // u, v in [0, 1]: generate a primary ray through that image-plane position.
    Ray generateRay(double u, double v) const;

private:
    void recompute();

    glm::dvec3 eye_{0.0, 0.0, 0.0};
    glm::dvec3 u_{1.0, 0.0, 0.0};   // image-plane right
    glm::dvec3 v_{0.0, 1.0, 0.0};   // image-plane up
    glm::dvec3 look_{0.0, 0.0, -1.0};

    glm::dvec3 viewIn_{0.0, 0.0, -1.0};
    glm::dvec3 upIn_{0.0, 1.0, 0.0};
    double fov_ = 45.0;
    double aspect_ = 1.0;
    double halfW_ = 0.0;
    double halfH_ = 0.0;
};

}
