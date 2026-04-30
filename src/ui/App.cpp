#include "App.h"

#include "../parser/JsonParser.h"
#include "../render/RayTracer.h"

#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <chrono>
#include <cstring>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace rt {

static void glfwErrorCallback(int err, const char* msg) {
    std::cerr << "GLFW error " << err << ": " << msg << "\n";
}

App::App() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        throw std::runtime_error("glfwInit failed");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    window_ = glfwCreateWindow(1280, 720, "Graphics Final — Ray Tracer", nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("glfwCreateWindow failed");
    }
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 150");

    settings_.width = 512;
    settings_.height = 512;
    settings_.maxDepth = 3;
    status_ = "No scene loaded.";
}

App::~App() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    if (window_) glfwDestroyWindow(window_);
    glfwTerminate();
}

void App::loadScene(const std::string& path) {
    try {
        scene_ = JsonParser::parseFile(path);
        scenePath_ = path;
        double ar = scene_->camera().aspectRatio();
        settings_.height = 512;
        settings_.width = std::max(1, static_cast<int>(std::round(512.0 * ar)));
        settings_.aperture = scene_->camera().aperture();
        settings_.focalDist = scene_->camera().focalDist();
        settings_.shadowSamples = 1;
        for (const auto& light : scene_->lights()) {
            if (const auto* area = dynamic_cast<const AreaLight*>(light.get())) {
                settings_.shadowSamples = std::max(settings_.shadowSamples, area->numSamples());
            }
        }
        status_ = "Loaded " + fs::path(path).filename().string();
        dirty_ = true;
    } catch (const std::exception& e) {
        status_ = std::string("Load failed: ") + e.what();
        scene_.reset();
    }
}

void App::renderScene() {
    if (!scene_) { status_ = "No scene loaded."; return; }
    auto t0 = std::chrono::steady_clock::now();
    RayTracer rt(*scene_);  // scene_ is unique_ptr<Scene>, non-const ref
    rt.render(image_, settings_);
    auto t1 = std::chrono::steady_clock::now();
    lastRenderMs_ = std::chrono::duration<double, std::milli>(t1 - t0).count();
    view_.upload(image_);
    status_ = "Rendered " + std::to_string(settings_.width) + "x"
            + std::to_string(settings_.height) + " in "
            + std::to_string(static_cast<int>(lastRenderMs_)) + " ms";
    dirty_ = false;
}

void App::drawUI() {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                             ImGuiWindowFlags_MenuBar;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("Root", nullptr, flags);
    ImGui::PopStyleVar(2);

    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Quit")) glfwSetWindowShouldClose(window_, GLFW_TRUE);
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    ImGui::BeginChild("##left", ImVec2(280, 0), true);
    ImGui::TextUnformatted("Scene");
    ImGui::Separator();

    static char pathBuf[512] = {};
    if (pathBuf[0] == 0 && !scenePath_.empty()) {
        std::strncpy(pathBuf, scenePath_.c_str(), sizeof(pathBuf) - 1);
    }
    ImGui::InputText("Path", pathBuf, sizeof(pathBuf));
    if (ImGui::Button("Load")) {
        loadScene(pathBuf);
    }

    ImGui::TextUnformatted("Scenes in assets/scenes:");
    if (fs::exists(defaultScenesDir_)) {
        for (const auto& e : fs::directory_iterator(defaultScenesDir_)) {
            if (!e.is_regular_file()) continue;
            if (e.path().extension() != ".json") continue;
            std::string name = e.path().filename().string();
            if (ImGui::Selectable(name.c_str(), scenePath_ == e.path().string())) {
                std::strncpy(pathBuf, e.path().string().c_str(), sizeof(pathBuf) - 1);
                pathBuf[sizeof(pathBuf) - 1] = 0;
                loadScene(pathBuf);
            }
        }
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Render");
    if (ImGui::SliderInt("Depth", &settings_.maxDepth, 0, 10)) dirty_ = true;
    if (ImGui::SliderInt("SPP",   &settings_.samplesPerPixel, 1, 256)) dirty_ = true;
    if (ImGui::SliderInt("Glossy samples", &settings_.glossySamples, 1, 64)) dirty_ = true;
    if (ImGui::SliderInt("Shadow samples", &settings_.shadowSamples, 1, 64)) dirty_ = true;
    ImGui::InputInt("Width",  &settings_.width);
    ImGui::InputInt("Height", &settings_.height);
    settings_.width  = std::max(1, settings_.width);
    settings_.height = std::max(1, settings_.height);

    {
        float ap = static_cast<float>(settings_.aperture);
        if (ImGui::SliderFloat("Aperture", &ap, 0.0f, 1.0f)) {
            settings_.aperture = ap;
            dirty_ = true;
        }
    }
    {
        float fd = static_cast<float>(settings_.focalDist);
        if (ImGui::SliderFloat("Focal dist", &fd, 0.1f, 30.0f)) {
            settings_.focalDist = fd;
            dirty_ = true;
        }
    }

    if (ImGui::Button("Render", ImVec2(-1, 0))) {
        renderScene();
    }

    static char pngPath[512] = "render.png";
    ImGui::InputText("PNG path", pngPath, sizeof(pngPath));
    if (ImGui::Button("Save PNG", ImVec2(-1, 0))) {
        if (image_.width() > 0 && image_.writePNG(pngPath)) {
            status_ = std::string("Saved ") + pngPath;
        } else {
            status_ = "Save failed (render first)";
        }
    }

    ImGui::Separator();
    ImGui::TextWrapped("%s", status_.c_str());
    if (dirty_ && scene_) ImGui::TextColored(ImVec4(1, 0.7f, 0.1f, 1), "(settings changed — click Render)");
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("##canvas", ImVec2(0, 0), true);
    if (view_.valid()) {
        ImVec2 avail = ImGui::GetContentRegionAvail();
        float aspect = float(view_.width()) / float(view_.height());
        float w = avail.x;
        float h = w / aspect;
        if (h > avail.y) { h = avail.y; w = h * aspect; }
        float padX = (avail.x - w) * 0.5f;
        float padY = (avail.y - h) * 0.5f;
        if (padX > 0) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + padX);
        if (padY > 0) ImGui::SetCursorPosY(ImGui::GetCursorPosY() + padY);
        ImGui::Image(reinterpret_cast<ImTextureID>(static_cast<intptr_t>(view_.textureId())), ImVec2(w, h));
    } else {
        ImGui::TextDisabled("(load a scene and click Render)");
    }
    ImGui::EndChild();

    ImGui::End();
}

int App::run() {
    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        drawUI();

        ImGui::Render();

        int dw, dh;
        glfwGetFramebufferSize(window_, &dw, &dh);
        glViewport(0, 0, dw, dh);
        glClearColor(0.08f, 0.08f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window_);
    }
    return 0;
}

}
