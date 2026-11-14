#include "Configuration.h"

const float FLOOR_HEIGHT[FLOOR_COUNT] = {
    -0.875f, -0.625f, -0.375f, -0.125f, 0.125f, 0.375f, 0.625f, 0.875f
};

const char* const FLOOR_LABELS[FLOOR_COUNT] = {
    "SU", "PR", "01", "02", "03", "04", "05", "06"
};

const char* const FLOOR_NUMBER_LABELS[FLOOR_COUNT] = {
    "SU", "PR", "1", "2", "3", "4", "5", "6"
};

float getFloorLineY(int floorIndex) {
    return -1.0f + 0.25f * floorIndex;
}

const ButtonRectangle BUTTON_RECTS[BUTTON_COUNT] = {
    {-0.920f,  0.200f, -0.730f,  0.370f},  // SU
    {-0.710f,  0.200f, -0.520f,  0.370f},  // PR
    {-0.500f,  0.200f, -0.310f,  0.370f},  // 1
    {-0.290f,  0.200f, -0.100f,  0.370f},  // 2
    {-0.920f, -0.020f, -0.730f,  0.150f},  // 3
    {-0.710f, -0.020f, -0.520f,  0.150f},  // 4
    {-0.500f, -0.020f, -0.310f,  0.150f},  // 5
    {-0.290f, -0.020f, -0.100f,  0.150f},  // 6
    {-0.920f, -0.480f, -0.510f, -0.310f},  // OPEN
    {-0.490f, -0.480f, -0.080f, -0.310f},  // CLOSE
    {-0.920f, -0.700f, -0.510f, -0.530f},  // STOP
    {-0.490f, -0.700f, -0.080f, -0.530f},  // VENT
};

Button getPressedButton(float x, float y) {
    for (int i = 0; i < BUTTON_COUNT; i++) {
        const ButtonRectangle& button = BUTTON_RECTS[i];
        if (x >= button.x1 && x <= button.x2 && y >= button.y1 && y <= button.y2)
            return (Button)i;
    }
    return BTN_NONE;
}