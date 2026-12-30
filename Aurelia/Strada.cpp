#include "Canopy.hpp"
#include "Display.hpp"
#include "Runtime.hpp"
#include "World.hpp"
#include "Audio.hpp"
#include <fstream>
#include <set>
#include <map>

using namespace pass;
namespace phy = gaze::physics;
using namespace glm;
constexpr float roadScale = 1.68f;
constexpr float spawn = 881;
const vec4 white(1, 1, 1, 0);

mat4 roadFrame(const Track &track, float s, float side) {
    auto pt = track.sample(s);
    return mat4(vec4(pt.right, 0), vec4(normalize(cross(pt.right, pt.f)), 0), vec4(-pt.f, 0),
                vec4(pt.p + side * pt.right, 1));
}
struct Fleet {
    struct Traffic {
        float along, lane, speed;
    };
    std::vector<Traffic> cars;
    void reset(float s) {
        cars.clear();
        for (int i = 0; i < 32; i++)
            cars.push_back({s + 23 + float(i) * 83, i % 2 ? 2.45f : 6.25f, i % 2 ? 23.f : 15.5f});
        for (int i = 0; i < 27; i++)
            cars.push_back({s + 42 + float(i) * 98, i % 2 ? -6.25f : -2.45f, i % 2 ? -19.f : -24.f});
    }
    void step(Race &r) {
        for (auto &c : cars) {
            float len = r.route.length;
            float dx = mod(c.along - r.car.along + len * .5f, len) - len * .5f;
            if (c.lane > 0 && abs(dx) < 4.65f && abs(c.lane - r.car.offset) < 1.98f) {
                if (dx > 0 && r.car.speed > c.speed) {
                    r.car.impact = .38f;
                    r.car.speed = c.speed * .68f;
                    r.car.along = mod(c.along - 4.7f, len);
                    r.car.heading *= .45f;
                }
                if (dx <= 0)
                    c.along = mod(r.car.along - 4.7f, len);
                else if (abs(dx) < 4.35f) {
                    r.car.impact = .33f;
                    r.car.heading = -r.car.heading * .43f;
                    r.car.offset = clamp(c.lane + (r.car.offset > c.lane ? 2.01f : -2.01f), 1.45f, 8.28f);
                }
            }
            float v = c.speed;
            if (c.lane > 0 && dx < 0 && dx > -25 && abs(c.lane - r.car.offset) < 2)
                v = std::min(v, std::max(0.f, r.car.speed + (-dx - 11) * 1.6f));
            c.along = mod(c.along + v * tick, len);
        }
    }
};
struct Wreckage {
    phy::World physics;
    struct Piece {
        phy::Id id;
        float ttl;
    };
    std::vector<Piece> pieces;
    float dent = 0, side = 1;
    explicit Wreckage(const Track &t) {
        for (int i = 0; i < 256; i++) {
            float s = t.length * (i + .5f) / 256;
            auto m = roadFrame(t, s, 0);
            phy::Body floor;
            floor.motion = phy::Motion::Static;
            floor.pose = {V(m[3]) - V(0, .27, 0), quat_cast(mat3(m))};
            floor.half = {10, .23, t.length / 500};
            physics.add(floor);
        }
        physics.optimize();
    }
    void reset() {
        for (auto p : pieces)
            physics.remove(p.id);
        pieces.clear();
        dent = 0;
    }
    void step(Race &r, bool hit) {
        if (hit) {
            side = r.car.offset > 4.5f ? 1.f : -1.f;
            dent = std::min(.34f, dent + .055f + .004f * r.car.speed);
            auto m = r.car.pose(r.route);
            for (int j = 0; j < 34; j++) {
                V p = V(m * vec4(side * 1.03f, .32f, r.uniform(-1.6f, .2f), 1));
                V v = V(m * vec4(-side * r.uniform(.2f, 4), r.uniform(1, 5), r.uniform(2, 12), 0));
                r.effects.push_back({p, v, 0, r.uniform(.22f, .75f), 3});
                if (pieces.size() >= 48 || j >= 14)
                    continue;
                phy::Body b;
                b.half = {.05, .024, .08};
                b.mass = .32f;
                b.ccd = true;
                b.pose.position = p;
                auto id = physics.add(b);
                physics.impulse(id, (v - V(m[2]) * r.car.speed * .36f) * b.mass);
                physics.torque(id, V(r.uniform(-1, 1), .31f, -.5f));
                pieces.push_back({id, 4});
            }
        }
        if (!pieces.empty())
            physics.step(tick);
        std::erase_if(pieces, [&](Piece &p) {
            if ((p.ttl -= tick) > 0)
                return false;
            physics.remove(p.id);
            return true;
        });
    }
};
struct Scene {
    Map data{"assets/Vesper.glb"};
    std::vector<Placement> base, list;
    struct Part {
        int id, wheel;
        V pivot;
    };
    std::vector<Part> body;
    int fragment = 0;
    std::map<std::string, int> imageIds;
    int image(std::string path) {
        if (auto i = imageIds.find(path); i != imageIds.end())
            return i->second;
        std::ifstream in(path, std::ios::binary);
        if (!in)
            throw std::runtime_error(path);
        data.images.push_back({{std::istreambuf_iterator<char>(in), {}}});
        return imageIds[path] = int(data.images.size()) - 1;
    }
    void surface(Batch &b, std::string dir) {
        auto path = "assets/" + dir + "/";
        b.color = image(path + "Diffuse.jpg");
        b.normal = image(path + "nor_gl.jpg");
        b.mr = b.occlusion = image(path + "arm.jpg");
    }
    int append(std::string name, int pick, const std::vector<mat4> &instances, std::string tag = "") {
        Map asset("assets/" + name + ".glb");
        int shift = int(data.images.size()), source = 100 + int(data.batches.size());
        for (auto &img : asset.images)
            data.images.push_back(std::move(img));
        for (auto &b : asset.batches) {
            if (pick >= 0 && b.source != pick)
                continue;
            for (auto id : {&b.color, &b.normal, &b.mr, &b.occlusion, &b.emission, &b.coatWeightMap, &b.coatRoughMap, &b.coatNormalMap,
                            &b.sheenMap, &b.sheenRoughMap, &b.directionMap, &b.specularMap, &b.specularColorMap, &b.heightMap})
                if (*id >= 0)
                    *id += shift;
            b.source = source;
            b.meshName = tag;
            b.transforms = instances;
            if (tag == "Brush" || tag == "Meadow") {
                b.response = tag == "Brush" ? Response::Brush : Response::Meadow;
                b.tint *= V(.65, .79, .51);
                b.cutoff = .37f;
                b.alphaMode = gaze::AlphaMode::Mask;
            }
            if (tag == "Median" || tag == "MedianFar") {
                b.response = tag == "Median" ? Response::MedianNear : Response::MedianFar;
                surface(b, "brushed_concrete");
                b.tint = V(.51, .48, .42);
            }
            if (tag == "Skyline") {
                b.tint *= V(.52, .56, .66);
                b.roughness = .38;
            }
            data.batches.push_back(std::move(b));
        }
        base.push_back({source, false, mat4(1), white});
        return source;
    }
    // Route the existing flat faces of the sign mesh to the MUTCD plates.
    void plates(bool warning) {
        auto &src = data.batches.back();
        std::vector<Batch> faces;
        for (auto name : {"D2-2", "E1-1", "E1-5P", "W1-2R"}) {
            faces.push_back(src);
            auto &panel = faces.back();
            panel.indices.clear();
            panel.color = image(std::string("assets/MUTCD_") + name + ".png");
            panel.tint = V(.74);
            for (auto &v : panel.vertices) {
                float x = v.p.z, y = v.p.y;
                float lo = x < 0 ? -.3925f : .045f, hi = lo + .3475f, bottom = .4876f, top = .6874f;
                if (y > .71) {
                    lo = x < 0 ? -.3925f : .245f;
                    hi = x < 0 ? -.195f : .3925f;
                    bottom = .7274f;
                    top = x < 0 ? .8021f : .7771f;
                }
                if (warning) {
                    lo = -.075;
                    hi = .075;
                    bottom = .35;
                    top = .5;
                }
                v.uv =
                    clamp(vec2((x - lo) / (hi - lo), (top - y) / (top - bottom)), vec2(.003f), vec2(.997f));
            }
        }
        auto ids = std::move(src.indices);
        src.indices.clear();
        for (size_t i = 0; i < ids.size(); i += 3) {
            auto &v = src.vertices[ids[i]];
            auto &dest = (v.n.x < -.95f && v.p.x < (warning ? -.051f : -.0374f) && (warning || v.uv.x < .4f))
                             ? faces[warning       ? 3
                                     : v.p.y > .71 ? 2
                                     : v.p.z < 0   ? 0
                                                   : 1]
                             : src;
            dest.indices.insert(dest.indices.end(), ids.begin() + i, ids.begin() + i + 3);
        }
        for (auto &f : faces)
            if (!f.indices.empty())
                data.batches.push_back(std::move(f));
    }
    void importCar() {
        Map car("assets/F458.glb");
        if (!car.images.empty() || car.batches.size() != 51)
            throw std::runtime_error("Unexpected 458 revision");
        const int wheel[51] = {0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 0, 0, 0, 0, 0, 0, 1,
                               2, 3, 4, 0, 0, 0, 1, 2, 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 0};
        const V hub[] = {{0, 0, 0},
                         {.8244, .358, 1.4963},
                         {-.8213, .358, 1.495},
                         {-.8426, .358, -1.1553},
                         {.8287, .3607, -1.1545}};
        for (auto &b : car.batches) {
            int id = b.source;
            if (id < 0 || id >= 51)
                throw std::runtime_error("Incorrect mesh ID");
            int w = wheel[id];
            b.source = 500 + id;
            b.tint = pow(b.tint, V(1.72));
            b.metallic = .06;
            b.roughness = .57;
            if (id == 43) {
                b.response = Response::Paint;
                b.tint = V(.83, .009, .004);
                b.metallic = .24;
                b.roughness = .25;
                b.coat = .62;
                b.coatRoughness = .145;
                b.flakeCoverage = .28f;
                b.flakeSize = .004f;
            }
            if (id == 36) {
                b.response = Response::Glass;
                b.alpha = .32f;
                b.tint = V(.008, .015, .022);
                b.metallic = .52;
                b.roughness = .1;
            }
            if (id == 2 || id == 3) {
                b.response = Response::Brake;
                b.tint = V(.25, .004, .001);
                b.roughness = .22;
            }
            if (id == 20 || id == 21)
                b.response = Response::Lamp;
            if (id == 30 || id == 39 || id == 40) {
                b.tint = V(.018, .021, .027);
                b.metallic = .45;
            }
            if (id == 37 || (id >= 6 && id <= 19)) {
                b.response = Response::Chrome;
                b.roughness = .255;
                b.metallic = .78;
                b.tint = V(.51, .52, .56);
            }
            if (id >= 32 && id <= 35) {
                b.response = Response::Rubber;
                b.tint = V(.046, .044, .043);
                b.roughness = .73;
            }
            if (id == 25)
                fragment = b.source;
            body.push_back({b.source, w, hub[w]});
            data.batches.push_back(std::move(b));
        }
    }
    Scene(const Track &tr) {
        std::set<int> seen;
        for (auto &b : data.batches) {
            if (b.source >= 15)
                continue;
            if (seen.insert(b.source).second)
                base.push_back({b.source, false, mat4(1), white});
            for (auto &m : b.transforms) {
                if (b.source == 0 || b.source == 1 || (b.source >= 4 && b.source <= 6))
                    m = scale(mat4(1), V(roadScale, 1, roadScale)) * m;
                else {
                    m[3].x *= roadScale;
                    m[3].z *= roadScale;
                }
            }
            if (b.response == Response::Road) {
                surface(b, "asphalt_03");
                b.tint = V(.67, .67, .71);
                for (auto &v : b.vertices)
                    v.uv *= roadScale;
            }
            if (b.response == Response::Grass)
                surface(b, "grass_ground");
            if (b.source == 1) {
                surface(b, "metal_plate");
                b.tint = V(1.1);
                b.metallic = .74;
            }
        }
        std::vector<mat4> med, brush, grass, sign, warn, work, lights;
        int n = int(tr.length / 2.95f);
        for (int i = 0; i < n; i++) {
            float s = tr.length * i / n;
            med.push_back(
                scale(rotate(roadFrame(tr, s, 0), half_pi<float>(), V(0, 1, 0)), V(1.94, .97, .92)));
            if (i % 2 == 0) {
                auto m = roadFrame(tr, s, 10.43f);
                brush.push_back(scale(rotate(translate(m, V(0, -.17, 0)), half_pi<float>(), V(0, 1, 0)),
                                      V(1.1f, 2.4f, 2.5f)));
            }
            for (float edge : {-10.08f, 10.04f})
                grass.push_back(scale(translate(roadFrame(tr, s, edge), V(0, -.15, 0)), V(5, 3.8, 5)));
        }
        for (float s = 55; s < tr.length; s += 215) {
            sign.push_back(scale(rotate(roadFrame(tr, s, 4.87), half_pi<float>(), V(0, 1, 0)), V(10.05)));
            warn.push_back(scale(rotate(roadFrame(tr, s - 21, 8.99), half_pi<float>(), V(0, 1, 0)), V(7)));
            for (int k = 0; k < 4; k++)
                work.push_back(
                    scale(rotate(roadFrame(tr, s + 48 + k * 2, 8.95), half_pi<float>(), V(0, 1, 0)), V(6)));
        }
        for (float s = 8; s < tr.length; s += 52)
            lights.push_back(scale(roadFrame(tr, s, -10.51f), V(1.7, 4.8, 1.85)));
        append("lamp", 0, lights);
        append("median", 0, med, "Median");
        append("median-lod", 0, med, "MedianFar");
        append("shrub", 0, brush, "Brush");
        append("grass", 0, grass, "Meadow");
        append("sign-highway-detailed", 0, sign);
        plates(false);
        append("road-sign-warning", 0, warn);
        plates(true);
        append("construction-barrier", 0, work);
        for (int k = 0; k < 4; k++) {
            std::vector<mat4> towers;
            for (int i = 0; i < 9; i++) {
                // Place each block on the landward bank, above the lake.
                auto bank = tr.sample(1380.f + i * 31 + (k % 2) * 13);
                V p = bank.p + bank.right * (49.f + k * 26);
                p.y -= 7.f;
                towers.push_back(scale(translate(mat4(1), p), V(11, 8 + ((k + 4 * i) * 13) % 14, 11)));
            }
            append(std::string("building-skyscraper-") + "abce"[k], 0, towers, "Skyline");
        }
        importCar();
    }
    void draw(Renderer &graphics, Race &r, const Fleet &traffic, Wreckage &crash) {
        list = base;
        mat4 pose = r.car.pose(r.route);
        auto cabin = rotate(rotate(translate(pose, V(0, r.car.bounce, 0)), r.car.roll, V(0, 0, 1)),
                            r.car.pitch, V(1, 0, 0));
        for (auto &part : body) {
            auto m = cabin;
            if (part.wheel) {
                m = translate(pose, part.pivot);
                if (part.wheel >= 3)
                    m = rotate(m, -r.car.steer, V(0, 1, 0));
                m = translate(rotate(m, -r.car.spin, V(1, 0, 0)), -part.pivot);
            }
            auto color = white;
            if (!part.wheel && crash.dent > 0)
                color.a = -(crash.side > 0 ? 2 : 3) - crash.dent;
            list.push_back({part.id, false, m, color,1});
        }
        for (auto &p : crash.pieces)
            list.push_back({fragment, true, scale(crash.physics.pose(p.id).matrix(), V(2)), white,1+uint64_t(p.id)});
        int i = 0;
        for (auto &car : traffic.cars) {
            i++;
            float ds = abs(car.along - r.car.along);
            ds = std::min(ds, r.route.length - ds);
            if (ds > 210)
                continue;
            mat4 m = roadFrame(r.route, car.along, car.lane);
            if (car.speed < 0)
                m = rotate(m, pi<float>(), V(0, 1, 0));
            V colors[] = {{.18, .34, .6}, {1.4, 1.6, 1.9}, {.1, .12, .17}, {1.8, .89, .23}};
            uint64_t id=uint64_t(i)*8;
            list.push_back({15, true, m, vec4(colors[i % 4], -.06),id});
            for (float side : {-1.f, 1.f})
                for (float end : {-1.f, 1.f}) {
                    mat4 w = translate(m, V(side * .86, .36, end * 1.39));
                    list.push_back(
                        {side < 0 ? 16 : 17, true, rotate(w, -abs(car.along) / .366f, V(1, 0, 0)), white,id+(end>0?1:2)});
                }
        }
        graphics.sync(list);
        auto a = r.frame();
        a.sun = normalize(V(-.94f, .155f, .48f));
        graphics.atmosphere(a);
    }
};

