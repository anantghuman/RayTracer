#pragma once

#include "../core/Math.h"
#include "../core/Ray.h"
#include "../core/Sampler.h"

namespace rt {

class Camera {
public:
    Camera();

    void setEye(const glm::dvec3& eye);
    void setLook(const glm::dvec3& viewDir, const glm::dvec3& upDir);
    void setFOV(double fovDegrees);
    void setAspectRatio(double ratio);
    void setAperture(double aperture) { aperture_ = aperture; }
    void setFocalDist(double focalDist) { focalDist_ = focalDist; }

    double aspectRatio() const { return aspect_; }
    double aperture()    const { return aperture_; }
    double focalDist()   const { return focalDist_; }

    // u, v in [0, 1]: generate a primary ray through that image-plane position.
    Ray generateRay(double u, double v, Rng& rng) const;

private:
    void recompute();

    glm::dvec3 eye_{0.0, 0.0, 0.0};
    glm::dvec3 u_{1.0, 0.0, 0.0};      // image-plane right (scaled by halfW)
    glm::dvec3 v_{0.0, 1.0, 0.0};      // image-plane up (scaled by halfH)
    glm::dvec3 u_hat_{1.0, 0.0, 0.0};  // normalized right
    glm::dvec3 v_hat_{0.0, 1.0, 0.0};  // normalized up
    glm::dvec3 look_{0.0, 0.0, -1.0};

    glm::dvec3 viewIn_{0.0, 0.0, -1.0};
    glm::dvec3 upIn_{0.0, 1.0, 0.0};
    double fov_ = 45.0;
    double aspect_ = 1.0;
    double halfW_ = 0.0;
    double halfH_ = 0.0;
    double aperture_ = 0.0;
    double focalDist_ = 5.0;
};

}
