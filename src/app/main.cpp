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
bool chinese = true;
const char *L(const char *en, const char *zh) {
    return chinese ? zh : en;
}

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
        else if (a == "--language") {
            auto language = value();
            if (language != "zh" && language != "en")
                throw std::runtime_error("Language must be zh/en");
            chinese = language == "zh";
        } else if (a == "--demo") {
            auto demo = value();
            if (demo != "model" && demo != "toon" && demo != "water")
                throw std::runtime_error("Demo must be model/toon/water");
            o.settings.selectDemo(demo == "model" ? 0 : demo == "toon" ? 1 : 2);
        } else if (a == "--toon")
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
    if (o.settings.demo != 1) {
        o.settings.toon = false;
        o.settings.outline = false;
    }
    if (o.settings.demo != 2)
        o.settings.water = false;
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
         << "\nReflection scale: " << o.settings.reflectionScale << "\nDemo: " << o.settings.demo
         << "\nModel: Stanford Bunny bun_zipper.ply\nWater level: " << o.settings.waterLevel
         << "\nCamera: position 5,3.5,7; yaw -125.5; pitch -13.5; vertical FOV 42; near .1; far 120\nWave "
            "field: "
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
        window = glfwCreateWindow(options.width, options.height, "Renderer Lab | Feature Gallery", nullptr,
                                  nullptr);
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
        auto *font = ImGui::GetIO().Fonts->AddFontFromFileTTF(
            "C:/Windows/Fonts/msyh.ttc", 17.f, nullptr, ImGui::GetIO().Fonts->GetGlyphRangesChineseFull());
        if (!font) {
            chinese = false;
            std::cerr << "Chinese font unavailable; using English UI\n";
        }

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
                    if (frame == 25) {
                        settings.selectDemo(1);
                        settings.preset(0);
                    }
                    if (frame == 50) {
                        settings.selectDemo(2);
                        settings.preset(1);
                        chinese = false;
                    }
                    if (frame == 75)
                        settings.selectDemo(0);
                    if (frame == 100) {
                        settings.selectDemo(2);
                        settings.preset(2);
                        chinese = true;
                        glfwSetWindowSize(window, 1024, 768);
                    }
                }
                history.push_back(float(dt * 1000));
                if (history.size() > 240)
                    history.erase(history.begin());
                if (options.ui) {
                    ImGui::SetNextWindowPos({18, 18}, ImGuiCond_Always);
                    ImGui::SetNextWindowSize({370, float(h - 36)}, ImGuiCond_Always);
                    ImGui::Begin(L("Renderer Lab", "渲染实验室"), nullptr, ImGuiWindowFlags_NoMove);
                    ImGui::PushItemWidth(130);
                    ImGui::TextUnformatted(L("FEATURE GALLERY", "独立功能展示"));
                    ImGui::SameLine();
                    if (font && ImGui::Button(chinese ? "English" : "中文"))
                        chinese = !chinese;
                    ImGui::Separator();
                    const char *en[] = {"01  Model reference", "02  Cel shading", "03  Water surface"};
                    const char *zh[] = {"01  模型基准", "02  赛璐璐着色", "03  水面渲染"};
                    for (int i = 0; i < 3; ++i) {
                        ImGui::PushID(i);
                        if (ImGui::Selectable(L(en[i], zh[i]), settings.demo == i))
                            settings.selectDemo(i);
                        ImGui::PopID();
                    }
                    ImGui::TextWrapped("%s", L("Shared subject: Stanford Bunny (69,451 triangles)",
                                               "统一测试模型：斯坦福兔（69,451 个三角形）"));
                    ImGui::Separator();
                    if (settings.demo == 0) {
                        ImGui::TextWrapped("%s",
                                           L("Neutral lighting reference. Select one feature above to begin. "
                                             "Cel shading is one optional style, not the default appearance.",
                                             "中性光照基准。选择上方功能开始观察。赛璐璐只是风格化效果之一，"
                                             "不作为默认画面。"));
                    }
                    if (settings.demo == 1) {
                        ImGui::TextWrapped(
                            "%s",
                            L("Quantized lighting and depth/normal outlines. Water is disabled on this page.",
                              "光照分段与深度/法线描边。本页不叠加水面效果。"));
                        ImGui::Checkbox(L("Cel shading", "启用赛璐璐"), &settings.toon);
                        ImGui::SliderInt(L("Light bands", "光照色阶"), &settings.bands, 2, 6);
                        ImGui::Checkbox(L("Outlines", "轮廓描边"), &settings.outline);
                        ImGui::SliderFloat(L("Outline width", "描边宽度"), &settings.outlineWidth, .5f, 3.f,
                                           "%.1f px");
                    }
                    if (settings.demo == 2) {
                        ImGui::TextWrapped("%s",
                                           L("Water-only experiment. The same bunny reveals reflection and "
                                             "refraction. No cel shading is applied.",
                                             "独立水面实验。使用同一兔模型观察反射与折射，不叠加赛璐璐。"));
                        ImGui::Checkbox(L("Water visible", "显示水面"), &settings.water);
                        ImGui::Checkbox(L("Planar reflection", "平面反射"), &settings.reflection);
                        ImGui::Checkbox(L("Shoreline foam", "边缘泡沫"), &settings.foam);
                        ImGui::SliderFloat(L("Water level", "水位高度"), &settings.waterLevel, .15f, 1.5f,
                                           "%.2f");
                        ImGui::SliderFloat(L("Wave amplitude", "波浪振幅"), &settings.amplitude, 0, 2,
                                           "%.2f");
                        ImGui::SliderFloat(L("Refraction", "折射扰动"), &settings.distortion, 0, .06f,
                                           "%.3f");
                        ImGui::Checkbox(L("Pause waves", "暂停波浪"), &settings.paused);
                        if (ImGui::Button(L("Reset waves", "重置波浪")))
                            simulationTime = 0;
                        ImGui::SameLine();
                        if (ImGui::Button(L("Step 1/60 s", "单步 1/60 秒"))) {
                            settings.paused = true;
                            simulationTime += 1.f / 60;
                        }
                    }
                    ImGui::Separator();
                    if (ImGui::CollapsingHeader(L("Quality and camera", "画质与摄像机"),
                                                ImGuiTreeNodeFlags_DefaultOpen)) {
                        int q = settings.quality;
                        if (ImGui::Combo(L("Quality", "画质档位"), &q,
                                         chinese ? "低\0中\0高\0" : "Low\0Medium\0High\0"))
                            settings.preset(q);
                        ImGui::Checkbox(L("Shadows", "方向光阴影"), &settings.shadows);
                        ImGui::SliderFloat(L("Exposure", "曝光"), &settings.exposure, .4f, 2);
                        ImGui::SliderFloat(L("Vertical FOV", "垂直视场角"), &camera.fov, 30, 80);
                        if (ImGui::Checkbox(L("VSync", "垂直同步"), &vsync))
                            glfwSwapInterval(vsync ? 1 : 0);
                        if (ImGui::Button(L("Reset view", "重置视角")))
                            camera = Camera{};
                        ImGui::SameLine();
                        if (ImGui::Button(L("Save view", "保存视角"))) {
                            savedCamera = camera;
                            hasSaved = true;
                        }
                        if (hasSaved && ImGui::Button(L("Restore view", "恢复已保存视角")))
                            camera = savedCamera;
                    }
                    if (ImGui::CollapsingHeader(L("Performance", "性能监测"),
                                                ImGuiTreeNodeFlags_DefaultOpen)) {
                        float mean = std::accumulate(history.begin(), history.end(), 0.f) /
                                     std::max(size_t(1), history.size());
                        ImGui::Text("%.0f FPS | %.2f ms", mean > 0 ? 1000 / mean : 0, mean);
                        ImGui::PlotLines("##frame", history.data(), int(history.size()), 0,
                                         L("Frame time (ms)", "帧耗时（毫秒）"), 0, 40, {0, 40});
                        ImGui::Text(L("CPU submit: %.2f ms", "CPU 提交：%.2f 毫秒"), cpuMs);
                        const char *namesEn[] = {"Shadow",     "Reflection", "Opaque",
                                                 "Water/copy", "Post",       "GPU total"};
                        const char *namesZh[] = {"阴影", "反射", "模型", "水面/复制", "后处理", "GPU 总计"};
                        if (renderer.gpuReady) {
                            for (int i = 0; i < 6; ++i)
                                ImGui::Text("%s: %.3f ms", L(namesEn[i], namesZh[i]), renderer.gpuMs[i]);
                        } else
                            ImGui::TextUnformatted(L("GPU queries pending", "GPU 计时等待中"));
                        ImGui::Text("%d x %d | %d draws", renderer.width, renderer.height,
                                    renderer.drawCalls);
                    }
                    if (settings.demo == 2)
                        ImGui::TextWrapped("%s", L("Analytic waves; no fluid solver or underwater shading.",
                                                   "解析波浪近似；尚无完整流体求解与水下着色。"));
                    ImGui::PopItemWidth();
                    ImGui::End();
                    // Persistent non-interactive help remains visible even when the sidebar scrolls.
                    ImGui::SetNextWindowPos({float(w - 18), float(h - 18)}, ImGuiCond_Always, {1, 1});
                    ImGui::SetNextWindowSize({400, 0});
                    ImGui::SetNextWindowBgAlpha(.88f);
                    ImGui::Begin("##navigation_help", nullptr,
                                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
                    ImGui::TextColored({.4f, .95f, .8f, 1}, "%s", L("CAMERA CONTROLS", "摄像机操作提示"));
                    ImGui::TextUnformatted(
                        L("Hold RMB + move mouse : Look around", "按住鼠标右键并移动鼠标：改变朝向"));
                    ImGui::TextUnformatted(
                        L("RMB + W / S : Forward / Back", "右键 + W / S：沿朝向前进 / 后退"));
                    ImGui::TextUnformatted(
                        L("RMB + A / D : Strafe left / right", "右键 + A / D：向左 / 向右平移"));
                    ImGui::TextUnformatted(L("RMB + Q / E : Down / Up", "右键 + Q / E：下降 / 上升"));
                    ImGui::TextUnformatted(
                        L("Shift : Faster     Esc : Release cursor", "Shift：加速    Esc：释放鼠标"));
                    ImGui::TextUnformatted(
                        L("Release RMB to use the sidebar", "松开右键后，可操作左侧功能与参数"));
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
