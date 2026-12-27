#pragma once
#include <atomic>
#include <cmath>
#include <memory>
#ifndef NOMINMAX
#define NOMINMAX
#endif
// Same playback backend as Vesper. The callback has no decoder or file I/O.
#define MA_NO_ENGINE
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_GENERATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

namespace gaze::live {
class Sound {
    std::unique_ptr<ma_device> device;
    std::atomic<float> shot{0}, boom{0}, embers{0};
    unsigned rng = 71321;
    float air = 0, bass = 0, thump = 0, blast = 0, phase = 0, rain = 0;

  public:
    void start() {
        auto cfg = ma_device_config_init(ma_device_type_playback);
        cfg.playback.format = ma_format_f32;
        cfg.playback.channels = 1;
        cfg.sampleRate = 48000;
        cfg.pUserData = this;
        cfg.dataCallback = [](ma_device *d, void *out, const void *, ma_uint32 n) {
            static_cast<Sound *>(d->pUserData)->render(static_cast<float *>(out), n);
        };
        auto audio = std::make_unique<ma_device>();
        if (ma_device_init(nullptr, &cfg, audio.get()) != MA_SUCCESS)
            return;
        if (ma_device_start(audio.get()) != MA_SUCCESS) {
            ma_device_uninit(audio.get());
            return;
        }
        device = std::move(audio);
    }
    ~Sound() {
        if (device)
            ma_device_uninit(device.get());
    }
    void launch() { shot = 1; }
    void impact(float metres) { boom = 1.f / (1.f + metres * .014f); }
    void burn(float level) { embers = level; }
    void render(float *out, unsigned n) {
        if (float s = shot.exchange(0)) {
            thump = s;
            phase = 0;
        }
        if (float b = boom.exchange(0))
            blast = b;
        float fire = embers.load();
        for (unsigned i = 0; i < n; ++i) {
            rng = rng * 1664525u + 1013904223u;
            float white = float(rng >> 8) / 8388608.f - 1;
            air += .13f * (white - air);
            bass += .014f * (air - bass);
            phase += .007f + .02f * thump;
            float pressure = thump * (.53f * std::sin(phase) + .43f * air + thump * .2f * white);
            float crack = blast * (bass * 11 + air * .45f + blast * blast * .33f * white);
            rain *= .96f;
            if (white > .998f)
                rain = 1;
            out[i] =
                .79f * std::tanh(pressure + crack + fire * (.055f * air + rain * .14f * white) + .03f * bass);
            thump *= .99963f;
            blast *= .999937f;
            if (thump < 1.e-6f) {
                thump = 0;
                phase = 0;
            }
            if (blast < 1.e-6f)
                blast = 0;
        }
    }
};
} // namespace gaze::live
