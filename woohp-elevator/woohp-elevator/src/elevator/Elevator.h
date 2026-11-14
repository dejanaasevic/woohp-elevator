#pragma once
#include <string>

#include "../configuration/Configuration.h"

struct Elevator {
    // -------- button states --------
    bool floorSelected[FLOOR_COUNT] = { false };
    bool controlButtonActive[CONTROL_BUTTON_COUNT] = { false };

    // -------- position and movement --------
    int   currentFloorIndex = 2;
    int   targetFloorIndex = 2;
    float y = FLOOR_HEIGHT[2];
    float speed = 0.4f;

    // -------- state and direction --------
    ElevatorState state = IDLE;
    Direction direction = NONE;

    // -------- door animation and timing --------
    float doorTimer = 0.0f;
    float doorTimerLimit = 5.0f;
    bool  timerExtend = false;
    float doorOpenAmount = 0.0f;
    float doorSpeed = 2.0f;

    // -------- elevator functions --------
    void update(float dt);
    void pressButton(Button b);        
    void callFromFloor(int floor);     
    bool isAtFloor(int floor) const;   
    std::string currentFloorLabel() const;

private:
    void reopenDoors();
    int  findSelectedFloor();
};