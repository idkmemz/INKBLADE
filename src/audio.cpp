#include "audio.hpp"
#include "types.hpp"

#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif

namespace ink {

namespace {
constexpr int SAMPLE_RATE = 22050;
constexpr int NUM_SLOTS = 8;

struct SoundBank {
    HWAVEOUT hWaveOut = nullptr;
    std::array<std::vector<int16_t>, static_cast<size_t>(12)> buffers;
    std::array<WAVEHDR, NUM_SLOTS> headers{};
    std::array<std::vector<int16_t>, NUM_SLOTS> activeCopy{};
    int nextSlot = 0;
};

SoundBank g_bank;

std::vector<int16_t> synthTone(float f0, float f1, float dur, float amp, bool saw, bool addNoise) {
    int n = static_cast<int>(dur * SAMPLE_RATE);
    std::vector<int16_t> pcm(n);
    float phase = 0.0f;
    uint32_t rng = 1234567u;
    for (int i = 0; i < n; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(n);
        float freq = f0 + (f1 - f0) * t;
        phase += 2.0f * PI * freq / SAMPLE_RATE;
        float env = (1.0f - t) * (1.0f - t);
        float s = saw ? (2.0f * (phase / (2.0f * PI) - std::floor(phase / (2.0f * PI) + 0.5f)))
                      : std::sin(phase);
        if (addNoise) {
            rng = rng * 1664525u + 1013904223u;
            float nval = (static_cast<float>((rng >> 16) & 0xFFFF) / 32768.0f) - 1.0f;
            s = s * 0.55f + nval * 0.45f;
        }
        float val = clampf(s * env * amp, -0.95f, 0.95f);
        pcm[i] = static_cast<int16_t>(val * 32767.0f);
    }
    return pcm;
}
} // namespace

AudioSystem::AudioSystem() = default;
AudioSystem::~AudioSystem() { shutdown(); }

void AudioSystem::init() {
    if (initialized_) return;
    WAVEFORMATEX wf{};
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 1;
    wf.nSamplesPerSec = SAMPLE_RATE;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 2;
    wf.nAvgBytesPerSec = SAMPLE_RATE * 2;

    if (waveOutOpen(&g_bank.hWaveOut, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        g_bank.hWaveOut = nullptr;
        return;
    }

    g_bank.buffers[static_cast<int>(SfxId::Slash)]     = synthTone(360.f, 110.f, 0.09f, 0.22f, true, true);
    g_bank.buffers[static_cast<int>(SfxId::Shoot)]     = synthTone(540.f, 180.f, 0.09f, 0.20f, false, false);
    g_bank.buffers[static_cast<int>(SfxId::Magic)]     = synthTone(620.f, 960.f, 0.12f, 0.18f, false, false);
    g_bank.buffers[static_cast<int>(SfxId::Hit)]       = synthTone(180.f, 65.f,  0.07f, 0.26f, false, true);
    g_bank.buffers[static_cast<int>(SfxId::Crit)]      = synthTone(740.f, 320.f, 0.12f, 0.30f, true, true);
    g_bank.buffers[static_cast<int>(SfxId::Kill)]      = synthTone(290.f, 580.f, 0.10f, 0.20f, false, false);
    g_bank.buffers[static_cast<int>(SfxId::Dash)]      = synthTone(420.f, 200.f, 0.10f, 0.18f, false, true);
    g_bank.buffers[static_cast<int>(SfxId::Hurt)]      = synthTone(150.f, 55.f,  0.18f, 0.34f, true, true);
    g_bank.buffers[static_cast<int>(SfxId::Explosion)] = synthTone(120.f, 32.f,  0.28f, 0.36f, true, true);
    g_bank.buffers[static_cast<int>(SfxId::WaveClear)] = synthTone(440.f, 660.f, 0.28f, 0.22f, false, false);
    g_bank.buffers[static_cast<int>(SfxId::Pick)]      = synthTone(520.f, 780.f, 0.09f, 0.18f, false, false);
    g_bank.buffers[static_cast<int>(SfxId::BossWarn)]  = synthTone(110.f, 80.f,  0.42f, 0.32f, true, false);

    initialized_ = true;
}

void AudioSystem::shutdown() {
    if (!initialized_) return;
    if (g_bank.hWaveOut) {
        waveOutReset(g_bank.hWaveOut);
        for (int i = 0; i < NUM_SLOTS; ++i) {
            if (g_bank.headers[i].dwFlags & WHDR_PREPARED) {
                waveOutUnprepareHeader(g_bank.hWaveOut, &g_bank.headers[i], sizeof(WAVEHDR));
            }
        }
        waveOutClose(g_bank.hWaveOut);
        g_bank.hWaveOut = nullptr;
    }
    initialized_ = false;
}

void AudioSystem::play(SfxId id) {
    if (muted_ || !initialized_ || !g_bank.hWaveOut) return;
    const auto& src = g_bank.buffers[static_cast<int>(id)];
    if (src.empty()) return;

    int slot = g_bank.nextSlot;
    g_bank.nextSlot = (g_bank.nextSlot + 1) % NUM_SLOTS;

    WAVEHDR& hdr = g_bank.headers[slot];
    if (hdr.dwFlags & WHDR_PREPARED) {
        if (!(hdr.dwFlags & WHDR_DONE)) {
            return; // slot still playing; skip gently
        }
        waveOutUnprepareHeader(g_bank.hWaveOut, &hdr, sizeof(WAVEHDR));
    }

    g_bank.activeCopy[slot] = src;
    hdr = {};
    hdr.lpData = reinterpret_cast<LPSTR>(g_bank.activeCopy[slot].data());
    hdr.dwBufferLength = static_cast<DWORD>(g_bank.activeCopy[slot].size() * sizeof(int16_t));
    if (waveOutPrepareHeader(g_bank.hWaveOut, &hdr, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
        waveOutWrite(g_bank.hWaveOut, &hdr, sizeof(WAVEHDR));
    }
}

void AudioSystem::slash()     { play(SfxId::Slash); }
void AudioSystem::shoot()     { play(SfxId::Shoot); }
void AudioSystem::magic()     { play(SfxId::Magic); }
void AudioSystem::hit(bool c) { play(c ? SfxId::Crit : SfxId::Hit); }
void AudioSystem::kill()      { play(SfxId::Kill); }
void AudioSystem::dash()      { play(SfxId::Dash); }
void AudioSystem::hurt()      { play(SfxId::Hurt); }
void AudioSystem::explosion() { play(SfxId::Explosion); }
void AudioSystem::waveClear() { play(SfxId::WaveClear); }
void AudioSystem::pick()      { play(SfxId::Pick); }
void AudioSystem::bossWarn()  { play(SfxId::BossWarn); }

} // namespace ink
