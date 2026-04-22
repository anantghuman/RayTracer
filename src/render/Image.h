#pragma once

#include "../core/Math.h"

#include <cstdint>
#include <string>
#include <vector>

namespace rt {

class Image {
public:
    Image() = default;
    Image(int w, int h) : width_(w), height_(h), pixels_(static_cast<size_t>(w) * h, glm::dvec3(0.0)) {}

    int width() const  { return width_; }
    int height() const { return height_; }
    void resize(int w, int h);
    void fill(const glm::dvec3& c);

    glm::dvec3& at(int x, int y)              { return pixels_[index(x, y)]; }
    const glm::dvec3& at(int x, int y) const  { return pixels_[index(x, y)]; }

    const glm::dvec3* data() const { return pixels_.data(); }
    std::vector<uint8_t> toRGB8() const;
    bool writePNG(const std::string& path) const;

private:
    size_t index(int x, int y) const { return static_cast<size_t>(y) * width_ + x; }

    int width_ = 0;
    int height_ = 0;
    std::vector<glm::dvec3> pixels_;
};

}
