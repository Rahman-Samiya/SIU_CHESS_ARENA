// ============================================================================
//  AudioManager.h - procedurally synthesized sound effects.
//
//  No audio files are needed: at start-up each effect is generated as 8-bit
//  PCM samples (sine/square tones with envelopes) and wrapped in an in-memory
//  WAV header. PlaySound(SND_MEMORY | SND_ASYNC) from winmm plays them without
//  blocking the game loop. Press M in game to mute.
// ============================================================================
#pragma once
#include <vector>

enum SoundId {
    SFX_CLICK = 0,
    SFX_MOVE,
    SFX_CAPTURE,
    SFX_CHECK,
    SFX_ILLEGAL,
    SFX_DIALOG,
    SFX_SUCCESS,
    SFX_FANFARE,
    SFX_DOOR,
    SFX_COUNT
};

class AudioManager {
public:
    AudioManager();
    void init();
    void play(SoundId id);
    void toggleMute() { muted_ = !muted_; }
    bool muted() const { return muted_; }
private:
    struct Note { float freq; float dur; float vol; int wave; };   // wave: 0 sine, 1 square, 2 noise
    void build(SoundId id, const Note* notes, int n);
    std::vector<char> wav_[SFX_COUNT];
    bool muted_;
};
