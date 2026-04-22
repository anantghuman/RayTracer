#include "RenderView.h"

#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>

namespace rt {

RenderView::~RenderView() {
    if (tex_) glDeleteTextures(1, &tex_);
}

void RenderView::upload(const Image& img) {
    if (img.width() <= 0 || img.height() <= 0) return;

    auto rgb = img.toRGB8();

    if (!tex_) {
        glGenTextures(1, &tex_);
        glBindTexture(GL_TEXTURE_2D, tex_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        glBindTexture(GL_TEXTURE_2D, tex_);
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (img.width() != width_ || img.height() != height_) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, img.width(), img.height(),
                     0, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        width_ = img.width();
        height_ = img.height();
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, img.width(), img.height(),
                        GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
    }
}

}
