#pragma once

constexpr double FRAME_TIME = 1.0 / 75.0;

constexpr int FLOOR_COUNT = 8;

extern const float FLOOR_HEIGHT[FLOOR_COUNT];

extern const char* const FLOOR_LABELS[FLOOR_COUNT];

extern const char* const FLOOR_NUMBER_LABELS[FLOOR_COUNT];

float getFloorLineY(int floorIndex);

constexpr float PLAYER_LEFT = 0.15f;
constexpr float PLAYER_RIGHT = 0.74f;

constexpr float PLAYER_IMG_W = 248.0f;
constexpr float PLAYER_IMG_H = 512.0f;

constexpr float TAG_IMG_W = 300.0f;
constexpr float TAG_IMG_H = 124.0f;

enum ElevatorState { IDLE, MOVING, DOOR_OPENING, DOOR_OPEN, DOOR_CLOSING, STOPPED };
enum Direction { NONE, UP, DOWN };

enum Button {
    BTN_NONE = -1, BTN_SU, BTN_PR, BTN_1, BTN_2, BTN_3, BTN_4,
    BTN_5, BTN_6, BTN_OPEN, BTN_CLOSE, BTN_STOP, BTN_VENT
};

enum ControlButton { OPEN_BUTTON, CLOSE_BUTTON, STOP_BUTTON, VENT_BUTTON };

constexpr int BUTTON_COUNT = 12;
constexpr int CONTROL_BUTTON_COUNT = 4;

struct ButtonRectangle { float x1, y1, x2, y2; };

extern const ButtonRectangle BUTTON_RECTS[BUTTON_COUNT];

Button getPressedButton(float x, float y);