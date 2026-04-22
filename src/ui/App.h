#pragma once

#include "../render/Image.h"
#include "../render/RenderSettings.h"
#include "../scene/Scene.h"
#include "RenderView.h"

#include <memory>
#include <string>

struct GLFWwindow;

namespace rt {

class App {
public:
    App();
    ~App();

    int run();

private:
    void drawUI();
    void renderScene();
    void loadScene(const std::string& path);

    GLFWwindow* window_ = nullptr;
    std::unique_ptr<Scene> scene_;
    Image image_;
    RenderView view_;
    RenderSettings settings_;
    std::string scenePath_;
    std::string status_;
    std::string defaultScenesDir_ = "assets/scenes";
    double lastRenderMs_ = 0.0;
    bool dirty_ = false;
};

}
