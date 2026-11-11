// ============================================================================
//  Player.h - a keyboard-controlled character.
//  Player 1: W A S D + E      Player 2: Arrow keys + Enter
// ============================================================================
#pragma once
#include "world/Character.h"
#include <vector>

class InputManager;
class CollisionManager;

struct ControlScheme {
    int up, down, left, right, interact;
    const char* interactLabel;     // shown in prompts ("E" / "Enter")
};

class Player : public Character {
public:
    Player();
    void setControls(int index);   // 0 = WASD/E, 1 = arrows/Enter
    // Reads held keys, moves with collision response and updates animation.
    void handleInput(InputManager& in, const CollisionManager& cm,
                     const std::vector<Character*>& others, float dt);
    bool interactPressed(const InputManager& in) const;
    const ControlScheme& controls() const { return controls_; }
    int index() const { return index_; }
    bool frozen;                   // true during cutscenes / dialogue
private:
    ControlScheme controls_;
    int index_;
};

// Creates the default look of the two participants.
void setupParticipantLooks(Player& p1, Player& p2);
