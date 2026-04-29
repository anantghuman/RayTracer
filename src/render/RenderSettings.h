#pragma once

namespace rt {

struct RenderSettings {
    int width = 512;
    int height = 512;
    int maxDepth = 3;
    int samplesPerPixel = 1;
    int glossySamples = 1;
    int shadowSamples = 1;
    double aperture = 0.0;
    double focalDist = 5.0;
};

}
