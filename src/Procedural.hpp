#pragma once
#include "Display.hpp"
#include "ProceduralSound.hpp"
#include "Runtime.hpp"
#include "World.hpp"
#include <lua.hpp>
#include <random>
#include <unordered_map>

// Procedural player. Lua authors a graph of assemblies in metres; the simulation
// owns body handles, so changing one assembly never rebuilds its neighbours.
namespace gaze::live {
using namespace glm;
using physics::Id;
using physics::Pose;
constexpr Id none = ~Id(0);
enum Primitive {
    Box,
    Metal,
    Glass,
    Tubing,
    Drum,
    Orb,
    Leaf,
    Pennant,
    Lamp,
    Ember,
    LED,
    Shard,
    Enamel,
    Signal,
    Count
};

inline Map primitives() {
    Map map;
    map.procedural = true;
    for (int k = 0; k < Count; k++) {
        Batch b;
        b.source = k;
        b.radius = .88f;
        b.roughness = .81f;
        if (k == Metal || k == Tubing || k == Orb) {
            b.metallic = .67f;
            b.roughness = .28f;
        }
        if (k == Glass || k == Shard) {
            b.response = Response::Glass;
            b.roughness = .11f;
            b.metallic = .33f;
        }
        if (k == Enamel) {
            b.coat = .72f;
            b.roughness = .23f;
        }
        if (k == Lamp)
            b.emissive = {3.8, 2.1, .71};
        if (k == Ember)
            b.emissive = {6, .19, .018};
        if (k == LED)
            b.emissive = {.19, 3.8, 2.6};
        if (k == Signal)
            b.emissive = {8, 2.4, .08};
        auto face = [&](V a, V c, V d, V e) {
            uint32_t i = uint32_t(b.vertices.size());
            V n = cross(c - a, d - a);
            if (length(n) < 1e-8f)
                return;
            for (V p : {a, c, d, e})
                b.vertices.push_back({p, normalize(n), {0, 0}});
            b.indices.insert(b.indices.end(), {i, i + 1, i + 2});
            if (e != d)
                b.indices.insert(b.indices.end(), {i, i + 2, i + 3});
        };
        if (k == Leaf) {
            // A folded blade with a high midrib and serrated margins.
            b.center = {0, 0, .5f};
            b.radius = 1.1f;
            auto p = [](int i, float side) {
                float t = i / 10.f;
                return V(side * (.045f + .43f * sin(pi<float>() * t)) * (i % 2 ? .78f : 1.f),
                         .38f * sin(t * 4.4f) - .15f * abs(side), t);
            };
            for (int i = 0; i < 10; i++)
                for (float s : {-1.f, 1.f})
                    face(p(i, 0), p(i, s), p(i + 1, s), p(i + 1, 0));
        } else if (k == Pennant || k == Shard) {
            face({-.5, .5, 0}, {.5, .5, 0}, {-.05, -.5, .05}, {-.05, -.5, .05});
        } else if (k == Orb || k == Tubing || k == Drum || k == Enamel) {
            int n = (k == Enamel ? 8 : 14);
            auto ring = [&](int i, int j) {
                float t = two_pi<float>() * i / n, a = pi<float>() * (j / 8.f - .5f);
                if (k == Enamel) {
                    float x = cos(t + pi<float>() / 8), z = sin(t + pi<float>() / 8);
                    return V(x > 0 ? (x > .5 ? .5 : .43) : (x < -.5 ? -.5 : -.43), j - .5f,
                             z > 0 ? (z > .5 ? .5 : .43) : (z < -.5 ? -.5 : -.43));
                }
                float r = k == Orb ? .5f * cos(a) : .5f;
                return V(r * cos(t), k == Orb ? .5f * sin(a) : j - .5f, r * sin(t));
            };
            for (int i = 0; i < n; i++) {
                for (int j = 0; j < (k == Orb ? 8 : 1); j++) {
                    V a = ring(i, j), c = ring(i, j + 1), d = ring(i + 1, j + 1), e = ring(i + 1, j);
                    if (k == Orb && j == 7)
                        face(a, c, e, e);
                    else
                        face(a, c, d, e);
                }
                if (k != Orb)
                    for (int j : {0, 1})
                        face({0, j - .5f, 0}, ring(i, j), ring(i + 1, j), ring(i + 1, j));
            }
        } else {
            for (int axis = 0; axis < 3; axis++)
                for (float s : {-.5f, .5f}) {
                    V c(0), x(0), y(0);
                    c[axis] = s;
                    x[(axis + 1) % 3] = .5f;
                    y[(axis + 2) % 3] = .5f;
                    face(c - x - y, c + x - y, c + x + y, c - x + y);
                }
        }
        map.batches.push_back(std::move(b));
    }
    return map;
}
inline V linearColor(int c) { return pow(V((c >> 16) & 255, (c >> 8) & 255, c & 255) / 255.f, V(2.2f)); }
inline mat4 model(V p, V size, V degrees = {}) {
    return scale(translate(mat4(1), p) * mat4_cast(quat(radians(degrees))), size);
}
enum Kind {
    Scenery,
    Foundation,
    Wall,
    Window,
    Prop,
    Car,
    Tree,
    Light,
    Vessel,
    Road,
    Weapon,
    Bird,
    Airship,
    Banner,
    Stack,
    Hud
};
struct Part {
    Placement instance;
    float range;
    bool detachable;
};
struct Node {
    Kind kind{};
    Pose origin{};
    V size{}, color{};
    float mass = 0, speed = 0;
    std::vector<int> supports;
    std::vector<Part> parts;
    Id body = none;
    float released = -1;
    bool queued = false;
};
struct Graph {
    std::vector<Node> nodes;
    size_t meshes = 0;
    static float num(lua_State *l, int i) {
        float f = float(luaL_checknumber(l, i));
        if (!std::isfinite(f) || abs(f) > 10000)
            luaL_error(l, "Out of range at argument %d", i);
        return f;
    }
    static V vec(lua_State *l, int i) { return {num(l, i), num(l, i + 1), num(l, i + 2)}; }
    static int call(lua_State *l) {
        auto &g = *static_cast<Graph *>(lua_touserdata(l, lua_upvalueindex(1)));
        int op = int(lua_tointeger(l, lua_upvalueindex(2)));
        if (op == 0) {
            int k = int(luaL_checkinteger(l, 1));
            V p = vec(l, 2), size = vec(l, 6);
            float yaw = num(l, 5), mass = num(l, 10), speed = num(l, 11);
            V color = linearColor(int(luaL_checkinteger(l, 9)));
            if (k < 0 || k > Hud || g.nodes.size() >= 9000 || any(lessThan(size, V(.01f))) || mass <= 0)
                return luaL_error(l, "Invalid assembly");
            g.nodes.push_back({Kind(k), {p, angleAxis(radians(yaw), V(0, 1, 0))}, size, color, mass, speed});
            lua_pushinteger(l, g.nodes.size());
            return 1;
        }
        if (g.nodes.empty())
            return luaL_error(l, "Assembly required");
        auto &node = g.nodes.back();
        if (op == 1) {
            int k = int(luaL_checkinteger(l, 1));
            if (k < 0 || k >= Count || ++g.meshes > 150000)
                return luaL_error(l, "Invalid mesh or scene limit");
            auto size = vec(l, 5);
            if (any(lessThanEqual(size, V(0))))
                return luaL_error(l, "Mesh dimensions must be positive");
            auto t = model(vec(l, 2), size, vec(l, 9));
            auto c = vec4(linearColor(int(luaL_checkinteger(l, 8))), 0);
            float range = num(l, 12);
            node.parts.push_back({{k, true, t, c}, range * range, bool(lua_toboolean(l, 13))});
        } else
            for (int i = 1; i <= lua_gettop(l); i++) {
                int id = int(luaL_checkinteger(l, i));
                if (id <= 0 || size_t(id) >= g.nodes.size())
                    return luaL_error(l, "Support must precede load");
                node.supports.push_back(id - 1);
            }
        return 0;
    }
    void bind(lua_State *l) {
        int op = 0;
        for (auto name : {"assembly", "instance", "supported_by"}) {
            lua_pushlightuserdata(l, this);
            lua_pushinteger(l, op++);
            lua_pushcclosure(l, call, 2);
            lua_setglobal(l, name);
        }
    }
};

enum Phase { Intact, Flying, Settled, Broken };
struct State {
    Pose pose;
    Phase phase = Intact;
};
struct ImageState {
    float time = 0;
    std::vector<State> nodes;
    std::vector<Placement> rubble;
    std::vector<vec4> particles, lights;
};
struct Chunk {
    Id id = none;
    float birth = 0, mass = 0;
    int mesh = 0;
    V size{}, color{};
};
struct Puff {
    V p, v, color;
    float life, ttl, radius, alpha, gravity;
};
struct Burn {
    V p;
    float end;
    int owner;
};
struct Pending {
    int id;
    V center;
    float energy;
    bool collapse;
};
struct Input {
    float forward = 0, right = 0, dx = 0, dy = 0;
    bool sprint = false, fire = false;
    int view = 0;
};
struct Game {
    static constexpr int limit = 224;
    static constexpr float step = 1.f / 120;
    Graph graph;
    Project project;
    physics::World world;
    ImageState frame;
    std::array<Chunk, limit> pool{};
    std::deque<std::pair<Placement, Id>> settled;
    std::vector<Puff> puffs;
    std::deque<Burn> fires;
    std::deque<Pending> pending;
    std::unordered_map<Id, int> index;
    // Replay stores poses and particles only. All frames share immutable mesh data.
    std::vector<ImageState> tape;
    std::mt19937 random{681};
    int destructible = 0;
    int dynamic = 0, broken = 0, peak = 0, view = 1, collapses = 0;
    float time = 0, yaw = 0, pitch = 0, bob = 0, sway = 0, kick = 0, shake = 0, cooldown = 0;
    float replay = 0, impactTime = -5, flash = 0;
    V player{}, hit{}, impactEye{}, rocket{}, direction{};
    float flight = 0;
    double elapsed = 0;
    bool rocketLive = false;
    float rand(float a = -1, float b = 1) { return std::uniform_real_distribution<float>(a, b)(random); }
    V noise() { return V(rand(), rand(), rand()); }
    Id create(Pose pose, V size, float mass, physics::Motion mode,
              physics::Material material = physics::concrete) {
        physics::Body b;
        b.pose = pose;
        b.half = size * .495f;
        b.motion = mode;
        b.mass = mass;
        b.material = material;
        b.ccd = mode == physics::Motion::Dynamic && (mass < 5 || size.y < .24f);
        b.damping = .19f;
        return world.add(b);
    }
    Game(const Project &p, const std::string &module) : project(p) {
        if (p.shots.size() != 3)
            throw std::runtime_error("Three camera shots required");
        Runtime runtime;
        if (!runtime.compile(module + "\n" + p.script, [&](lua_State *l) { graph.bind(l); }))
            throw std::runtime_error(runtime.messages.back());
        runtime.evaluate(p, 0);
        if (!runtime.healthy())
            throw std::runtime_error(runtime.messages.back());
        auto &c = p.shots.front().camera;
        player = c.eye;
        V forward = normalize(c.target - c.eye);
        pitch = asin(forward.y);
        yaw = atan(forward.x, -forward.z);
        for (auto &n : graph.nodes) {
            if (n.kind != Scenery && n.kind != Weapon && n.kind != Bird && n.kind != Airship &&
                n.kind != Hud) {
                if (n.kind != Foundation)
                    destructible++;
                n.body = create(n.origin, n.size, n.mass,
                                n.speed != 0 ? physics::Motion::Kinematic : physics::Motion::Static);
                index[n.body] = int(frame.nodes.size());
            }
            frame.nodes.push_back({n.origin});
        }
        world.optimize();
        std::cout << p.title << " | " << index.size() << " colliders, " << graph.meshes << " instances\n";
    }
    V aim() const { return {sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch)}; }
    void emit(V p, V v, V color, float life, float radius, float opacity, float gravity = 0) {
        if (puffs.size() < 960)
            puffs.push_back({p, v, color, life, life, radius, opacity, gravity});
    }
    void dust(V p, int count) {
        for (int i = 0; i < count; i++)
            emit(p + noise() * .65f, noise() * 2.f + V(0, 1.3, 0), V(.54, .42, .29), rand(.7, 2.1),
                 rand(.6, 2.6), .54f);
    }
    void ignite(V p, int owner = -1) {
        if (fires.size() >= 10)
            fires.pop_front();
        fires.push_back({p, time + rand(12, 24), owner});
    }
    void launch(Id id, float mass, V v, V size) {
        world.impulse(id, v * mass);
        // Torque is integrated during the next fixed step. Scale it by inertia.
        V inertia = (V(dot(size, size)) - size * size) * (mass / 12.f);
        world.torque(id, inertia * (noise() + V(.2, 0, .4)) * (5.2f / step));
    }
    void chip(Pose pose, V size, V color, float mass, V velocity, int mesh = Box) {
        if (dynamic >= limit - 28)
            return; // reserve room for large structures
        auto slot = std::find_if(pool.begin(), pool.end(), [](auto &c) { return c.id == none; });
        if (slot == pool.end())
            return;
        Id id = create(pose, size, mass, physics::Motion::Dynamic,
                       mesh == Shard ? physics::glass : physics::concrete);
        *slot = {id, time, mass, mesh, size, color};
        launch(id, mass, velocity, size);
        dynamic++;
    }
    void park(Chunk &c, Pose pose) {
        world.remove(c.id);
        c.id = none;
        --dynamic;
        if (pose.position.y < -2)
            return;
        // Bake large sleeping pieces back to cheap static collision. Dust-sized
        // pieces keep only their render instance, bounded by the rubble budget.
        Id fixed = length(c.size) > .65f ? create(pose, c.size, c.mass, physics::Motion::Static) : none;
        settled.push_back({{c.mesh, true, scale(pose.matrix(), c.size), vec4(c.color, 0)}, fixed});
        if (settled.size() > 1400) {
            if (settled.front().second != none)
                world.remove(settled.front().second);
            settled.pop_front();
        }
    }
    void eraseBody(Node &n) {
        if (n.body == none)
            return;
        index.erase(n.body);
        world.remove(n.body);
        n.body = none;
    }
    // Split along the two longest local axes. The child boxes tile the original
    // volume before the shock front accelerates them, avoiding overlapping spawns.
    void fracture(int i, V blast, float energy) {
        Node &n = graph.nodes[i];
        auto &s = frame.nodes[i];
        if (s.phase == Broken || n.kind == Foundation)
            return;
        // Under load, keep whole assemblies in the solver until there is
        // capacity for children. Never erase a wall to meet the body budget.
        if (dynamic >= limit - 28 && s.phase != Intact)
            return;
        V v = s.phase == Flying ? world.velocity(n.body) * .42f : V(0);
        if (s.phase == Flying)
            --dynamic;
        eraseBody(n);
        if (s.phase == Intact)
            ++broken;
        s.phase = Broken;
        bool glass = n.kind == Window;
        ivec3 div(2);
        int smallest = n.size.x < n.size.y ? 0 : 1;
        if (n.size.z < n.size[smallest])
            smallest = 2;
        div[smallest] = 1;
        if (glass)
            div = {4, 3, 1};
        if (n.kind == Road)
            div = {3, 1, 3};
        V size = n.size / V(div);
        float mass = n.mass / (div.x * div.y * div.z);
        for (int x = 0; x < div.x; x++)
            for (int y = 0; y < div.y; y++)
                for (int z = 0; z < div.z; z++) {
                    V local = (V(x, y, z) + .5f) * size - n.size * .5f;
                    Pose pose = {s.pose.position + s.pose.rotation * local, s.pose.rotation};
                    V dir = normalize(pose.position - blast + noise() * .28f + V(0, .35, 0));
                    V vel = v + dir * energy + V(0, energy * .54f, 0) + noise() * (glass ? 5.f : 1.75f);
                    V tint = n.color * rand(.62f, 1.14f);
                    chip(pose, size * rand(.67, .96), tint, mass, vel, glass ? Shard : Box);
                }
        if (!glass)
            dust(s.pose.position, 4);
        if (n.kind == Vessel || n.kind == Car)
            ignite(s.pose.position);
    }
    void release(int i, V blast, float energy, bool collapse) {
        auto &s = frame.nodes[i];
        auto &n = graph.nodes[i];
        if (s.phase != Intact || n.queued)
            return;
        if (dynamic >= limit) {
            n.queued = true;
            pending.push_back({i, blast, energy, collapse});
            return;
        }
        V p = s.pose.position;
        if (dynamic < limit - 28 && (n.kind == Window || n.kind == Road ||
                                     (!collapse && (n.kind == Wall || n.kind == Prop || n.kind == Stack)))) {
            fracture(i, blast, energy);
            return;
        }
        ++broken;
        ++dynamic;
        eraseBody(n);
        s.phase = Flying;
        n.released = time;
        n.body = create(s.pose, n.size, n.mass, physics::Motion::Dynamic,
                        n.kind == Tree ? physics::wood : physics::steel);
        index[n.body] = i;
        V dir = normalize(p - blast + V(0, .8, 0) + noise() * .3f);
        V vel = dir * energy + V(0, .52f * energy, 0) + s.pose.rotation * V(0, 0, n.speed);
        if (collapse) {
            vel = noise() * .65f;
            vel.y = -1;
            collapses++;
        }
        launch(n.body, n.mass, vel, n.size);
        if (n.kind == Car) {
            world.torque(n.body, s.pose.rotation * V(0, 0, n.mass * 440.f));
            ignite(p, i);
        }
        if (n.kind == Vessel)
            ignite(p, i);
        for (auto &a : n.parts)
            if (a.detachable) {
                V q = V(s.pose.matrix() * a.instance.world[3]);
                V extent(length(V(a.instance.world[0])), length(V(a.instance.world[1])),
                         length(V(a.instance.world[2])));
                bool glass = a.instance.source == Glass;
                for (int j = 0; j < (glass ? 5 : 1); j++)
                    chip({q + noise() * .25f, s.pose.rotation},
                         glass ? V(.18, .22, .036) : max(extent * .65f, V(.05f)), V(a.instance.color),
                         glass ? .24f : 3.f, vel + noise() * 4.f, glass ? Shard : a.instance.source);
            }
    }
    void supports() {
        // Supports are topologically ordered at authoring time. An intact lintel
        // can bridge one missing pier. Long spans require at least half the piers.
        for (int i = 0; i < int(graph.nodes.size()); i++) {
            auto &n = graph.nodes[i];
            if (frame.nodes[i].phase != Intact || n.supports.empty())
                continue;
            int left = 0;
            for (int b : n.supports)
                left += frame.nodes[b].phase == Intact && !graph.nodes[b].queued;
            if (2 * left < int(n.supports.size()))
                release(i, n.origin.position, 0, true);
        }
    }
    void impact(V p, Id struck) {
        hit = p;
        impactTime = time;
        impactEye = player;
        tape.clear();
        shake = .26f;
        flash = 1;
        for (auto &c : pool)
            if (c.id != none) {
                V d = world.pose(c.id).position - p;
                if (length(d) < 8)
                    world.impulse(c.id, c.mass * (8.f - length(d)) * normalize(d + V(0, .8, 0)));
            }
        auto ids = world.overlap(p, 7.6f);
        if (struck != none)
            ids.insert(ids.begin(), struck);
        for (Id id : ids) {
            auto it = index.find(id);
            if (it == index.end())
                continue;
            int i = it->second;
            auto &n = graph.nodes[i];
            auto &s = frame.nodes[i];
            V q = inverse(s.pose.rotation) * (p - s.pose.position);
            float d = length(max(abs(q) - n.size * .5f, V(0)));
            float range = n.kind == Window ? 7.6f : n.kind == Road ? 1.45f : n.kind == Wall ? 3.15f : 5.7f;
            if (n.kind == Foundation || (d > range && id != struck))
                continue;
            float energy = 3.4f + 8.7f * std::max(0.f, 1.f - d / range);
            if (s.phase == Intact)
                release(i, p, energy, false);
            else if (s.phase != Broken)
                fracture(i, p, energy);
        }
        supports();
        // A subsequent strike can dislodge substantial pieces of cooled rubble.
        for (auto it = settled.begin(); it != settled.end() && dynamic < limit - 28;) {
            auto &[a, id] = *it;
            V pos(a.world[3]);
            float d = distance(pos, p);
            if (id == none || d > 4.f) {
                ++it;
                continue;
            }
            V size(length(V(a.world[0])), length(V(a.world[1])), length(V(a.world[2])));
            auto basis = mat3(a.world);
            for (int j = 0; j < 3; j++)
                basis[j] /= size[j];
            world.remove(id);
            chip({pos, quat_cast(basis)}, size, V(a.color), std::max(1.f, size.x * size.y * size.z * 65),
                 normalize(pos - p + V(0, 1.2, 0)) * (9.f - d), a.source);
            it = settled.erase(it);
        }
        // Ground strikes and misses against bedrock also throw real ejecta.
        for (int j = 0; j < 12; j++)
            chip({p + noise() * .3f + V(0, .35, 0)}, V(rand(.09, .26)), V(.12, .09, .07), 1,
                 noise() * 10.f + V(0, 7, 0));
        for (int j = 0; j < 64; j++)
            emit(p, noise() * 12.f + V(0, 4, 0), V(14, 3, .13), rand(.26, 1.15), rand(.045, .15), 1, -16);
        for (int j = 0; j < 28; j++)
            emit(p + noise() * .68f, noise() * 4.f + V(0, 3.8, 0), V(6, rand(.22, 1.8), .025), rand(.21, .6),
                 rand(.85, 2.2), .9);
        for (int j = 0; j < 36; j++)
            emit(p + noise(), noise() * 2.f + V(0, 4, 0), V(.055, .042, .038), rand(1.7, 3.65), rand(1.5, 4),
                 .84);
        dust(p, 42);
        if (struck != none) {
            float ground = 1;
            world.ray(p + V(0, .35, 0), V(0, -32, 0), ground);
            if (ground <= 1)
                ignite(p + V(0, .43f - 32 * ground, 0));
        }
        std::cout << "Impact " << p.x << " " << p.y << " " << p.z << " | " << broken << " damaged, "
                  << collapses << " unsupported\n";
    }

