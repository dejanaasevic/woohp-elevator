#include "Player.h"
#include "../elevator/Elevator.h"
#include <GLFW/glfw3.h>
#include <cmath>

constexpr float CABIN_LEFT = 0.81f;
constexpr float CABIN_RIGHT = 0.95f;
constexpr float FLOOR_OFFSET = 0.03f;
constexpr float HALF_FLOOR = 0.125f;

void Player::init(float aspect) {
    width = height * (PLAYER_IMG_W / PLAYER_IMG_H) * aspect;
}

bool Player::isAtCallButton() const {
    return !insideElevator && x + width >= PLAYER_RIGHT - 0.01f;
}

void Player::update(GLFWwindow* window, const Elevator& elevator, float dt) {
    bool elevatorHere = elevator.isAtFloor(floor);
    bool doorsOpen = elevatorHere && elevator.doorOpenAmount >= 0.9f;

    float minX, maxX;
    if (insideElevator) {
        minX = doorsOpen ? PLAYER_LEFT : CABIN_LEFT;
        maxX = CABIN_RIGHT - width;
    }
    else {
        minX = PLAYER_LEFT;
        maxX = doorsOpen ? (CABIN_RIGHT - width) : (PLAYER_RIGHT - width);
    }

    float oldX = x;
    float move = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { move -= speed * dt; facingLeft = true; }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) { move += speed * dt; facingLeft = false; }

    x += move;
    x = std::fmax(minX, std::fmin(x, maxX));

    // walks only if actually moved (not when pushing against an edge)
    isWalking = std::fabs(x - oldX) > 0.00001f;
    walkTimer = isWalking ? walkTimer + dt : 0.0f;

    float centerX = x + width / 2.0f;
    insideElevator = centerX > 0.78f;

    // line the player stands on
    float lineY;
    if (insideElevator) {
        floor = elevator.currentFloorIndex;
        lineY = elevator.y - HALF_FLOOR;     // rides with the elevator
    }
    else {
        lineY = getFloorLineY(floor);
    }

    // smooth step up over the threshold (x from 0.74 to 0.80)
    float t = std::fmax(0.0f, std::fmin((centerX - 0.74f) / 0.06f, 1.0f));
    y = lineY + FLOOR_OFFSET * t;
}