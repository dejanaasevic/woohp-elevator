#pragma once
#include "../configuration/Configuration.h"

struct GLFWwindow;
struct Elevator;

struct Player {
    float height = 0.18f;
    float width = 0.0f;     
    float x = 0.30f;
    float y = getFloorLineY(1);
    float speed = 0.5f;

    bool  facingLeft = false;
    bool  isWalking = false;
    float walkTimer = 0.0f;
    bool  insideElevator = false;
    int   floor = 1;

    void init(float aspect);
    void update(GLFWwindow* window, const Elevator& elevator, float dt);
    bool isAtCallButton() const;
};