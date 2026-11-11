#include "world/DialogueManager.h"
#include "world/Character.h"
#include "core/InputManager.h"
#include "core/AudioManager.h"
#include "gfx/Renderer.h"
#include "ui/Widgets.h"
#include <windows.h>

static const float CHARS_PER_SECOND = 55.0f;

DialogueManager::DialogueManager() : index_(0), shown_(0), active_(false), finished_(false), tag_(0), blipTimer_(0) {}

void DialogueManager::start(const std::vector<DialogueLine>& lines, int tag) {
    setTalking(false);
    lines_ = lines;
    index_ = 0;
    shown_ = 0;
    tag_ = tag;
    active_ = !lines_.empty();
    finished_ = false;
    setTalking(true);
}

void DialogueManager::setTalking(bool on) {
    if (active_ && index_ < lines_.size() && lines_[index_].who) lines_[index_].who->talking = on;
}

void DialogueManager::skipAll() {
    setTalking(false);
    active_ = false;
    finished_ = true;
}

void DialogueManager::update(float dt, InputManager& in, AudioManager* audio) {
    finished_ = false;
    if (!active_) return;
    const DialogueLine& line = lines_[index_];
    float total = (float)line.text.size();
    if (shown_ < total) {
        shown_ += dt * CHARS_PER_SECOND;
        blipTimer_ -= dt;
        if (blipTimer_ <= 0 && audio) { audio->play(SFX_DIALOG); blipTimer_ = 0.09f; }
        if (shown_ >= total && line.who) line.who->talking = false;
    }
    bool advance = in.pressed('E') || in.pressed(VK_RETURN) || in.pressed(VK_SPACE) || in.mouseClicked();
    if (!advance) return;
    if (shown_ < total) {
        shown_ = total;                      // first press: show the whole line
        if (line.who) line.who->talking = false;
        return;
    }
    setTalking(false);
    ++index_;
    shown_ = 0;
    if (index_ >= lines_.size()) {
        active_ = false;
        finished_ = true;
    } else {
        setTalking(true);
    }
}

void DialogueManager::render(Renderer& r, float time) const {
    if (!active_) return;
    const DialogueLine& line = lines_[index_];
    size_t n = (size_t)shown_;
    if (n > line.text.size()) n = line.text.size();
    ui::dialogueBox(r, line.speaker, line.color, line.text.substr(0, n), n >= line.text.size(),
                    time, (int)index_, (int)lines_.size());
}