struct Director {
    gaze::Project project = gaze::Project::read("Aurelia.gaze");
    gaze::Runtime script;
    int mode = 0;
    void select(int cam) {
        if (cam < 1 || cam > 3 || project.shots.size() != 3)
            throw std::runtime_error("Expected cameras 1..3");
        mode = cam;
        if (!script.compile("local mode=" + std::to_string(cam) + "\n" + project.script))
            throw std::runtime_error(script.messages.back());
    }
    Camera view(const Race &r) {
        auto scene = project;
        scene.shots = {project.shots.at(mode - 1)};
        Camera c = script.evaluate(scene, r.clock).camera;
        if (!script.healthy())
            throw std::runtime_error(script.messages.back());
        auto m = r.car.pose(r.route);
        if (mode == 2)
            m = rotate(rotate(translate(m, V(0, r.car.bounce, 0)), r.car.roll, V(0, 0, 1)), r.car.pitch,
                       V(1, 0, 0));
        c.eye = V(m * vec4(c.eye, 1));
        c.target = V(m * vec4(c.target, 1));
        if (mode == 3) {
            float across = abs(dot(c.eye - V(m[3]), V(m[0])));
            c.eye.y = std::max(c.eye.y, m[3].y + 1.12f + .21f * smoothstep(2.f, 5.f, across));
        }
        if (mode == 1)
            c.fov += r.car.speed * .16f;
        c.eye.y += r.car.impact * .14f * sin(r.clock * 56);
        return c;
    }
};
int main(int argc, char **argv) try {
    int w = 1920, h = 1080, cam = 1, quality = 2;
    float time = 0, start = spawn, wet = .68f;
    fs::path file;
    Climate climate=Sun;
    int waveMode=-1;
    bool vegetation=false;
    bool demo = false, crashTest = false, layeredPaint=false, hybridRoad=false, physicalSky=false;
    for (int i = 1; i < argc; i++) {
        std::string flag = argv[i];
        auto next = [&]() {
            if (++i >= argc)
                throw std::runtime_error("Missing option value");
            return argv[i];
        };
        if (flag == "--size") {
            w = std::stoi(next());
            h = std::stoi(next());
        } else if (flag == "--capture")
            file = fs::absolute(next());
        else if (flag == "--camera")
            cam = std::stoi(next());
        else if (flag == "--seconds")
            time = std::stof(next());
        else if (flag == "--start")
            start = std::stof(next());
        else if (flag == "--rain") {
            climate=Rain;
            wet=1.f;
        } else if (flag == "--snow") {
            climate=Snow;
            wet=0.f;
        } else if (flag == "--physical-sky")
            physicalSky=true;
        else if (flag == "--vegetation")vegetation=true;
        else if (flag == "--water") {
            std::string mode=next();
            if(mode=="optical")waveMode=0;
            else if(mode=="shore")waveMode=1;
            else if(mode=="ocean")waveMode=2;
            else throw std::runtime_error("Expected optical, shore or ocean for --water");
        } else if (flag == "--hybrid-road")
            hybridRoad=true;
        else if (flag == "--layered-paint")
            layeredPaint=true;
        else if (flag == "--quality")
            quality = qualityIndex(next());
        else if (flag == "--demo")
            demo = true;
        else if (flag == "--dry")
            wet = 0;
        else if (flag == "--impact-test")
            crashTest = true;
        else
            throw std::runtime_error("Unknown flag " + flag);
    }
    if (w < 1 || h < 1 || w > 8192 || h > 8192 || !(time >= 0 && time <= 600) || !std::isfinite(start))
        throw std::runtime_error("Size must be 1..8192, capture time 0..600");
    fs::current_path(AURELIA_ROOT);
    Director director;
    director.select(cam);
    Track road("assets/Strada.track");
    Race race(road);
    Fleet fleet;
    Wreckage debris(road);
    auto reset = [&]() {
        race.restart();
        race.clock = 0;
        race.car.along = mod(start, road.length);
        race.car.offset = 2.54f;
        fleet.reset(race.car.along);
        debris.reset();
        if(climate!=Sun)race.weather.preset(climate);
        race.weather.hour = 17.4f;
        race.weather.mist = .038f;
        race.weather.wet = wet;
        if (crashTest)
            race.car.speed = 29;
    };
    reset();
    auto step = [&](Input input) {
        bool was = race.car.impact > 0;
        if (crashTest)
            input = {1, 0, 1, false};
        race.step(demo ? race.assist() : input);
        race.weather.wet = wet;
        fleet.step(race);
        debris.step(race, !was && race.car.impact > 0);
    };
    for (int i = 0; i < int(time * 120); i++)
        step({});
    Scene scene(road);
    if(vegetation) {
        gaze::prepareConifers(scene.data);
        for(auto &b:scene.data.batches) {
            if(b.response!=Response::Brush && b.response!=Response::Meadow)continue;
            float height=0;
            for(const auto &v:b.vertices)height=std::max(height,v.p.y);
            if(height<=0)continue;
            b.foliage={height,b.response==Response::Brush?.051f:.106f};
            b.faces=gaze::Faces::Both;
            b.thickness=.0003f;b.extinction={2980,1310,4340};b.subsurface=.65f;
        }
    }
    Display display;
    display.start(w, h, !file.empty());
    auto graphics = createOpenGL(scene.data, {true, true, quality, true, layeredPaint});
    auto window = display.win;
    auto render = [&]() {
        scene.draw(*graphics, race, fleet, debris);
        Camera camera=director.view(race);
        camera.graphics.physicalSky=physicalSky;
        if(waveMode>=0) {
            camera.graphics.interfaceWater.enabled=true;
            camera.graphics.interfaceWater.waveMode=waveMode;
        }
        camera.graphics.precipitation.enabled=climate!=Sun;
        camera.graphics.precipitation.temperature=climate==Snow?-6.f:10.f;
        if(hybridRoad) {
            camera.graphics.hybridRoad=true;
            camera.graphics.screenReflections=true;
        }
        return graphics->draw(camera, w, h, race.clock);
    };
    Sound sound;
    if (!file.empty()) {
        auto stats = render();
        graphics->save(file);
        std::cout << stats.instances << " visible | " << stats.draws << " draws | speed " << race.car.speed
                  << " | dent " << debris.dent << " | fragments " << debris.pieces.size() << "\n";
        return 0;
    }
    sound.start();
    glfwSetWindowTitle(window, "AURELIA  |  Strada del Lago");
    double last = glfwGetTime(), acc = 0;
    bool c = false, r = false, weather = false;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        auto down = [&](int k) { return glfwGetKey(window, k) == GLFW_PRESS; };
        if (down(GLFW_KEY_ESCAPE))
            break;
        glfwGetFramebufferSize(window, &w, &h);
        if (!w || !h) {
            glfwWaitEvents();
            continue;
        }
        w = std::min(w, 8192);
        h = std::min(h, 8192);
        if (down(GLFW_KEY_C) && !c)
            director.select(director.mode % 3 + 1);
        c = down(GLFW_KEY_C);
        if (down(GLFW_KEY_R) && !r)
            reset();
        r = down(GLFW_KEY_R);
        if (down(GLFW_KEY_T) && !weather)
            wet = wet > 0 ? 0 : .68f;
        weather = down(GLFW_KEY_T);
        double now = glfwGetTime();
        acc = std::min(8.0 * tick, acc + now - last);
        last = now;
        Input input{float(down(GLFW_KEY_W)), float(down(GLFW_KEY_S)),
                    float(down(GLFW_KEY_D) - down(GLFW_KEY_A)), down(GLFW_KEY_SPACE)};
        if (input.turn || input.brake || input.hand || input.gas)
            demo = false;
        while (acc >= tick) {
            step(input);
            acc -= tick;
        }
        sound.update(race, false);
        render();
        graphics->present();
        glfwSwapBuffers(window);
    }
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
}
