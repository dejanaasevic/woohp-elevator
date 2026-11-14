#include <GLFW/glfw3.h>

#include "Player.h"
#include "../elevator/Elevator.h"

#include <cmath>

// -------- elevator cabin boundaries --------
constexpr float CABIN_LEFT = 0.81f;
constexpr float CABIN_RIGHT = 0.95f;
constexpr float FLOOR_OFFSET = 0.03f;
constexpr float HALF_FLOOR = 0.125f;

// -------- player initialization --------
void Player::init(float aspect) {
    width = height * (PLAYER_IMG_WIDTH / PLAYER_IMG_HEIGHT) * aspect;
}

// checks whether the player has reached the elevator call button
bool Player::isAtCallButton() const {
    return !insideElevator && x + width >= PLAYER_RIGHT - 0.01f;
}

// -------- player movement and position update --------
void Player::update(GLFWwindow* window, const Elevator& elevator, float delta) {
    
    // check elevator position and door state
    bool elevatorHere = elevator.isAtFloor(floor);
    bool doorsOpen = elevatorHere && elevator.doorOpenAmount >= 0.9f;

    // determine movement boundaries based on elevator position and player location
    float minX, maxX;
    if (insideElevator) {
        minX = doorsOpen ? PLAYER_LEFT : CABIN_LEFT;
        maxX = CABIN_RIGHT - width;
    }
    else {
        minX = PLAYER_LEFT;
        maxX = doorsOpen ? (CABIN_RIGHT - width) : (PLAYER_RIGHT - width);
    }

    // update walking animation based on actual movement
    float oldX = x;
    float move = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { 
        move -= speed * delta;
        facingLeft = true;
    }

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        move += speed * delta;
        facingLeft = false;
    }

    x += move;
    x = std::fmax(minX, std::fmin(x, maxX));

    // update walking animation based on actual movement
    isWalking = std::fabs(x - oldX) > 0.00001f;
    walkTimer = isWalking ? walkTimer + delta : 0.0f;

    // determine whether the player is inside the elevator
    float centerX = x + width / 2.0f;
    insideElevator = centerX > 0.78f;

    // determine the floor line the player stands on
    float lineY;
    if (insideElevator) {
        floor = elevator.currentFloorIndex;
        lineY = elevator.y - HALF_FLOOR;     // rides with the elevator
    }
    else {
        lineY = getFloorLineY(floor);
    }

    // smoothly adjust player height when entering or leaving the elevator
    float t = std::fmax(0.0f, std::fmin((centerX - 0.74f) / 0.06f, 1.0f));
    y = lineY + FLOOR_OFFSET * t;
}