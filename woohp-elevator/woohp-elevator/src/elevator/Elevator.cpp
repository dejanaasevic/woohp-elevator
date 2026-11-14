#include <cmath>
#include <cstdlib>

#include "Elevator.h"

void Elevator::reopenDoors() {
    doorTimer = 0.0f;
    doorTimerLimit = 5.0f;
    timerExtend = false;
    controlButtonActive[OPEN_BUTTON] = false;
    state = DOOR_OPENING;
}

// checks whether the elevator has reached a specific floor
bool Elevator::isAtFloor(int floor) const {
    return state != MOVING && state != STOPPED && currentFloorIndex == floor && std::fabs(y - FLOOR_HEIGHT[floor]) < 0.001f;
}

// returns the label of the elevator's current floor
std::string Elevator::currentFloorLabel() const {
    for (int i = FLOOR_COUNT - 1; i >= 0; i--) 
    {
        if (y >= FLOOR_HEIGHT[i]) 
        {
            return FLOOR_LABELS[i];
        }
    }
    return "";
}

// floor selection and direction handling 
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
        {
            if (floorSelected[i])
            {
                return i;
            }
        }

        for (int i = currentFloorIndex - 1; i >= 0; i--)
        {
            if (floorSelected[i]) 
            { 
                direction = DOWN;
                return i;
            }
        }
    }
    else {
            for (int i = currentFloorIndex - 1; i >= 0; i--)
            {
                if (floorSelected[i]) 
                {
                    return i;
                }
            }

        for (int i = currentFloorIndex + 1; i < FLOOR_COUNT; i++)
        {
            if (floorSelected[i]) 
            { 
                direction = UP;
                return i;
            }
        }
    }

    direction = NONE;
    return -1;
}

// elevator state and movement update 
void Elevator::update(float delta) {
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
        float step = speed * delta;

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
        else if (targetY > y) 
        {
            y += step;
        }
        else                 
        {
            y -= step;
        }
        break;
    }
    case DOOR_OPENING:
        doorOpenAmount += doorSpeed * delta;
        if (doorOpenAmount >= 1.0f) {
            doorOpenAmount = 1.0f;
            state = DOOR_OPEN;
        }
        break;

    case DOOR_OPEN:
        doorTimer += delta;
        if (doorTimer >= doorTimerLimit) state = DOOR_CLOSING;
        break;

    case DOOR_CLOSING:
        doorOpenAmount -= doorSpeed * delta;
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

// same floor requests 
void Elevator::callFromFloor(int floor) {
    if (isAtFloor(floor)) {
        if (state == IDLE || state == DOOR_CLOSING) reopenDoors();
    }
    else {
        floorSelected[floor] = true;
    }
}

//  control panel input handling
void Elevator::pressButton(Button button) {
    if (button >= BTN_SU && button <= BTN_6) {
        callFromFloor((int)button);   
    }
    else if (button == BTN_OPEN) {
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
    else if (button == BTN_CLOSE) {
        if (state == DOOR_OPEN || state == DOOR_OPENING) {
            controlButtonActive[CLOSE_BUTTON] = true;
            state = DOOR_CLOSING;
        }
    }
    else if (button == BTN_STOP) {
        if (state == MOVING) {
            controlButtonActive[STOP_BUTTON] = true;
            state = STOPPED;
        }
        else if (state == STOPPED) {
            controlButtonActive[STOP_BUTTON] = false;
            state = MOVING;
        }
    }
    else if (button == BTN_VENT) {
        controlButtonActive[VENT_BUTTON] = true;
    }
}