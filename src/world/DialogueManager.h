// ============================================================================
//  DialogueManager.h - queued conversation lines with a typewriter effect.
//
//  start() loads a list of lines; update() reveals characters over time.
//  E / Enter / Space / mouse click first completes the current line, then
//  advances to the next. finishedThisFrame() lets scenes react exactly once
//  when a conversation ends (e.g. open the registration form).
// ============================================================================
#pragma once
#include <string>
#include <vector>

class InputManager;
class AudioManager;
class Renderer;
class Character;

struct DialogueLine {
    std::string speaker;
    std::string text;
    int color;
    Character* who;    // optional: this character animates "talking"
    DialogueLine(const std::string& s, const std::string& t, int c, Character* w = 0)
        : speaker(s), text(t), color(c), who(w) {}
};

class DialogueManager {
public:
    DialogueManager();
    void start(const std::vector<DialogueLine>& lines, int tag = 0);
    void update(float dt, InputManager& in, AudioManager* audio);
    void render(Renderer& r, float time) const;
    bool active() const { return active_; }
    bool finishedThisFrame() const { return finished_; }
    int tag() const { return tag_; }    // identifies which conversation ended
    size_t lineIndex() const { return index_; }
    void skipAll();
private:
    void setTalking(bool on);
    std::vector<DialogueLine> lines_;
    size_t index_;
    float shown_;          // characters revealed
    bool active_, finished_;
    int tag_;
    float blipTimer_;
};
