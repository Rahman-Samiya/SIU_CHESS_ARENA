#include "core/AudioManager.h"
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <algorithm>

static const int SAMPLE_RATE = 22050;

AudioManager::AudioManager() : muted_(false) {}

static void put32(std::vector<char>& v, size_t at, unsigned x) {
    v[at] = (char)(x & 255); v[at + 1] = (char)((x >> 8) & 255);
    v[at + 2] = (char)((x >> 16) & 255); v[at + 3] = (char)((x >> 24) & 255);
}

// Renders a sequence of notes into an 8-bit mono WAV image in memory.
void AudioManager::build(SoundId id, const Note* notes, int n) {
    std::vector<unsigned char> pcm;
    for (int k = 0; k < n; ++k) {
        int count = (int)(notes[k].dur * SAMPLE_RATE);
        for (int i = 0; i < count; ++i) {
            float t = i / (float)SAMPLE_RATE;
            float env = std::min(1.0f, i / 200.0f) * (1.0f - i / (float)count);   // attack + linear decay
            float s;
            float ph = 6.28318f * notes[k].freq * t;
            if (notes[k].wave == 0) s = std::sin(ph);
            else if (notes[k].wave == 1) s = std::sin(ph) > 0 ? 0.6f : -0.6f;
            else s = (std::rand() / (float)RAND_MAX) * 2 - 1;
            float v = 128 + 120 * s * env * notes[k].vol;
            pcm.push_back((unsigned char)std::max(0.0f, std::min(255.0f, v)));
        }
    }
    std::vector<char>& w = wav_[id];
    w.assign(44 + pcm.size(), 0);
    std::memcpy(&w[0], "RIFF", 4);  put32(w, 4, 36 + (unsigned)pcm.size());
    std::memcpy(&w[8], "WAVEfmt ", 8);
    put32(w, 16, 16);                       // fmt chunk size
    w[20] = 1; w[22] = 1;                   // PCM, mono
    put32(w, 24, SAMPLE_RATE); put32(w, 28, SAMPLE_RATE);
    w[32] = 1; w[34] = 8;                   // block align, bits per sample
    std::memcpy(&w[36], "data", 4); put32(w, 40, (unsigned)pcm.size());
    if (!pcm.empty()) std::memcpy(&w[44], &pcm[0], pcm.size());
}

void AudioManager::init() {
    const Note click[]   = { {880, 0.035f, 0.5f, 0} };
    const Note move[]    = { {220, 0.05f, 0.9f, 2}, {180, 0.05f, 0.6f, 0} };
    const Note capture[] = { {300, 0.06f, 1.0f, 2}, {140, 0.12f, 0.8f, 0} };
    const Note check[]   = { {988, 0.09f, 0.7f, 1}, {740, 0.14f, 0.7f, 1} };
    const Note illegal[] = { {150, 0.16f, 0.6f, 1} };
    const Note dialog[]  = { {660, 0.03f, 0.35f, 0} };
    const Note success[] = { {523, 0.10f, 0.7f, 0}, {659, 0.10f, 0.7f, 0}, {784, 0.22f, 0.7f, 0} };
    const Note fanfare[] = { {523, 0.14f, 0.8f, 1}, {523, 0.10f, 0.8f, 1}, {523, 0.10f, 0.8f, 1},
                             {659, 0.28f, 0.8f, 1}, {587, 0.14f, 0.8f, 1}, {659, 0.14f, 0.8f, 1},
                             {784, 0.50f, 0.8f, 1} };
    const Note door[]    = { {120, 0.08f, 0.8f, 2}, {90, 0.12f, 0.6f, 0} };
    build(SFX_CLICK, click, 1);
    build(SFX_MOVE, move, 2);
    build(SFX_CAPTURE, capture, 2);
    build(SFX_CHECK, check, 2);
    build(SFX_ILLEGAL, illegal, 1);
    build(SFX_DIALOG, dialog, 1);
    build(SFX_SUCCESS, success, 3);
    build(SFX_FANFARE, fanfare, 7);
    build(SFX_DOOR, door, 2);
}

void AudioManager::play(SoundId id) {
    if (muted_ || id < 0 || id >= SFX_COUNT || wav_[id].empty()) return;
    PlaySoundA(&wav_[id][0], NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}
