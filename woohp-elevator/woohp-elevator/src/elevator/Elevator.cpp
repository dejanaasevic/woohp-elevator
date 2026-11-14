#include "Elevator.h"
#include <cmath>
#include <cstdlib>

void Elevator::reopenDoors() {
    doorTimer = 0.0f;
    doorTimerLimit = 5.0f;
    timerExtend = false;
    controlButtonActive[OPEN_BUTTON] = false;
    state = DOOR_OPENING;
}

bool Elevator::isAtFloor(int floor) const {
    return state != MOVING && state != STOPPED
        && currentFloorIndex == floor
        && std::fabs(y - FLOOR_HEIGHT[floor]) < 0.001f;
}

std::string Elevator::currentFloorLabel() const {
    for (int i = FLOOR_COUNT - 1; i >= 0; i--) {
        if (y >= FLOOR_HEIGHT[i]) return FLOOR_LABELS[i];
    }
    return "";
}

int Elevator::findSelectedFloor() {
    if (direction == NONE) {
        int nearestFloorIndex = -1;
        int nearestDistance = 100;
        for (int i = 0; i < FLOOR_COUNT; i++) {
            if (i != currentFloorIndex && floorSelected[i]) {
                if (std::abs(currentFloorIndex - i) < nearestDistance) {
                    nearestDistance = std::abs(currentFloorIndex - i);
                    nearestFloorIndex = i;
                }
            }
        }

        if (nearestDistance == 100) {
            direction = NONE;
            return -1;
        }

        direction = (currentFloorIndex > nearestFloorIndex) ? DOWN : UP;
        return nearestFloorIndex;
    }

    if (direction == UP) {
        for (int i = currentFloorIndex + 1; i < FLOOR_COUNT; i++)
            if (floorSelected[i]) return i;

        for (int i = currentFloorIndex - 1; i >= 0; i--)
            if (floorSelected[i]) { direction = DOWN; return i; }
    }
    else {
        for (int i = currentFloorIndex - 1; i >= 0; i--)
            if (floorSelected[i]) return i;

        for (int i = currentFloorIndex + 1; i < FLOOR_COUNT; i++)
            if (floorSelected[i]) { direction = UP; return i; }
    }

    direction = NONE;
    return -1;
}

void Elevator::update(float dt) {
    switch (state) {
    case IDLE: {
        floorSelected[currentFloorIndex] = false;
        int selectedFloor = findSelectedFloor();
        if (selectedFloor != -1) {
            targetFloorIndex = selectedFloor;
            state = MOVING;
        }
        break;
    }
    case MOVING: {
        if (direction == UP) {
            for (int i = currentFloorIndex + 1; i < targetFloorIndex; i++) {
                if (floorSelected[i] && FLOOR_HEIGHT[i] > y) {
                    targetFloorIndex = i;
                    break;
                }
            }
        }
        else if (direction == DOWN) {
            for (int i = currentFloorIndex - 1; i > targetFloorIndex; i--) {
                if (floorSelected[i] && FLOOR_HEIGHT[i] < y) {
                    targetFloorIndex = i;
                    break;
                }
            }
        }

        float targetY = FLOOR_HEIGHT[targetFloorIndex];
        float step = speed * dt;

        if (std::fabs(targetY - y) <= step) {
            controlButtonActive[VENT_BUTTON] = false;

            y = targetY;
            currentFloorIndex = targetFloorIndex;

            floorSelected[currentFloorIndex] = false;
            doorTimer = 0.0f;
            doorTimerLimit = 5.0f;
            timerExtend = false;
            state = DOOR_OPENING;
        }
        else if (targetY > y) y += step;
        else                  y -= step;
        break;
    }
    case DOOR_OPENING:
        doorOpenAmount += doorSpeed * dt;
        if (doorOpenAmount >= 1.0f) {
            doorOpenAmount = 1.0f;
            state = DOOR_OPEN;
        }
        break;

    case DOOR_OPEN:
        doorTimer += dt;
        if (doorTimer >= doorTimerLimit) state = DOOR_CLOSING;
        break;

    case DOOR_CLOSING:
        doorOpenAmount -= doorSpeed * dt;
        if (doorOpenAmount <= 0.0f) {
            doorOpenAmount = 0.0f;
            timerExtend = false;
            controlButtonActive[OPEN_BUTTON] = false;
            controlButtonActive[CLOSE_BUTTON] = false;
            state = IDLE;
        }
        break;

    case STOPPED:
    default:
        break;
    }
}

void Elevator::callFromFloor(int floor) {
    if (isAtFloor(floor)) {
        if (state == IDLE || state == DOOR_CLOSING) reopenDoors();
    }
    else {
        floorSelected[floor] = true;
    }
}

void Elevator::pressButton(Button b) {
    if (b >= BTN_SU && b <= BTN_6) {
        callFromFloor((int)b);   
    }
    else if (b == BTN_OPEN) {
        bool atFloor = std::fabs(y - FLOOR_HEIGHT[currentFloorIndex]) < 0.001f;

        if ((state == IDLE || state == DOOR_CLOSING) && atFloor) {
            reopenDoors();
            controlButtonActive[OPEN_BUTTON] = true;
        }
        else if ((state == DOOR_OPEN || state == DOOR_OPENING) && !timerExtend) {
            controlButtonActive[OPEN_BUTTON] = true;
            timerExtend = true;
            doorTimerLimit += 5.0f;
        }
    }
    else if (b == BTN_CLOSE) {
        if (state == DOOR_OPEN || state == DOOR_OPENING) {
            controlButtonActive[CLOSE_BUTTON] = true;
            state = DOOR_CLOSING;
        }
    }
    else if (b == BTN_STOP) {
        if (state == MOVING) {
            controlButtonActive[STOP_BUTTON] = true;
            state = STOPPED;
        }
        else if (state == STOPPED) {
            controlButtonActive[STOP_BUTTON] = false;
            state = MOVING;
        }
    }
    else if (b == BTN_VENT) {
        controlButtonActive[VENT_BUTTON] = true;
    }
}