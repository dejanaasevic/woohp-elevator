#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "src/util/Util.h"
#include "src/util/TextUtil.h"
#include "src/configuration/Configuration.h"
#include "src/elevator/Elevator.h"
#include "src/player/Player.h"

#include <iostream>
#include <cmath>
#include <chrono>
#include <thread>

// -------- global variables and application state --------
unsigned int WINDOW_WIDTH = 1200;    
unsigned int WINDOW_HEIGHT = 800;

float delta = 0.0f;

Elevator elevator;
Player   player;

GLFWcursor* cursor = nullptr;
GLFWcursor* cursorVentilation = nullptr;
bool ventCursorShown = false;

// -------- input callbacks --------
void mouseCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) 
    {
        return;
    }
    if (!player.insideElevator) 
    {
        return;
    }

    int width, height;
    glfwGetWindowSize(window, &width, &height);

    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    float xposNorm = (float)(xpos / width) * 2 - 1;
    float yposNorm = -((float)(ypos / height) * 2 - 1);

    elevator.pressButton(getPressedButton(xposNorm, yposNorm));
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_C && action == GLFW_PRESS && player.isAtCallButton()) {
        elevator.callFromFloor(player.floor);
    }

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

// -------- application initialization --------
int main()
{
    if (!glfwInit())
    {
        return terminateWithError("Failed to initialize GLFW.");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwSetErrorCallback([](int code, const char* msg) {
        std::cerr << "GLFW error " << code << ": " << msg << std::endl;
    });

    glfwWindowHint(GLFW_AUTO_ICONIFY, GLFW_FALSE);   

    // set up fullscreen window
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

    WINDOW_WIDTH = mode->width;
    WINDOW_HEIGHT = mode->height;

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "WOOHP Elevator", monitor, nullptr);

    if (window == nullptr)
    {
        return terminateWithError("Failed to create the application window.");
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);

    player.init((float)WINDOW_HEIGHT / WINDOW_WIDTH);

    // load cursors and set up default cursor
    cursor = loadImageToCursor("img/black_propeller.png");
    cursorVentilation = loadImageToCursor("img/mint_propeller.png");

    if (cursor == nullptr || cursorVentilation == nullptr) 
    {
        return terminateWithError("Custom cursor failed to load.");
    }
    glfwSetCursor(window, cursor);

    // register callback functions
    glfwSetMouseButtonCallback(window, mouseCallback);
    glfwSetKeyCallback(window, keyboardCallback);

    if (glewInit() != GLEW_OK)
    {
        return terminateWithError("Failed to initialize GLEW.");
    }

    // load shader programs
    unsigned int shaderProgram = createShader(
        "shaders/basic.vert",
        "shaders/basic.frag"
    );

    // load fonts
    if (!initText("fonts/segoeui.ttf", 72, WINDOW_WIDTH, WINDOW_HEIGHT))
    {
        return terminateWithError("Failed to load font.");
    }

    // load textures
    unsigned int playerTexture;
    preprocessTexture(playerTexture, "img/player_idle.png");

    unsigned int playerWalkTexture;
    preprocessTexture(playerWalkTexture, "img/player_walking.png");

    unsigned int studentTagTexture;
    preprocessTexture(studentTagTexture, "img/student_tag.png");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    // -------- OpenGL geometry setup --------

    // control panel background definition
    float controlPanelVertices[] = {
        -1.0f, -1.0f, 0.822f, 0.825f, 0.832f,
        -1.0f,  1.0f, 0.822f, 0.825f, 0.832f,
         0.0f,  1.0f, 0.822f, 0.825f, 0.832f,
         0.0f, -1.0f, 0.822f, 0.825f, 0.832f,
    };

    // VAO and VBO definition
    unsigned int controlPanelVAO;
    unsigned int controlPanelVBO;

    glGenVertexArrays(1, &controlPanelVAO);
    glGenBuffers(1, &controlPanelVBO);

    glBindVertexArray(controlPanelVAO);
    glBindBuffer(GL_ARRAY_BUFFER, controlPanelVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(controlPanelVertices), controlPanelVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // elevator scene background definition
    float elevatorSceneVertices[] = {
         0.0f, -1.0f, 0.125f, 0.137f, 0.153f,
         0.0f,  1.0f, 0.125f, 0.137f, 0.153f,
         1.0f,  1.0f, 0.125f, 0.137f, 0.153f,
         1.0f, -1.0f, 0.125f, 0.137f, 0.153f,
    };

    // VAO and VBO definition
    unsigned int elevatorSceneVAO;
    unsigned int elevatorSceneVBO;

    glGenVertexArrays(1, &elevatorSceneVAO);
    glGenBuffers(1, &elevatorSceneVBO);

    glBindVertexArray(elevatorSceneVAO);
    glBindBuffer(GL_ARRAY_BUFFER, elevatorSceneVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(elevatorSceneVertices), elevatorSceneVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // panel elements definition
    float panelElementsVertices[] = {

        // CURRENT FLOOR background
        -0.430f,  0.760f, 0.204f, 0.224f, 0.251f,
        -0.430f,  0.950f, 0.204f, 0.224f, 0.251f,
        -0.080f,  0.950f, 0.204f, 0.224f, 0.251f,
        -0.080f,  0.760f, 0.204f, 0.224f, 0.251f,

        // SU
        -0.920f,  0.200f, 0.780f, 0.796f, 0.816f,
        -0.920f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.730f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.730f,  0.200f, 0.780f, 0.796f, 0.816f,

        // PR
        -0.710f,  0.200f, 0.780f, 0.796f, 0.816f,
        -0.710f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.520f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.520f,  0.200f, 0.780f, 0.796f, 0.816f,

        // Floor 1
        -0.500f,  0.200f, 0.780f, 0.796f, 0.816f,
        -0.500f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.310f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.310f,  0.200f, 0.780f, 0.796f, 0.816f,

        // Floor 2
        -0.290f,  0.200f, 0.780f, 0.796f, 0.816f,
        -0.290f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.100f,  0.370f, 0.780f, 0.796f, 0.816f,
        -0.100f,  0.200f, 0.780f, 0.796f, 0.816f,

        // Floor 3
        -0.920f, -0.020f, 0.780f, 0.796f, 0.816f,
        -0.920f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.730f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.730f, -0.020f, 0.780f, 0.796f, 0.816f,

        // Floor 4
        -0.710f, -0.020f, 0.780f, 0.796f, 0.816f,
        -0.710f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.520f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.520f, -0.020f, 0.780f, 0.796f, 0.816f,

        // Floor 5
        -0.500f, -0.020f, 0.780f, 0.796f, 0.816f,
        -0.500f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.310f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.310f, -0.020f, 0.780f, 0.796f, 0.816f,

        // Floor 6
        -0.290f, -0.020f, 0.780f, 0.796f, 0.816f,
        -0.290f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.100f,  0.150f, 0.780f, 0.796f, 0.816f,
        -0.100f, -0.020f, 0.780f, 0.796f, 0.816f,

        // OPEN DOOR
        -0.920f, -0.310f, 0.204f, 0.224f, 0.251f,
        -0.920f, -0.480f, 0.204f, 0.224f, 0.251f,
        -0.510f, -0.480f, 0.204f, 0.224f, 0.251f,
        -0.510f, -0.310f, 0.204f, 0.224f, 0.251f,

        // CLOSE DOOR
        -0.490f, -0.310f, 0.204f, 0.224f, 0.251f,
        -0.490f, -0.480f, 0.204f, 0.224f, 0.251f,
        -0.080f, -0.480f, 0.204f, 0.224f, 0.251f,
        -0.080f, -0.310f, 0.204f, 0.224f, 0.251f,

        // STOP
        -0.920f, -0.530f, 0.145f, 0.157f, 0.176f,
        -0.920f, -0.700f, 0.145f, 0.157f, 0.176f,
        -0.510f, -0.700f, 0.145f, 0.157f, 0.176f,
        -0.510f, -0.530f, 0.145f, 0.157f, 0.176f,

        // VENTILATION
        -0.490f, -0.530f, 0.204f, 0.224f, 0.251f,
        -0.490f, -0.700f, 0.204f, 0.224f, 0.251f,
        -0.080f, -0.700f, 0.204f, 0.224f, 0.251f,
        -0.080f, -0.530f, 0.204f, 0.224f, 0.251f,
    };

    // VAO and VBO definition
    unsigned int panelElementsVAO;
    unsigned int panelElementsVBO;

    glGenVertexArrays(1, &panelElementsVAO);
    glGenBuffers(1, &panelElementsVBO);

    glBindVertexArray(panelElementsVAO);
    glBindBuffer(GL_ARRAY_BUFFER, panelElementsVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(panelElementsVertices), panelElementsVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // elevator elements definition
    float elevatorElementsVertices[] = {

        // HALLWAY BACKGROUND
        0.12f, -1.0f, 0.204f, 0.224f, 0.251f,
        0.12f,  1.0f, 0.204f, 0.224f, 0.251f,
        0.74f,  1.0f, 0.204f, 0.224f, 0.251f,
        0.74f, -1.0f, 0.204f, 0.224f, 0.251f,

        // ELEVATOR SHAFT BACKGROUND
        0.78f, -1.0f, 0.125f, 0.137f, 0.153f,
        0.78f,  1.0f, 0.125f, 0.137f, 0.153f,
        0.98f,  1.0f, 0.125f, 0.137f, 0.153f,
        0.98f, -1.0f, 0.125f, 0.137f, 0.153f,

        // FLOOR SEPARATORS - 7 horizontal lines

        // Floor SU / PR
        0.12f, -0.75f, 0.125f, 0.137f, 0.153f,
        0.98f, -0.75f, 0.125f, 0.137f, 0.153f,

        // Floor PR / 1
        0.12f, -0.50f, 0.125f, 0.137f, 0.153f,
        0.98f, -0.50f, 0.125f, 0.137f, 0.153f,

        // Floor 1 / 2
        0.12f, -0.25f, 0.125f, 0.137f, 0.153f,
        0.98f, -0.25f, 0.125f, 0.137f, 0.153f,

        // Floor 2 / 3
        0.12f,  0.00f, 0.125f, 0.137f, 0.153f,
        0.98f,  0.00f, 0.125f, 0.137f, 0.153f,

        // Floor 3 / 4
        0.12f,  0.25f, 0.125f, 0.137f, 0.153f,
        0.98f,  0.25f, 0.125f, 0.137f, 0.153f,

        // Floor 4 / 5
        0.12f,  0.50f, 0.125f, 0.137f, 0.153f,
        0.98f,  0.50f, 0.125f, 0.137f, 0.153f,

        // Floor 5 / 6
        0.12f,  0.75f, 0.125f, 0.137f, 0.153f,
        0.98f,  0.75f, 0.125f, 0.137f, 0.153f,
    };

    // 
    unsigned int elevatorElementsVAO;
    unsigned int elevatorElementsVBO;

    glGenVertexArrays(1, &elevatorElementsVAO);
    glGenBuffers(1, &elevatorElementsVBO);

    glBindVertexArray(elevatorElementsVAO);
    glBindBuffer(GL_ARRAY_BUFFER, elevatorElementsVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(elevatorElementsVertices), elevatorElementsVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    float floorDoorsVertices[] = {

        // SU - frame
        0.80f, -0.98f, 0.204f, 0.224f, 0.251f,
        0.80f, -0.78f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.78f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.98f, 0.204f, 0.224f, 0.251f,
        // SU - door
        0.81f, -0.97f, 0.145f, 0.157f, 0.176f,
        0.81f, -0.79f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.79f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.97f, 0.145f, 0.157f, 0.176f,

        // PR - frame
        0.80f, -0.73f, 0.204f, 0.224f, 0.251f,
        0.80f, -0.53f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.53f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.73f, 0.204f, 0.224f, 0.251f,
        // PR - door
        0.81f, -0.72f, 0.145f, 0.157f, 0.176f,
        0.81f, -0.54f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.54f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.72f, 0.145f, 0.157f, 0.176f,

        // Floor 1 - frame
        0.80f, -0.48f, 0.204f, 0.224f, 0.251f,
        0.80f, -0.28f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.28f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.48f, 0.204f, 0.224f, 0.251f,
        // Floor 1 - door
        0.81f, -0.47f, 0.145f, 0.157f, 0.176f,
        0.81f, -0.29f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.29f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.47f, 0.145f, 0.157f, 0.176f,

        // Floor 2 - frame
        0.80f, -0.23f, 0.204f, 0.224f, 0.251f,
        0.80f, -0.03f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.03f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.23f, 0.204f, 0.224f, 0.251f,
        // Floor 2 - door
        0.81f, -0.22f, 0.145f, 0.157f, 0.176f,
        0.81f, -0.04f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.04f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.22f, 0.145f, 0.157f, 0.176f,

        // Floor 3 - frame
        0.80f,  0.02f, 0.204f, 0.224f, 0.251f,
        0.80f,  0.22f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.22f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.02f, 0.204f, 0.224f, 0.251f,
        // Floor 3 - door
        0.81f,  0.03f, 0.145f, 0.157f, 0.176f,
        0.81f,  0.21f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.21f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.03f, 0.145f, 0.157f, 0.176f,

        // Floor 4 - frame
        0.80f,  0.27f, 0.204f, 0.224f, 0.251f,
        0.80f,  0.47f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.47f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.27f, 0.204f, 0.224f, 0.251f,
        // Floor 4 - door
        0.81f,  0.28f, 0.145f, 0.157f, 0.176f,
        0.81f,  0.46f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.46f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.28f, 0.145f, 0.157f, 0.176f,

        // Floor 5 - frame
        0.80f,  0.52f, 0.204f, 0.224f, 0.251f,
        0.80f,  0.72f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.72f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.52f, 0.204f, 0.224f, 0.251f,
        // Floor 5 - door
        0.81f,  0.53f, 0.145f, 0.157f, 0.176f,
        0.81f,  0.71f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.71f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.53f, 0.145f, 0.157f, 0.176f,

        // Floor 6 - frame
        0.80f,  0.77f, 0.204f, 0.224f, 0.251f,
        0.80f,  0.97f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.97f, 0.204f, 0.224f, 0.251f,
        0.96f,  0.77f, 0.204f, 0.224f, 0.251f,
        // Floor 6 - door
        0.81f,  0.78f, 0.145f, 0.157f, 0.176f,
        0.81f,  0.96f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.96f, 0.145f, 0.157f, 0.176f,
        0.95f,  0.78f, 0.145f, 0.157f, 0.176f,

        // DOOR CENTER LINES
        0.88f, -0.97f, 0.204f, 0.224f, 0.251f,   // SU
        0.88f, -0.79f, 0.204f, 0.224f, 0.251f,

        0.88f, -0.72f, 0.204f, 0.224f, 0.251f,   // PR
        0.88f, -0.54f, 0.204f, 0.224f, 0.251f,

        0.88f, -0.47f, 0.204f, 0.224f, 0.251f,   // Floor 1
        0.88f, -0.29f, 0.204f, 0.224f, 0.251f,

        0.88f, -0.22f, 0.204f, 0.224f, 0.251f,   // Floor 2
        0.88f, -0.04f, 0.204f, 0.224f, 0.251f,

        0.88f,  0.03f, 0.204f, 0.224f, 0.251f,   // Floor 3
        0.88f,  0.21f, 0.204f, 0.224f, 0.251f,

        0.88f,  0.28f, 0.204f, 0.224f, 0.251f,   // Floor 4
        0.88f,  0.46f, 0.204f, 0.224f, 0.251f,

        0.88f,  0.53f, 0.204f, 0.224f, 0.251f,   // Floor 5
        0.88f,  0.71f, 0.204f, 0.224f, 0.251f,

        0.88f,  0.78f, 0.204f, 0.224f, 0.251f,   // Floor 6
        0.88f,  0.96f, 0.204f, 0.224f, 0.251f,
    };

    // VAO and VBO definition
    unsigned int floorDoorsVAO;
    unsigned int floorDoorsVBO;

    glGenVertexArrays(1, &floorDoorsVAO);
    glGenBuffers(1, &floorDoorsVBO);

    glBindVertexArray(floorDoorsVAO);
    glBindBuffer(GL_ARRAY_BUFFER, floorDoorsVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(floorDoorsVertices), floorDoorsVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // elevator definition
    float elevatorVertices[] = {

        // ELEVATOR outer frame
        0.80f, -0.48f, 0.204f, 0.224f, 0.251f,
        0.80f, -0.28f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.28f, 0.204f, 0.224f, 0.251f,
        0.96f, -0.48f, 0.204f, 0.224f, 0.251f,

        // ELEVATOR cabin interior
        0.81f, -0.47f, 0.145f, 0.157f, 0.176f,
        0.81f, -0.29f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.29f, 0.145f, 0.157f, 0.176f,
        0.95f, -0.47f, 0.145f, 0.157f, 0.176f,

        // ELEVATOR left door half
        0.81f, -0.47f, 0.651f, 0.725f, 0.718f,
        0.81f, -0.29f, 0.651f, 0.725f, 0.718f,
        0.88f, -0.29f, 0.651f, 0.725f, 0.718f,
        0.88f, -0.47f, 0.651f, 0.725f, 0.718f,

        // ELEVATOR right door half
        0.88f, -0.47f, 0.651f, 0.725f, 0.718f,
        0.88f, -0.29f, 0.651f, 0.725f, 0.718f,
        0.95f, -0.29f, 0.651f, 0.725f, 0.718f,
        0.95f, -0.47f, 0.651f, 0.725f, 0.718f,

        // ELEVATOR door center line
        0.88f, -0.47f, 0.204f, 0.224f, 0.251f,
        0.88f, -0.29f, 0.204f, 0.224f, 0.251f,
    };

    // VAO and VBO definition
    unsigned int elevatorVAO;
    unsigned int elevatorVBO;

    glGenVertexArrays(1, &elevatorVAO);
    glGenBuffers(1, &elevatorVBO);

    glBindVertexArray(elevatorVAO);
    glBindBuffer(GL_ARRAY_BUFFER, elevatorVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(elevatorVertices), elevatorVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // button frame definition
    float buttonFrameVertices[] = {
        // SU
        -0.920f,  0.200f, 1.0f, 1.0f, 1.0f,
        -0.920f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.730f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.730f,  0.200f, 1.0f, 1.0f, 1.0f,
        // PR
        -0.710f,  0.200f, 1.0f, 1.0f, 1.0f,
        -0.710f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.520f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.520f,  0.200f, 1.0f, 1.0f, 1.0f,
        // 1
        -0.500f,  0.200f, 1.0f, 1.0f, 1.0f,
        -0.500f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.310f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.310f,  0.200f, 1.0f, 1.0f, 1.0f,
        // 2
        -0.290f,  0.200f, 1.0f, 1.0f, 1.0f,
        -0.290f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.100f,  0.370f, 1.0f, 1.0f, 1.0f,
        -0.100f,  0.200f, 1.0f, 1.0f, 1.0f,
        // 3
        -0.920f, -0.020f, 1.0f, 1.0f, 1.0f,
        -0.920f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.730f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.730f, -0.020f, 1.0f, 1.0f, 1.0f,
        // 4
        -0.710f, -0.020f, 1.0f, 1.0f, 1.0f,
        -0.710f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.520f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.520f, -0.020f, 1.0f, 1.0f, 1.0f,
        // 5
        -0.500f, -0.020f, 1.0f, 1.0f, 1.0f,
        -0.500f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.310f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.310f, -0.020f, 1.0f, 1.0f, 1.0f,
        // 6
        -0.290f, -0.020f, 1.0f, 1.0f, 1.0f,
        -0.290f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.100f,  0.150f, 1.0f, 1.0f, 1.0f,
        -0.100f, -0.020f, 1.0f, 1.0f, 1.0f,

        // OPEN DOOR
        -0.920f, -0.310f, 1.0f, 1.0f, 1.0f,
        -0.920f, -0.480f, 1.0f, 1.0f, 1.0f,
        -0.510f, -0.480f, 1.0f, 1.0f, 1.0f,
        -0.510f, -0.310f, 1.0f, 1.0f, 1.0f,

        // CLOSE DOOR
        -0.490f, -0.310f, 1.0f, 1.0f, 1.0f,
        -0.490f, -0.480f, 1.0f, 1.0f, 1.0f,
        -0.080f, -0.480f, 1.0f, 1.0f, 1.0f,
        -0.080f, -0.310f, 1.0f, 1.0f, 1.0f,

        // STOP
        -0.920f, -0.530f, 1.0f, 1.0f, 1.0f,
        -0.920f, -0.700f, 1.0f, 1.0f, 1.0f,
        -0.510f, -0.700f, 1.0f, 1.0f, 1.0f,
        -0.510f, -0.530f, 1.0f, 1.0f, 1.0f,

        // VENTILATION
        -0.490f, -0.530f, 1.0f, 1.0f, 1.0f,
        -0.490f, -0.700f, 1.0f, 1.0f, 1.0f,
        -0.080f, -0.700f, 1.0f, 1.0f, 1.0f,
        -0.080f, -0.530f, 1.0f, 1.0f, 1.0f,
    };

    // VAO and VBO definition
    unsigned int buttonFrameVAO;
    unsigned int buttonFrameVBO;

    glGenVertexArrays(1, &buttonFrameVAO);
    glGenBuffers(1, &buttonFrameVBO);

    glBindVertexArray(buttonFrameVAO);
    glBindBuffer(GL_ARRAY_BUFFER, buttonFrameVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(buttonFrameVertices), buttonFrameVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // player definition
    float playerVertices[] = {
        0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f,
        0.0f, player.height, 1.0f, 1.0f, 1.0f, 0.0f, 1.0f,
        player.width, player.height, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        player.width, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f
    };
    
    // VAO and VBO definition
    unsigned int playerVAO;
    unsigned int playerVBO;

    glGenVertexArrays(1, &playerVAO);
    glGenBuffers(1, &playerVBO);

    glBindVertexArray(playerVAO);
    glBindBuffer(GL_ARRAY_BUFFER, playerVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(playerVertices), playerVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // texture attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // student tag definition
    float tagHeight = 0.10f;
    float tagWidth = tagHeight * (TAG_IMG_WIDTH / TAG_IMG_HEIGHT) * ((float)WINDOW_HEIGHT / WINDOW_WIDTH);
    float tx0 = -0.99f, ty0 = -0.99f, tx1 = tx0 + tagWidth, ty1 = ty0 + tagHeight;

    float tagVertices[] = {
        tx0, ty0, 1,1,1, 0,0,
        tx0, ty1, 1,1,1, 0,1,
        tx1, ty1, 1,1,1, 1,1,
        tx1, ty0, 1,1,1, 1,0,
    };

    // VAO and VBO definition
    unsigned int tagVAO;
    unsigned int tagVBO;

    glGenVertexArrays(1, &tagVAO);
    glGenBuffers(1, &tagVBO);

    glBindVertexArray(tagVAO);
    glBindBuffer(GL_ARRAY_BUFFER, tagVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(tagVertices), tagVertices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // texture attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // set background
    glClearColor(0.08f, 0.09f, 0.10f, 1.0f);

    // define uniforms locations
    int uPosLoc = glGetUniformLocation(shaderProgram, "uPos");
    int uUseTexLoc = glGetUniformLocation(shaderProgram, "uUseTex");
    int uFlipLoc = glGetUniformLocation(shaderProgram, "uFlip");
    int uAlphaLoc = glGetUniformLocation(shaderProgram, "uAlpha");

    // lambda for player drawing
    auto drawPlayer = [&]() {
        unsigned int texture = (player.isWalking && ((int)(player.walkTimer * 8.0f) % 2 == 1)) ? playerWalkTexture : playerTexture;

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
       
        glUniform1i(uUseTexLoc, true);
        glUniform2f(uPosLoc, player.x, player.y);
        glUniform1i(uFlipLoc, player.facingLeft);
        
        glBindVertexArray(playerVAO);
        
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        
        glUniform1i(uUseTexLoc, false);
        glUniform1i(uFlipLoc, false);
    };

    double lastTime = glfwGetTime();

    // main loop for rendering
    while (!glfwWindowShouldClose(window))
    {
        auto frameStart = std::chrono::steady_clock::now();
        double now = glfwGetTime();
        delta = (float)(now - lastTime);
        lastTime = now;
        if (delta > 0.05f) 
        {
            delta = 0.05f;
        }

        // update elevator and player positions
        elevator.update(delta);
        player.update(window, elevator, delta);

        // ventilation cursor activation
        bool vent = elevator.controlButtonActive[VENT_BUTTON];
        if (vent != ventCursorShown) {
            glfwSetCursor(window, vent ? cursorVentilation : cursor);
            ventCursorShown = vent;
        }

        float elevatorOffset = elevator.y - FLOOR_HEIGHT[2];

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // set default values for uniforms
        glUniform2f(uPosLoc, 0.0f, 0.0f);
        glUniform1i(uUseTexLoc, false);
        glUniform1i(uFlipLoc, false);
        glUniform1f(uAlphaLoc, 1.0f);

        // draw the control panel area background
        glBindVertexArray(controlPanelVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        // draw the elevator scene background
        glBindVertexArray(elevatorSceneVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        // draw hallway background
        glBindVertexArray(elevatorElementsVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        // draw elevator shaft background
        glDrawArrays(GL_TRIANGLE_FAN, 4, 4);

        // draw floor separators
        glDrawArrays(GL_LINES, 8, (FLOOR_COUNT - 1) * 2);

        // draw floor doors
        glBindVertexArray(floorDoorsVAO);
        for (int i = 0; i < FLOOR_COUNT * 2; i++)
        {
            glDrawArrays(GL_TRIANGLE_FAN, i * 4, 4);
        }
        // door center lines
        glDrawArrays(GL_LINES, FLOOR_COUNT * 2 * 4, FLOOR_COUNT * 2);

        // draw elevator frame and interior 
        glUniform2f(uPosLoc, 0.0f, elevatorOffset);
        glBindVertexArray(elevatorVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);   
        glDrawArrays(GL_TRIANGLE_FAN, 4, 4);   

        // draw player 
        drawPlayer();

        // draw elevator door
        glBindVertexArray(elevatorVAO);       
        int clipX = (int)((0.81f + 1.0f) / 2.0f * WINDOW_WIDTH);
        int clipY = (int)((-0.47f + elevatorOffset + 1.0f) / 2.0f * WINDOW_HEIGHT);
        int clipWidth = (int)((0.95f - 0.81f) / 2.0f * WINDOW_WIDTH);
        int clipHeight = (int)((-0.29f + 0.47f) / 2.0f * WINDOW_HEIGHT);

        glEnable(GL_SCISSOR_TEST);
        glScissor(clipX, clipY, clipWidth, clipHeight);

        float doorMove = elevator.doorOpenAmount * 0.07f;
        glUniform1f(uAlphaLoc, 0.5f);
        glUniform2f(uPosLoc, -doorMove, elevatorOffset);
        glDrawArrays(GL_TRIANGLE_FAN, 8, 4);
        glUniform2f(uPosLoc, doorMove, elevatorOffset);
        glDrawArrays(GL_TRIANGLE_FAN, 12, 4);
        glUniform1f(uAlphaLoc, 1.0f);

        glDisable(GL_SCISSOR_TEST);

        if (elevator.doorOpenAmount == 0) {
            glUniform2f(uPosLoc, 0.0f, elevatorOffset);
            glDrawArrays(GL_LINES, 16, 2);
        }
        glUniform2f(uPosLoc, 0.0f, 0.0f);

        // draw control panel elements
        glBindVertexArray(panelElementsVAO);
        for (int i = 0; i < 1 + BUTTON_COUNT; i++)
        {
            glDrawArrays(GL_TRIANGLE_FAN, i * 4, 4);
        }

        // draw white button frame if button is selected
        glBindVertexArray(buttonFrameVAO);
        glLineWidth(3.0f);
        for (int i = 0; i < FLOOR_COUNT; i++) {
            if (elevator.floorSelected[i]) {
                glDrawArrays(GL_LINE_LOOP, i * 4, 4);
            }
        }
        for (int i = 0; i < CONTROL_BUTTON_COUNT; i++) {
            if (elevator.controlButtonActive[i]) {
                glDrawArrays(GL_LINE_LOOP, (FLOOR_COUNT + i) * 4, 4);
            }
        }
                
        // draw student tag
        glUniform1f(uAlphaLoc, 0.8f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, studentTagTexture);
        glUniform1i(uUseTexLoc, true);
        glUniform2f(uPosLoc, 0.0f, 0.0f);
        glUniform1i(uFlipLoc, false);
        glBindVertexArray(tagVAO);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        glUniform1i(uUseTexLoc, false);
        glUniform1i(uFlipLoc, false);
        glUniform1f(uAlphaLoc, 1.0f);

        // draw text 
        
        // header for control panel
        renderText("WOOHP.", -0.92f, 0.86f, 0.8f, 0.125f, 0.137f, 0.153f);
        renderText("ELEVATOR MANAGEMENT SYSTEM", -0.92f, 0.79f, 0.28f, 0.4f, 0.4f, 0.45f);

        // current floor
        renderTextCentered("CURRENT FLOOR", -0.255f, 0.915f, 0.28f, 0.7f, 0.72f, 0.75f);
        renderTextCentered(elevator.currentFloorLabel(), -0.255f, 0.835f, 0.8f, 1.0f, 1.0f, 1.0f);

        // subtitles for control panel
        renderText("Lift control", -0.92f, 0.66f, 0.7f, 0.125f, 0.137f, 0.153f);
        renderText("Select your destination floor", -0.92f, 0.57f, 0.32f, 0.4f, 0.4f, 0.45f);
        renderText("FLOOR SELECTION", -0.92f, 0.44f, 0.3f, 0.4f, 0.4f, 0.45f);

        // buttons
        renderTextCentered("SU", -0.825f, 0.285f, 0.6f, 0.125f, 0.137f, 0.153f);
        renderTextCentered("PR", -0.615f, 0.285f, 0.6f, 0.125f, 0.137f, 0.153f);
        renderTextCentered("1", -0.405f, 0.285f, 0.6f, 0.125f, 0.137f, 0.153f);
        renderTextCentered("2", -0.195f, 0.285f, 0.6f, 0.125f, 0.137f, 0.153f);
        renderTextCentered("3", -0.825f, 0.065f, 0.6f, 0.125f, 0.137f, 0.153f);
        renderTextCentered("4", -0.615f, 0.065f, 0.6f, 0.125f, 0.137f, 0.153f);
        renderTextCentered("5", -0.405f, 0.065f, 0.6f, 0.125f, 0.137f, 0.153f);
        renderTextCentered("6", -0.195f, 0.065f, 0.6f, 0.125f, 0.137f, 0.153f);

        // controls
        renderText("EMERGENCY CONTROL", -0.92f, -0.23f, 0.3f, 0.4f, 0.4f, 0.45f);
        renderTextCentered("OPEN DOOR", -0.715f, -0.395f, 0.45f, 1.0f, 1.0f, 1.0f);
        renderTextCentered("CLOSE DOOR", -0.285f, -0.395f, 0.45f, 1.0f, 1.0f, 1.0f);
        renderTextCentered("STOP", -0.715f, -0.615f, 0.5f, 0.871f, 0.529f, 0.535f);
        renderTextCentered("FAN", -0.285f, -0.575f, 0.4f, 0.651f, 0.725f, 0.718f);
        renderTextCentered("VENTILATION", -0.285f, -0.645f, 0.45f, 0.651f, 0.725f, 0.718f);

        // floor labels
        renderTextCentered("6", 0.075f, 0.875f, 0.45f, 0.910f, 0.914f, 0.922f);
        renderTextCentered("5", 0.075f, 0.625f, 0.45f, 0.910f, 0.914f, 0.922f);
        renderTextCentered("4", 0.075f, 0.375f, 0.45f, 0.910f, 0.914f, 0.922f);
        renderTextCentered("3", 0.075f, 0.125f, 0.45f, 0.910f, 0.914f, 0.922f);
        renderTextCentered("2", 0.075f, -0.125f, 0.45f, 0.910f, 0.914f, 0.922f);
        renderTextCentered("1", 0.075f, -0.375f, 0.45f, 0.910f, 0.914f, 0.922f);
        renderTextCentered("PR", 0.075f, -0.625f, 0.40f, 0.910f, 0.914f, 0.922f);
        renderTextCentered("SU", 0.075f, -0.875f, 0.40f, 0.910f, 0.914f, 0.922f);

        glfwSwapBuffers(window);
        glfwPollEvents();

        // frame limiter
        auto frameEnd = std::chrono::steady_clock::now();
        std::chrono::duration<double> elapsed = frameEnd - frameStart;

        if (elapsed.count() < FRAME_TIME)
        {
            std::this_thread::sleep_for(std::chrono::duration<float>(FRAME_TIME - elapsed.count()));
        }
    }

    // cleanup
    glDeleteProgram(shaderProgram);

    glDeleteVertexArrays(1, &controlPanelVAO);
    glDeleteBuffers(1, &controlPanelVBO);
    
    glDeleteVertexArrays(1, &elevatorSceneVAO);
    glDeleteBuffers(1, &elevatorSceneVBO);
    
    glDeleteVertexArrays(1, &panelElementsVAO);
    glDeleteBuffers(1, &panelElementsVBO);
    
    glDeleteVertexArrays(1, &elevatorElementsVAO);
    glDeleteBuffers(1, &elevatorElementsVBO);
    
    glDeleteVertexArrays(1, &floorDoorsVAO);
    glDeleteBuffers(1, &floorDoorsVBO);
    
    glDeleteVertexArrays(1, &elevatorVAO);
    glDeleteBuffers(1, &elevatorVBO);
    
    glDeleteVertexArrays(1, &buttonFrameVAO);
    glDeleteBuffers(1, &buttonFrameVBO);
    
    glDeleteVertexArrays(1, &playerVAO);
    glDeleteBuffers(1, &playerVBO);
    
    glDeleteVertexArrays(1, &tagVAO);
    glDeleteBuffers(1, &tagVBO);
    
    glDeleteTextures(1, &playerTexture);
    glDeleteTextures(1, &playerWalkTexture);
    glDeleteTextures(1, &studentTagTexture);

    cleanupText();

    glfwDestroyWindow(window);
    
    glfwDestroyCursor(cursor);
    glfwDestroyCursor(cursorVentilation);
    
    glfwTerminate();

    return 0;
}