    void effects() {
        frame.particles.clear();
        frame.lights.clear();
        auto sprite = [&](V p, float r, V color, float a) {
            frame.particles.emplace_back(p, -r);
            frame.particles.emplace_back(color, a);
        };
        float t = time - impactTime;
        if (t < .44f) {
            frame.lights.emplace_back(hit + V(0, .82, 0), 185.f * flash);
            for (int i = 0; i < 80; i++) {
                float a = i * two_pi<float>() / 80;
                sprite(hit + V(cos(a), 0, sin(a)) * (t * 17.f) + V(0, .1, 0), .24f + t, V(2, 1.3, .7),
                       .55f * flash);
            }
        }
        std::erase_if(fires, [&](auto &f) { return time >= f.end; });
        for (auto &f : fires) {
            if (f.owner >= 0) {
                auto &state = frame.nodes[f.owner];
                f.p = state.pose.position + V(0, .52f, 0);
                if (state.phase == Broken)
                    f.end = time;
            }
            if (rand() < -.45f) {
                emit(f.p + noise() * .3f, V(.42, rand(1.7, 3), 0), V(6, rand(.3, 1.7), .04), rand(.29, .72),
                     rand(.32, .94), .98);
                if (rand() > .36f)
                    emit(f.p + V(0, .94, 0), V(.7, rand(1.4, 2.4), .15) + noise() * .45f, V(.067, .056, .053),
                         3.8, 1.45, .64);
            }
            frame.lights.emplace_back(f.p + V(0, .55, 0), rand(4, 8));
        }
        if (rocketLive) {
            sprite(rocket, .22, V(10, 4, .26), 1);
            emit(rocket, noise() * .3f, V(.68, .57, .45), .36, .32, .33);
        }
        for (auto &p : puffs) {
            p.life -= step;
            p.v.y += step * p.gravity;
            p.p += step * p.v;
            float a = glm::max(0.f, p.life / p.ttl);
            sprite(p.p, p.radius * (1.2f - a * .7f), p.color, p.alpha * sqrt(a));
        }
        std::erase_if(puffs, [](auto &p) { return p.life <= 0; });
    }
    void tick() {
        elapsed += 1.0 / 120.0;
        time = float(elapsed);
        flash *= .93f;
        shake *= .94f;
        kick *= .93f;
        cooldown -= step;
        sway *= .89f;
        if (rocketLive) {
            float f = 1;
            V d = direction * step * 106.f;
            Id id = world.sweep(rocket, d, .084f, f);
            rocket += d * f;
            flight += step;
            if (id != none || flight > 1.35f) {
                rocketLive = false;
                impact(rocket, id);
            }
        }
        for (int i = 0; i < int(graph.nodes.size()); i++) {
            auto &n = graph.nodes[i];
            auto &s = frame.nodes[i];
            if (s.phase != Intact || !n.speed)
                continue;
            V axis = n.origin.rotation * V(0, 0, 1);
            float extent = n.kind == Car ? 53.f : 85.f;
            float offset = dot(n.origin.position, axis);
            s.pose.position = n.origin.position +
                              axis * (mod(n.speed * time + offset + extent, extent * 2) - extent - offset);
            if (n.kind == Bird)
                s.pose.position.y += sin(time * 2.7f + i) * .72f;
            if (n.body != none) {
                if (distance(world.pose(n.body).position, s.pose.position) > 3) {
                    eraseBody(n);
                    n.body = create(s.pose, n.size, n.mass, physics::Motion::Kinematic);
                    index[n.body] = i;
                } else
                    world.move(n.body, s.pose, step);
            }
        }
        peak = std::max(peak, dynamic);
        world.step(step);
        bool changed = false;
        for (auto &e : world.contacts())
            if (e.phase == physics::Contact::Enter && e.speed > 6.2f) {
                for (auto id : {e.a, e.b}) {
                    if (!index.contains(id))
                        continue;
                    int i = index.at(id);
                    auto &n = graph.nodes[i];
                    auto &s = frame.nodes[i];
                    if (s.phase == Flying && time - n.released > .18f &&
                        (n.kind == Wall || n.kind == Stack || n.kind == Prop)) {
                        s.pose = world.pose(id);
                        fracture(i, s.pose.position - V(0, .55, 0), 1.25f);
                        changed = true;
                    }
                }
            }
        for (int i = 0; i < int(graph.nodes.size()); i++) {
            auto &s = frame.nodes[i];
            if (s.phase != Flying)
                continue;
            Node &n = graph.nodes[i];
            s.pose = world.pose(n.body);
            if (!world.active(n.body) || s.pose.position.y < -4 ||
                (time - n.released > 14 && length(world.velocity(n.body)) < .24f)) {
                eraseBody(n);
                --dynamic;
                if (s.pose.position.y < -4)
                    s.phase = Broken;
                else {
                    s.phase = Settled;
                    n.body = create(s.pose, n.size, n.mass, physics::Motion::Static);
                    index[n.body] = i;
                }
                changed = true;
            }
        }
        for (auto &c : pool)
            if (c.id != none) {
                auto pose = world.pose(c.id);
                if (!world.active(c.id) || pose.position.y < -3 ||
                    (time - c.birth > 8 && length(world.velocity(c.id)) < .45f))
                    park(c, pose);
            }
        while (dynamic < limit && !pending.empty()) {
            auto job = pending.front();
            pending.pop_front();
            graph.nodes[job.id].queued = false;
            release(job.id, job.center, job.energy, job.collapse);
        }
        if (changed)
            supports();
        effects();
        frame.time = time;
        if (time - impactTime < 2.2f && (tape.empty() || time - tape.back().time >= step * 1.9f)) {
            rubble();
            tape.push_back(frame);
        }
    }
    void rubble() {
        frame.rubble.clear();
        for (auto &s : settled)
            frame.rubble.push_back(s.first);
        for (auto &c : pool)
            if (c.id != none)
                frame.rubble.push_back(
                    {c.mesh, true, scale(world.pose(c.id).matrix(), c.size), vec4(c.color, 0)});
    }
    void control(Input in, float dt) {
        if (in.view) {
            view = in.view;
            if (view == 2)
                replay = 0;
        }
        if (view == 2 && !tape.empty()) {
            replay += dt * .56f;
            return;
        }
        if (view != 1)
            return;
        yaw += in.dx * .002f;
        pitch = glm::clamp(pitch - in.dy * .002f, -1.47f, 1.47f);
        sway = glm::clamp(sway - in.dx * .00048f, -.044f, .044f);
        V front(sin(yaw), 0, -cos(yaw)), right(cos(yaw), 0, sin(yaw));
        V move = front * in.forward + right * in.right;
        float stride = dt * (in.sprint ? 8.6f : 4.7f);
        move *= stride / std::max(1.f, length(move));
        for (auto axis : {0, 2})
            if (abs(move[axis]) > .00001f) {
                V d(0);
                d[axis] = move[axis];
                bool clear = true;
                for (float h : {-.04f, -.69f, -1.18f}) {
                    float f = 1;
                    if (world.sweep(player + V(0, h, 0), d, .29f, f) != none) {
                        clear = false;
                        break;
                    }
                }
                if (clear) {
                    player += d;
                    bob += abs(move[axis]) * 2.05f;
                }
            }
        player = glm::clamp(player, V(-48, 1.76, -48), V(48, 1.76, 48));
        if (in.fire && cooldown <= 0 && !rocketLive) {
            kick = 1;
            shake = .055f;
            cooldown = .86f;
            rocket = player;
            direction = aim();
            flight = 0;
            rocketLive = true;
        }
    }
    const ImageState &snapshot() {
        if (view == 2 && !tape.empty()) {
            float t = mod(replay, std::max(.05f, tape.back().time - tape.front().time + .31f));
            return tape[std::min(tape.size() - 1, size_t(t * 60))];
        }
        rubble();
        return frame;
    }
    Camera camera(const ImageState &f) const {
        Camera c = project.shots[view - 1].camera;
        float t = f.time;
        V rattle(sin(t * 124), cos(t * 163), sin(t * 187));
        if (view == 1) {
            c.eye = player + V(0, sin(bob) * .029, 0) + rattle * shake * .42f;
            c.target = c.eye + aim() + V(0, kick * .084, 0) + rattle * (shake * .16f);
            c.fov += kick * 3 + flash * 2;
            c.grade.exposure += flash * .64f;
        } else if (view == 2 && !tape.empty()) {
            float age = t - impactTime;
            V back = normalize(impactEye - hit + V(0, .01, 0));
            V side = normalize(cross(back, V(0, 1, 0)) + V(.001, 0, 0));
            V offset = back * 11.f + side * (4.f - age * 2.7f) + V(0, 3.8, 0);
            float frac;
            world.ray(hit + back * .55f, offset, frac);
            c.eye = hit + offset * glm::clamp(frac - .06f, .38f, 1.f) + rattle * exp(-age * 5) * .24f;
            c.eye.y = std::max(1.55f, c.eye.y);
            c.target = hit + V(0, .68f + age * .48f, 0);
            c.fov += exp(-age * 6) * 7;
        } else if (view == 3) {
            c.eye = c.target + V(rotate(mat4(1), t * .065f, V(0, 1, 0)) * vec4(c.eye - c.target, 0));
        }
        return c;
    }
    std::vector<Placement> list;
    std::vector<vec4> drawLights;
    void compose(const ImageState &f, const Camera &cam, float aspect) {
        list.clear();
        drawLights = f.lights;
        mat4 inv = inverse(lookAt(cam.eye, cam.target, V(0, 1, 0)));
        float pixel = .1f * tan(radians(cam.fov * .5f)) / 360;
        mat4 hud = inv * scale(mat4(1), V(pixel));
        for (int i = 0; i < int(graph.nodes.size()); i++) {
            auto &s = f.nodes[i];
            auto &n = graph.nodes[i];
            if (s.phase == Broken)
                continue;
            mat4 root = s.pose.matrix();
            V delta = s.pose.position - cam.eye;
            float d = dot(delta, delta);
            if (n.kind == Hud) {
                if (view != 1)
                    continue;
                root = hud * translate(mat4(1), V(s.pose.position.x * 360 * aspect, 360, -.10f / pixel));
                d = 0;
            }
            if (n.kind == Weapon) {
                if (view != 1)
                    continue;
                // Compress the camera-space model into the player's clearance.
                root = inv * scale(mat4(1), V(.29f)) *
                       translate(mat4(1), V(.438f * std::min(1.f, aspect / 1.6f) + sway + .012f * sin(bob),
                                            -.418f + .009f * cos(bob * 2), kick * .106f - .168f)) *
                       rotate(mat4(1), kick * .15f, V(1, 0, 0));
                d = 0;
                if (kick > .42f) {
                    // Local muzzle and radial jets follow the recoiling barrel.
                    auto muzzle = root * translate(mat4(1), V(0, 0, -1.37f));
                    drawLights.insert(drawLights.begin(), vec4(V(muzzle[3]), kick * .95f));
                    list.push_back({Signal, true, scale(muzzle, V(.47, .47, .72) * kick), vec4(1, 1, 1, 0)});
                    for (int j = 0; j < 7; j++) {
                        float angle = j * two_pi<float>() / 7 + kick;
                        auto ray = rotate(muzzle, angle, V(0, 0, 1)) *
                                   model({0, .29f * kick, -.085}, {.072, .45f * kick, .115}, {-27, 0, 0});
                        list.push_back({Lamp, true, ray, vec4(1, 1, 1, 0)});
                    }
                }
            }
            if (n.kind == Bird)
                root = rotate(root, sin(f.time * 2 + i) * .26f, V(0, 0, 1));
            if (n.kind == Banner && s.phase == Intact)
                root = rotate(root, sin(f.time * 2 + i) * .17f, V(1, 0, 0));
            for (auto &part : n.parts) {
                if (d > part.range || (s.phase != Intact && part.detachable))
                    continue;
                auto a = part.instance;
                a.world = root * a.world;
                if (n.kind == Hud)
                    a.color.w = -10;
                if (n.kind == Weapon && a.source == LED && part.detachable &&
                    cooldown > .05f + part.instance.world[3].x * 6 + .35f)
                    a.source = Metal;
                if (s.phase != Intact && (n.kind == Car || n.kind == Vessel))
                    a.color *= .37f;
                list.push_back(a);
            }
        }
        list.insert(list.end(), f.rubble.begin(), f.rubble.end());
        if (view == 1) {
            auto overlay = [&](float x, float y, float w, float h, int color, bool back = false) {
                float depth = back ? .101f : .1f;
                list.push_back({Box, true, hud * model({x, y, -depth / pixel}, {w, h, .1}),
                                vec4(linearColor(color), -10)});
            };
            float fill = 166.f * broken / std::max(1, destructible);
            if (fill > .1f)
                overlay(360 * aspect - 202 + fill * .5f, 294, fill, 4, 0xffaf29);
            for (int i : {-1, 1}) {
                float a = 9 + kick * 9;
                overlay(a * i, 0, 9, 4, 0x18202d, true);
                overlay(0, a * i, 4, 9, 0x18202d, true);
                overlay(a * i, 0, 7, 2, 0xffffef);
                overlay(0, a * i, 2, 7, 0xffffef);
            }
        }
    }
};
} // namespace gaze::live

