#include "rendering/Renderer.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <chrono>
#include <fstream>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif

namespace {
using namespace lab;
int glErrors = 0;
std::filesystem::path utf8Path(const std::string &text) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t *>(text.data()), text.size()));
}
void APIENTRY debugMessage(GLenum, GLenum type, GLuint, GLenum severity, GLsizei, const GLchar *message,
                           const void *) {
    if (type == GL_DEBUG_TYPE_ERROR || severity == GL_DEBUG_SEVERITY_HIGH) {
        ++glErrors;
        std::cerr << "OpenGL: " << message << '\n';
    }
}
struct Options {
    int frames = 0, width = 1440, height = 900;
    bool hidden = false, ui = true, freeze = false, smoke = false;
    std::filesystem::path capture, benchmark;
    Settings settings;
};
Options parse(int argc, char **argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&]() {
            if (i + 1 >= argc)
                throw std::runtime_error("Missing value for " + a);
            return std::string(argv[++i]);
        };
        if (a == "--frames")
            o.frames = std::stoi(value());
        else if (a == "--width")
            o.width = std::stoi(value());
        else if (a == "--height")
            o.height = std::stoi(value());
        else if (a == "--capture")
            o.capture = utf8Path(value());
        else if (a == "--benchmark")
            o.benchmark = utf8Path(value());
        else if (a == "--toon")
            o.settings.toon = std::stoi(value()) != 0;
        else if (a == "--water")
            o.settings.water = std::stoi(value()) != 0;
        else if (a == "--outline")
            o.settings.outline = std::stoi(value()) != 0;
        else if (a == "--reflection")
            o.settings.reflection = std::stoi(value()) != 0;
        else if (a == "--quality") {
            std::string q = value();
            if (q != "low" && q != "medium" && q != "high")
                throw std::runtime_error("Quality must be low/medium/high");
            o.settings.preset(q == "low" ? 0 : q == "medium" ? 1 : 2);
        } else if (a == "--hidden")
            o.hidden = true;
        else if (a == "--no-ui")
            o.ui = false;
        else if (a == "--freeze")
            o.freeze = true;
        else if (a == "--smoke")
            o.smoke = true;
        else
            throw std::runtime_error("Unknown argument: " + a);
    }
    if (o.width < 320 || o.width > 3840 || o.height < 240 || o.height > 2160 || o.frames < 0 ||
        o.frames > 1000000)
        throw std::runtime_error("Invalid size/frame count");
    if (o.hidden && o.frames == 0)
        throw std::runtime_error("Hidden runs require --frames");
    if (!o.capture.empty() && o.frames == 0)
        throw std::runtime_error("Capture requires --frames");
    return o;
}
struct Sample {
    double frameMs, cpuMs, simulationTime;
    std::array<double, 6> gpuMs;
    int gpuSample;
};
void report(const std::filesystem::path &path, const std::vector<Sample> &samples, const Options &o,
            const std::string &gpu, const std::string &driver) {
    if (path.has_parent_path())
        std::filesystem::create_directories(path.parent_path());
    std::ofstream csv(path);
    if (!csv)
        throw std::runtime_error("Cannot write benchmark");
    csv << "frame,frame_wall_ms,cpu_render_submit_ms,simulation_seconds,gpu_shadow_ms,gpu_reflection_ms,gpu_"
           "opaque_ms,gpu_water_copy_ms,gpu_post_ms,gpu_total_ms,gpu_sample_id\n";
    for (size_t i = 0; i < samples.size(); ++i) {
        auto s = samples[i];
        csv << i + 120 << ',' << s.frameMs << ',' << s.cpuMs << ',' << s.simulationTime;
        for (auto ms : s.gpuMs)
            csv << ',' << ms;
        csv << ',' << s.gpuSample << '\n';
    }
    auto metaPath = path;
    metaPath += ".txt";
    std::ofstream meta(metaPath);
    meta << "Source: " << LAB_SOURCE_REVISION << "\nGPU: " << gpu << "\nDriver/API: " << driver << "\nBuild: "
#ifdef NDEBUG
         << "Release"
#else
         << "Debug"
#endif
         << "\nOutput: " << o.width << 'x' << o.height << "\nToon: " << o.settings.toon
         << "\nBands: " << o.settings.bands << "\nOutline: " << o.settings.outline
         << "\nOutline width: " << o.settings.outlineWidth << "\nWater: " << o.settings.water
         << "\nAmplitude: " << o.settings.amplitude << "\nDistortion: " << o.settings.distortion
         << "\nReflection: " << o.settings.reflection << "\nShadows: " << o.settings.shadows
         << "\nFoam: " << o.settings.foam << "\nExposure: " << o.settings.exposure
         << "\nQuality: " << o.settings.quality << "\nRender scale: " << o.settings.scale
         << "\nReflection scale: " << o.settings.reflectionScale
         << "\nCamera: position 12,8,15; yaw -129; pitch -23; vertical FOV 48; near .1; far 120\nWave field: "
            "Water.hpp four-wave table; initial time 1.8 seconds\nFrozen: "
         << o.freeze << "\nUI: " << o.ui
         << "\nWarmup: 120 frames\nVSync: off\nGPU readings are asynchronous and may describe earlier "
            "frames; missing/duplicate readings are -1.\n";
}
} // namespace
int runApplication(int argc, char **argv) {
    GLFWwindow *window = nullptr;
    bool uiInitialized = false;
    try {
        auto options = parse(argc, argv);
        auto settings = options.settings;
        glfwSetErrorCallback(
            [](int code, const char *text) { std::cerr << "GLFW " << code << ": " << text << '\n'; });
        if (!glfwInit())
            throw std::runtime_error("GLFW initialization failed");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
        glfwWindowHint(GLFW_VISIBLE, options.hidden ? GLFW_FALSE : GLFW_TRUE);
        window =
            glfwCreateWindow(options.width, options.height, "Renderer Lab | Toon + Water", nullptr, nullptr);
        if (!window)
            throw std::runtime_error("OpenGL 4.5 Core unavailable");
        glfwMakeContextCurrent(window);
        glfwSwapInterval(0);
        if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress)))
            throw std::runtime_error("OpenGL loader failed");
        if (GLAD_GL_KHR_debug) {
            glEnable(GL_DEBUG_OUTPUT);
            glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
            glDebugMessageCallback(debugMessage, nullptr);
        }
        std::string gpu = reinterpret_cast<const char *>(glGetString(GL_RENDERER)),
                    driver = reinterpret_cast<const char *>(glGetString(GL_VERSION));
        std::cout << "GPU: " << gpu << "\nOpenGL: " << driver << '\n';
        ImGui::CreateContext();
        ImGui::StyleColorsDark();
        ImGui::GetIO().IniFilename = nullptr;
        if (!ImGui_ImplGlfw_InitForOpenGL(window, true) || !ImGui_ImplOpenGL3_Init("#version 330 core"))
            throw std::runtime_error("UI initialization failed");
        uiInitialized = true;
        ImGui::GetStyle().WindowRounding = 8;
        ImGui::GetStyle().FrameRounding = 4;
        auto &colors = ImGui::GetStyle().Colors;
        colors[ImGuiCol_WindowBg] = {.055f, .085f, .11f, .95f};
        colors[ImGuiCol_CheckMark] = {.30f, .85f, .74f, 1};
        colors[ImGuiCol_SliderGrab] = {.30f, .75f, .68f, 1};
        {
            auto shaderRoot = std::filesystem::absolute(utf8Path(argv[0])).parent_path() / "shaders";
            Renderer renderer(shaderRoot);
            Camera camera, savedCamera;
            bool hasSaved = false, captured = false, previousRight = false, vsync = false;
            double previousX = 0, previousY = 0, last = glfwGetTime();
            float simulationTime = 1.8f;
            std::vector<float> history;
            std::vector<Sample> samples;
            double cpuMs = 0;
            int frame = 0, lastSample = -1;
            while (!glfwWindowShouldClose(window) && (options.frames == 0 || frame < options.frames)) {
                const double now = glfwGetTime(), dt = now - last;
                last = now;
                glfwPollEvents();
                int w, h;
                glfwGetFramebufferSize(window, &w, &h);
                if (w <= 0 || h <= 0) {
                    glfwWaitEventsTimeout(.05);
                    continue;
                }
                ImGui_ImplOpenGL3_NewFrame();
                ImGui_ImplGlfw_NewFrame();
                ImGui::NewFrame();
                bool right = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
                bool focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) != 0;
                if (options.frames == 0) {
                    if (right && !previousRight && focused && !ImGui::GetIO().WantCaptureMouse) {
                        captured = true;
                        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                        glfwGetCursorPos(window, &previousX, &previousY);
                    }
                    if (!right || !focused || glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                        captured = false;
                        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                    }
                    if (captured) {
                        double x, y;
                        glfwGetCursorPos(window, &x, &y);
                        camera.rotate(float(x - previousX) * .12f, float(y - previousY) * .12f);
                        previousX = x;
                        previousY = y;
                        if (!ImGui::GetIO().WantCaptureKeyboard) {
                            Vec3 move{};
                            if (glfwGetKey(window, GLFW_KEY_W))
                                move = move + camera.forward();
                            if (glfwGetKey(window, GLFW_KEY_S))
                                move = move - camera.forward();
                            if (glfwGetKey(window, GLFW_KEY_D))
                                move = move + camera.right();
                            if (glfwGetKey(window, GLFW_KEY_A))
                                move = move - camera.right();
                            if (glfwGetKey(window, GLFW_KEY_E))
                                move.y += 1;
                            if (glfwGetKey(window, GLFW_KEY_Q))
                                move.y -= 1;
                            camera.move(move, glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) ? 10.f : 3.5f,
                                        float(std::min(dt, .05)));
                        }
                    }
                }
                previousRight = right;
                if (!settings.paused && !options.freeze)
                    simulationTime += options.frames > 0 ? 1.f / 60 : float(std::min(dt, .05));
                if (options.smoke) {
                    if (frame == 25)
                        settings.preset(0);
                    if (frame == 50) {
                        settings.preset(1);
                        settings.toon = false;
                    }
                    if (frame == 75) {
                        settings.water = false;
                        settings.outline = false;
                    }
                    if (frame == 100) {
                        settings.preset(2);
                        settings.toon = true;
                        settings.water = true;
                        settings.outline = true;
                        glfwSetWindowSize(window, 1024, 768);
                    }
                }
                history.push_back(float(dt * 1000));
                if (history.size() > 240)
                    history.erase(history.begin());
                if (options.ui) {
                    ImGui::SetNextWindowPos({20, 20}, ImGuiCond_FirstUseEver);
                    ImGui::SetNextWindowSize({340, float(h - 40)}, ImGuiCond_Always);
                    ImGui::Begin("RENDERER LAB");
                    ImGui::PushItemWidth(130);
                    ImGui::TextColored({.4f, .9f, .8f, 1}, "01  CEL SHADING / 02  WATER");
                    ImGui::TextWrapped("Procedural coastal diorama. Hold RMB to look, WASD to fly, Q/E "
                                       "vertical, Shift faster.");
                    ImGui::Separator();
                    float mean = std::accumulate(history.begin(), history.end(), 0.f) /
                                 std::max(size_t(1), history.size());
                    ImGui::Text("%.0f FPS  |  %.2f ms frame", mean > 0 ? 1000 / mean : 0, mean);
                    ImGui::PlotLines("##frame", history.data(), int(history.size()), 0,
                                     "Frame wall time (ms)", 0, 40, {0, 45});
                    ImGui::Text("CPU render submit: %.2f ms", cpuMs);
                    if (renderer.gpuReady) {
                        const char *names[] = {"Shadow",       "Reflection",     "Opaque",
                                               "Water + copy", "Post / outline", "GPU total"};
                        for (int i = 0; i < 6; ++i)
                            ImGui::Text("%-16s %6.3f ms", names[i], renderer.gpuMs[i]);
                    } else
                        ImGui::TextUnformatted("GPU timing: pending");
                    ImGui::Text("Internal %d x %d | %d draws", renderer.width, renderer.height,
                                renderer.drawCalls);
                    ImGui::Text("Main-view triangles: %zu", renderer.triangles);
                    ImGui::Separator();
                    if (ImGui::CollapsingHeader("Stylization", ImGuiTreeNodeFlags_DefaultOpen)) {
                        ImGui::Checkbox("Cel / Toon shading", &settings.toon);
                        ImGui::SliderInt("Light bands", &settings.bands, 2, 6);
                        ImGui::Checkbox("Depth + normal outlines", &settings.outline);
                        ImGui::SliderFloat("Outline width", &settings.outlineWidth, .5f, 3.f, "%.1f px");
                    }
                    if (ImGui::CollapsingHeader("Water surface", ImGuiTreeNodeFlags_DefaultOpen)) {
                        ImGui::Checkbox("Water visible", &settings.water);
                        ImGui::Checkbox("Planar reflection", &settings.reflection);
                        ImGui::Checkbox("Shoreline foam", &settings.foam);
                        ImGui::SliderFloat("Wave amplitude", &settings.amplitude, 0, 2, "%.2f");
                        ImGui::SliderFloat("Refraction distortion", &settings.distortion, 0, .06f, "%.3f");
                        ImGui::Checkbox("Pause waves", &settings.paused);
                        if (ImGui::Button("Reset waves"))
                            simulationTime = 0;
                        ImGui::SameLine();
                        if (ImGui::Button("Step 1/60 s")) {
                            settings.paused = true;
                            simulationTime += 1.f / 60;
                        }
                    }
                    if (ImGui::CollapsingHeader("Quality / camera", ImGuiTreeNodeFlags_DefaultOpen)) {
                        int q = settings.quality;
                        if (ImGui::Combo("Preset", &q, "Low\0Medium\0High\0"))
                            settings.preset(q);
                        ImGui::Checkbox("Directional shadows", &settings.shadows);
                        ImGui::SliderFloat("Exposure", &settings.exposure, .4f, 2);
                        ImGui::SliderFloat("Vertical FOV", &camera.fov, 30, 80);
                        if (ImGui::Checkbox("VSync", &vsync))
                            glfwSwapInterval(vsync ? 1 : 0);
                        if (ImGui::Button("Reset view"))
                            camera = Camera{};
                        ImGui::SameLine();
                        if (ImGui::Button("Save view")) {
                            savedCamera = camera;
                            hasSaved = true;
                        }
                        if (hasSaved && ImGui::Button("Restore saved view"))
                            camera = savedCamera;
                    }
                    ImGui::Separator();
                    ImGui::TextWrapped("Gerstner-style analytic waves + planar optical approximations. No "
                                       "fluid solver or underwater camera.");
                    ImGui::TextWrapped("%s", gpu.c_str());
                    ImGui::PopItemWidth();
                    ImGui::End();
                }
                auto begin = std::chrono::steady_clock::now();
                renderer.render(camera, settings, simulationTime, w, h);
                cpuMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin)
                            .count();
                ImGui::Render();
                if (options.ui)
                    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
                if (frame >= 120 && !options.benchmark.empty()) {
                    // Only store each asynchronous GPU result once; pending is -1, not zero.
                    bool fresh = renderer.gpuReady && renderer.gpuSamples != lastSample;
                    lastSample = renderer.gpuSamples;
                    auto times = renderer.gpuMs;
                    if (!fresh)
                        times.fill(-1);
                    samples.push_back(
                        {dt * 1000, cpuMs, simulationTime, times, fresh ? renderer.gpuSamples : -1});
                }
                if (options.frames > 0 && frame == options.frames - 1 && !options.capture.empty())
                    capturePng(options.capture, w, h);
                glfwSwapBuffers(window);
                ++frame;
            }
            if (!options.benchmark.empty())
                report(options.benchmark, samples, options, gpu, driver);
            std::cout << "Frames: " << frame << "; GPU samples: " << renderer.gpuSamples
                      << "; GL errors: " << glErrors << '\n';
        }
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return glErrors ? 2 : 0;
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << '\n';
        if (uiInitialized) {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
        }
        if (window)
            glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
    std::vector<std::string> storage;
    std::vector<char *> args;
    storage.reserve(argc);
    args.reserve(argc);
    for (int i = 0; i < argc; ++i) {
        int size = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
        std::string s(size, '\0');
        WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, s.data(), size, nullptr, nullptr);
        s.pop_back();
        storage.push_back(std::move(s));
    }
    for (auto &s : storage)
        args.push_back(s.data());
    return runApplication(argc, args.data());
}
#else
int main(int argc, char **argv) {
    return runApplication(argc, argv);
}
#endif
