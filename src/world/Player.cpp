#include "world/Player.h"
#include "world/CollisionManager.h"
#include "core/InputManager.h"
#include "gfx/Color.h"
#include <windows.h>
#include <cmath>

Player::Player() : frozen(false), index_(0) { setControls(0); }

void Player::setControls(int index) {
    index_ = index;
    if (index == 0) {
        ControlScheme c = { 'W', 'S', 'A', 'D', 'E', "E" };
        controls_ = c;
        labelColor = col::Player1;
    } else {
        ControlScheme c = { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, "Enter" };
        controls_ = c;
        labelColor = col::Player2;
    }
}

void Player::handleInput(InputManager& in, const CollisionManager& cm,
                         const std::vector<Character*>& others, float dt) {
    float dx = 0, dy = 0;
    if (!frozen && !isSeated() && sitAmount() < 0.01f) {
        if (in.down(controls_.left))  dx -= 1;
        if (in.down(controls_.right)) dx += 1;
        if (in.down(controls_.up))    dy -= 1;
        if (in.down(controls_.down))  dy += 1;
    }
    moving = (dx != 0 || dy != 0);
    if (moving) {
        // Normalize so diagonal movement is not faster; vertical motion is
        // slower because the ground is viewed at an angle (perspective).
        float len = std::sqrt(dx * dx + dy * dy);
        dx /= len; dy /= len;
        float v = speed * scale * dt;
        cm.move(*this, dx * v, dy * v * 0.75f, others);
        if (std::fabs(dx) > std::fabs(dy)) facing = dx > 0 ? FACE_RIGHT : FACE_LEFT;
        else facing = dy > 0 ? FACE_DOWN : FACE_UP;
    }
    update(dt);
}

bool Player::interactPressed(const InputManager& in) const {
    return !frozen && in.pressed(controls_.interact);
}

void setupParticipantLooks(Player& p1, Player& p2) {
    p1.setControls(0);
    p1.look = Appearance();
    p1.look.skin = col::rgb(205, 150, 110);
    p1.look.hair = col::rgb(25, 20, 18);
    p1.look.shirt = col::rgb(60, 130, 220);
    p1.look.pants = col::rgb(35, 40, 60);
    p1.look.badgeColor = col::Player1;

    p2.setControls(1);
    p2.look = Appearance();
    p2.look.skin = col::rgb(220, 170, 130);
    p2.look.hair = col::rgb(40, 25, 20);
    p2.look.shirt = col::rgb(200, 60, 80);
    p2.look.pants = col::rgb(60, 45, 70);
    p2.look.female = true;
    p2.look.longHair = true;
    p2.look.dupatta = true;
    p2.look.dupattaColor = col::rgb(250, 210, 120);
    p2.look.badgeColor = col::Player2;
}
