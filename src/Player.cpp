#include "Display.hpp"
#include "Runtime.hpp"
#ifdef GAZE_PHYSICS
#include "Procedural.hpp"
#endif

int main(int argc, char **argv) try {
    fs::path map, project = "studio/projects/Caldera.gaze", capture;
    int width = 1920, height = 1080, view = 1;
    float seconds = 0, fireAt = -1;
    Settings settings{true, true};
    bool physicalSky=false;
    std::string weather;
    auto configure=[&](Camera &c) {
        if(physicalSky)c.graphics.physicalSky=true;
        if(!weather.empty()) {
            bool snow=weather=="--snow";
            c.graphics.precipitation.enabled=true;
            c.graphics.precipitation.temperature=snow?-6.f:10.f;
            c.sky.rain=c.sky.wet=snow?0.f:1.f;
            c.sky.snow=c.sky.cover=snow?1.f:0.f;
        }
    };
    for (int i = 1; i < argc; ++i) {
        std::string flag = argv[i];
        if (flag == "--rain" || flag == "--snow") { weather=flag; continue; }
        if (flag == "--physical-sky") { physicalSky=true; continue; }
        if (++i == argc)
            throw std::runtime_error("Missing value for " + flag);
        if (flag == "--quality")
            settings.quality = qualityIndex(argv[i]);
        else if (flag == "--size" && i + 1 < argc) {
            width = std::stoi(argv[i]);
            height = std::stoi(argv[++i]);
            if (width < 1 || height < 1 || width > 8192 || height > 8192)
                throw std::runtime_error("Render dimensions must be in 1..8192");
        } else if (flag == "--seconds")
            seconds = std::stof(argv[i]);
        else if (flag == "--fire-at")
            fireAt = std::stof(argv[i]);
        else if (flag == "--view")
            view = std::stoi(argv[i]);
        else if (flag == "--map")
            map = fs::absolute(argv[i]);
        else if (flag == "--project")
            project = fs::absolute(argv[i]);
        else if (flag == "--capture")
            capture = fs::absolute(argv[i]);
        else
            throw std::runtime_error("Unknown option " + flag);
    }
    gaze::Project scene;
    if (!project.empty())
        scene = gaze::Project::read(project);
    for (auto &shot : scene.shots)configure(shot.camera);
    if (scene.script.starts_with("-- @procedural")) {
#ifdef GAZE_PHYSICS
        return gaze::playProcedural(scene, project, capture, settings, width, height, view, seconds, fireAt);
#else
        throw std::runtime_error("Procedural projects require GAZE_PHYSICS");
#endif
    }
    if (!fs::exists("assets/Solis.glb"))
        fs::current_path(fs::absolute(argv[0]).parent_path());
    Map data(map.empty() ? fs::path("assets/Solis.glb") : map);
    if (project.empty())
        scene = gaze::Project::demo(data);
    gaze::Runtime runtime;
    if (!runtime.compile(scene.script))
        throw std::runtime_error(runtime.messages.back());
    Display display;
    int w = 1280, h = 720;
    display.start(w, h, !capture.empty());
    auto renderer = createOpenGL(data, settings);
    auto window = display.win;
    if (window)
        glfwSetWindowTitle(window, "Gaze Engine");
    double start = window ? glfwGetTime() : 0;
    do {
        if (window) {
            glfwPollEvents();
            glfwGetFramebufferSize(window, &w, &h);
            if (w < 1 || h < 1) {
                glfwWaitEvents();
                continue;
            }
            if (glfwGetKey(window, GLFW_KEY_ESCAPE))
                break;
        }
        float t = capture.empty() ? float(glfwGetTime() - start) : 0.f;
        if (t >= scene.duration) {
            runtime.reset();
            start = glfwGetTime();
            t = 0;
        }
        auto frame = runtime.evaluate(scene, t);
        configure(frame.camera);
        if (!runtime.healthy())
            throw std::runtime_error(runtime.messages.back());
        renderer->sync(gaze::placements(frame.actors));
        renderer->draw(frame.camera, w, h, t);
        if (!capture.empty()) {
            renderer->save(capture);
            break;
        }
        renderer->present();
        glfwSwapBuffers(window);
    } while (!glfwWindowShouldClose(window));
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
