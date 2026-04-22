#pragma once

#include "../render/Image.h"

#include <cstdint>

namespace rt {

class RenderView {
public:
    RenderView() = default;
    ~RenderView();

    void upload(const Image& img);

    unsigned int textureId() const { return tex_; }
    int width()  const { return width_; }
    int height() const { return height_; }
    bool valid() const { return tex_ != 0; }

private:
    unsigned int tex_ = 0;
    int width_ = 0;
    int height_ = 0;
};

}