namespace gaze {
inline int playProcedural(const Project &project, const fs::path &path, const fs::path &capture,
                          Settings settings, int width, int height, int view, float seconds, float fireAt) {
    if (view < 1 || view > 3 || !std::isfinite(fireAt) || fireAt > 120 || !std::isfinite(seconds) ||
        seconds < 0 || seconds > 120)
        throw std::runtime_error("Expected --view 1..3 and --seconds 0..120");
    auto module = readText(path.parent_path().parent_path() / "scripts" / (path.stem().string() + ".lua"));
    auto game = std::make_unique<live::Game>(project, module);
    Display display;
    bool offline = !capture.empty();
    display.start(width, height, offline);
    auto renderer = createOpenGL(live::primitives(), settings);
    auto w = display.win;
    double x = 0, y = 0, last = 0, acc = 0;
    live::Sound sound;
    bool reset = false, trigger = false;
    if (!offline) {
        sound.start();
        glfwSetWindowTitle(w, project.title.c_str());
        glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        glfwGetCursorPos(w, &x, &y);
        last = glfwGetTime();
        game->view = view;
    } else {
        for (int i = 0; i < int(std::round(seconds * 120)); i++) {
            live::Input in;
            in.fire = fireAt >= 0 && i == int(std::round(fireAt * 120));
            game->control(in, game->step);
            game->tick();
        }
        game->view = view;
        game->replay = std::min(.68f, game->time - game->impactTime);
    }
    do {
        if (!offline) {
            glfwPollEvents();
            auto key = [&](int k) { return glfwGetKey(w, k) == GLFW_PRESS; };
            if (key(GLFW_KEY_ESCAPE))
                break;
            glfwGetFramebufferSize(w, &width, &height);
            if (width < 1 || height < 1) {
                glfwWaitEvents();
                continue;
            }
            width = std::min(width, 8192);
            height = std::min(height, 8192);
            if (key(GLFW_KEY_R) && !reset) {
                game.reset();
                game = std::make_unique<live::Game>(project, module);
                acc = 0;
            }
            reset = key(GLFW_KEY_R);
            double now = glfwGetTime(), mx, my;
            float dt = float(std::min(.075, now - last));
            last = now;
            glfwGetCursorPos(w, &mx, &my);
            live::Input in;
            in.dx = float(mx - x);
            in.dy = float(my - y);
            x = mx;
            y = my;
            in.forward = float(key(GLFW_KEY_W) - key(GLFW_KEY_S));
            in.right = float(key(GLFW_KEY_D) - key(GLFW_KEY_A));
            in.sprint = key(GLFW_KEY_LEFT_SHIFT) || key(GLFW_KEY_RIGHT_SHIFT);
            bool pressed = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            in.fire = pressed && !trigger;
            trigger = pressed;
            for (int k = 1; k <= 3; k++)
                if (key(GLFW_KEY_0 + k) && game->view != k)
                    in.view = k;
            bool canFire = game->cooldown <= 0 && !game->rocketLive;
            float previousImpact = game->impactTime;
            game->control(in, dt);
            if (canFire && game->rocketLive)
                sound.launch();
            if (game->view != 2 || game->tape.empty() || game->time - game->impactTime < 2.2f) {
                acc += dt;
                while (acc >= game->step) {
                    game->tick();
                    acc -= game->step;
                }
            }
            if (previousImpact != game->impactTime)
                sound.impact(distance(game->player, game->hit));
            float burn = 0;
            for (auto &fire : game->fires)
                burn = std::max(burn, 1.f / (1.f + .25f * distance(game->player, fire.p)));
            sound.burn(game->view == 2 ? 0.f : burn);
        }
        auto &f = game->snapshot();
        auto cam = game->camera(f);
        game->compose(f, cam, float(width) / height);
        Atmosphere atm;
        atm.sun = sunAt(cam.sky.hour);
        atm.mist = cam.sky.fog;
        if(cam.graphics.precipitation.enabled) {
            atm.rain=cam.sky.rain;
            atm.snow=cam.sky.snow;
            atm.wet=cam.sky.wet;
            atm.cover=cam.sky.cover;
        }
        atm.car = cam.eye;
        atm.heading = normalize(cam.target - cam.eye);
        atm.particles = f.particles;
        atm.flashes = game->drawLights;
        renderer->atmosphere(atm);
        renderer->sync(game->list);
        auto stats = renderer->draw(cam, width, height, f.time);
        if (offline) {
            renderer->save(capture);
            std::cout << stats.instances << " visible in " << stats.draws << " draws, peak " << game->peak
                      << " dynamic, " << game->settled.size() << " settled, " << game->tape.size()
                      << " replay samples\n";
            break;
        }
        renderer->present();
        glfwSwapBuffers(w);
    } while (!glfwWindowShouldClose(w));
    return 0;
}
} // namespace gaze
