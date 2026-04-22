#include "Image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include <algorithm>
#include <cmath>

namespace rt {

void Image::resize(int w, int h) {
    width_ = w;
    height_ = h;
    pixels_.assign(static_cast<size_t>(w) * h, glm::dvec3(0.0));
}

void Image::fill(const glm::dvec3& c) {
    std::fill(pixels_.begin(), pixels_.end(), c);
}

std::vector<uint8_t> Image::toRGB8() const {
    std::vector<uint8_t> out(static_cast<size_t>(width_) * height_ * 3);
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const glm::dvec3& c = pixels_[index(x, y)];
            size_t k = (static_cast<size_t>(y) * width_ + x) * 3;
            for (int ch = 0; ch < 3; ++ch) {
                double v = std::clamp(c[ch], 0.0, 1.0);
                out[k + ch] = static_cast<uint8_t>(std::lround(v * 255.0));
            }
        }
    }
    return out;
}

bool Image::writePNG(const std::string& path) const {
    auto buf = toRGB8();
    int stride = width_ * 3;
    return stbi_write_png(path.c_str(), width_, height_, 3, buf.data(), stride) != 0;
}

}
