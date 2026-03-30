#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>
#include <iostream>
#include <string>
#include <algorithm>
#include <array>

#define MAX_POINT_LIGHTS 24

// Settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// ===== CAMERA STRUCT =====
struct Camera {
    glm::vec3 pos;
    glm::vec3 front;
    glm::vec3 up;
    float yaw;
    float pitch;
};

// ===== CANDLE STRUCT =====
struct Candle {
    glm::vec3 position;
    float intensity;
    glm::vec3 color;
    bool enabled;
};

Camera cameras[4];
int activeCamera = 0;

// Timing
float deltaTime = 0.0f, lastFrame = 0.0f;
float g_sceneTime = 0.0f;
// Assignment toggles: L = Phong (0) vs Gouraud vertex-lit (1); M = modulate objectColor*texture (0) vs texture-only albedo (1)
int g_lightingModel = 0;
int g_textureBlendMode = 0;
// Clock tower guided tour: F1-F4 highlight a storey + print description; F5 clear; F6 toggle spiral stair
int g_clockTowerFloorHighlight = 0;
bool g_clockTowerShowSpiral = true;
float cameraSpeed = 50.0f;
float fov = 60.0f;

// ===== NEW INTERACTIVITY =====
bool g_bellRinging = false;
float g_clockSpeedMult = 1.0f;
bool g_gearsActive = true;
int g_houseBannerCycle = 0; // 0: Mixed/Individual, 1: Gryff, 2: Sly, 3: Rav, 4: Haff
bool g_feastActive = false;
bool g_candlesBobbing = true;
bool g_fireplaceGlow = true;

// ===== DOOR ANIMATION =====
bool doorOpen = false;
bool windowOpen = false;
bool backDoorOpen = false;
float windowAngle = 0.0f;
const float WINDOW_OPEN_ANGLE = 100.0f; // Windows open inwards fully
float doorAngle = 0.0f;
float backDoorAngle = 0.0f;
const float DOOR_OPEN_ANGLE = -80.0f;
const float DOOR_CLOSE_ANGLE = 0.0f;
const float DOOR_SPEED = 60.0f;

// Great Hall interior bounds
const float HALL_MIN_X = -30.0f;
const float HALL_MAX_X =  30.0f;
const float HALL_MIN_Y =   0.0f;
const float HALL_MAX_Y =  36.0f;
const float HALL_MIN_Z =  50.0f;
const float HALL_MAX_Z = 130.0f;

// Geometry IDs
GLuint cubeVAO, cubeVBO;
GLuint pyramidVAO, pyramidVBO;
GLuint sphereVAO, sphereVBO;
GLuint candleVAO, candleVBO;
GLuint flameVAO, flameVBO;

// LIGHTING TOGGLES
bool directionalLightOn = true;
bool pointLightsOn = true;
bool spotLightOn = true;
bool ambientOn = true;
bool diffuseOn = true;
bool specularOn = true;

GLuint wallTex, roofTex, doorTex, windowTex, insideTex, floorTex, outsideTex, stairTex, stair2Tex, clockTex;
GLuint tableTex, chairTex, stageTex, doorPartTex, windowPartTex;
// Optional Hogwarts wing stone variants (same folder as executable); if missing, drawHogwartsWing falls back to brick/inside/wall
GLuint wingStoneDarkTex = 0, wingStoneLightTex = 0, wingStoneMidTex = 0;
GLuint houseTex[4]; // 0 Gryff, 1 Slytherin, 2 Ravenclaw, 3 Hufflepuff
bool castleHallLights = true;
GLuint quadVAO, quadVBO;
GLuint cylinderVAO, cylinderVBO;
int cylinderVerticesCount = 0;
GLuint coneVAO, coneVBO;
int coneVerticesCount = 0;
GLuint diskVAO, diskVBO;
int diskVerticesCount = 0;
GLuint ringVAO, ringVBO;
int ringVerticesCount = 0;
GLuint ringFloorVAO, ringFloorVBO;
int ringFloorVerticesCount = 0;
GLuint doorCylVAO, doorCylVBO;
int doorCylVerticesCount = 0;

GLuint loadTexture(const char* path) {
    GLuint textureID;
    glGenTextures(1, &textureID);
    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format = (nrComponents == 4) ? GL_RGBA : GL_RGB;
        // Check if format is correctly matched by OpenGL
        if(nrComponents == 1) format = GL_RED;
        
        glBindTexture(GL_TEXTURE_2D, textureID);
        
        // Critical Fix: Align row un-packing stride to 1 byte instead of the default 4 bytes. 
        // This prevents segmentation faults when a texture width (e.g. 669 px) produces an RGB stride (669*3 = 2007) not cleanly divisible by 4!
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        
        stbi_image_free(data);
    } else {
        std::cerr << "Texture failed to load at path: " << path << std::endl;
        std::cerr << "stbi_failure_reason: " << stbi_failure_reason() << "\n";
        if(data) stbi_image_free(data);
        glDeleteTextures(1, &textureID);
        return 0;
    }
    return textureID;
}

std::vector<Candle> candles = {
    {{-14.0f, 24.0f, 54.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
    {{ 14.0f, 24.0f, 54.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
    {{-14.0f, 24.0f, 70.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
    {{ 14.0f, 24.0f, 70.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
    {{-14.0f, 24.0f, 90.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
    {{ 14.0f, 24.0f, 90.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
    // Library Candles
    {{ 69.0f, 4.3f, 24.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true},
    {{ 81.0f, 4.3f, 24.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true},
    {{ 69.0f, 4.3f, 42.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true},
    {{ 81.0f, 4.3f, 42.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true}
};

// SPOT LIGHT CONFIG
struct SpotLightData {
    glm::vec3 position;
    glm::vec3 direction;
    glm::vec3 color;
    float cutOff;
    float outerCutOff;
    float constant, linear, quadratic;
    bool enabled;
} spotLightData = {
    glm::vec3(0.0f), glm::vec3(0.0f),
    glm::vec3(1.5f, 1.4f, 1.2f),
    glm::cos(glm::radians(10.0f)),
    glm::cos(glm::radians(30.0f)),
    0.3f, 0.03f, 0.01f,
    false
};

// PRINT CONTROLS
void printControls() {
    std::cout << "\n========== HOGWARTS CASTLE - GOTHIC EDITION ==========\n";
    std::cout << "WASD/QE: Move    Arrows: Rotate    -/=: Zoom\n";
    std::cout << "1/2/3: Toggle Sun/Candles/Wand (spotlight)    5/6/7: Toggle Shading\n";
    std::cout << "L: Phong vs Gouraud (vertex-interpolated) lighting    M: texture modulate vs texture-only\n";
    std::cout << "Hall ceiling fill lights use slots 6–7 (on by default; castleHallLights in code)\n";
    std::cout << "O: Front Door    B: Back Door    U: Windows\n";
    std::cout << "G: Great Hall    X: Reset view    F: Fireplace Glow\n";
    std::cout << "H: Toggle Candle Bobbing    J: Cycle House Banners    Y: Toggle Feast\n";
    std::cout << "\n--- TOWER NAVIGATION & INTERACTION ---\n";
    std::cout << " T      Teleport to Clock Tower\n";
    std::cout << " 4/8/9/0 Highlight Tower Storeys (1-4)    P: Clear Highlight\n";
    std::cout << " K      Toggle Interior Spiral Stair      N: Ring Tower Bell\n";
    std::cout << " [ / ]  Decrease/Increase Clock Speed     I: Toggle Clock Gears\n";
    std::cout << "-------------------------------------------------------\n";
    std::cout << "ESC: Exit\n";
    std::cout << "=======================================================\n";
}

static void printClockTowerFloorGuide(int level) {
    if (level == 0) {
        std::cout << "[Clock tower] Storey highlight off (all levels normal).\n";
        return;
    }
    static const char* titles[] = {
        "",
        "1 — Plinth & entry landing",
        "2 — Pendulum mechanism level",
        "3 — Clock drive & gear level",
        "4 — Bell chamber & crown"
    };
    static const char* bodies[] = {
        "",
        "Round stone plinth with south-facing timber doors and narrow slit windows. The exterior stair from the hall zone meets the landing; the interior spiral stair begins here around the open well.",
        "Master pendulum, rod, and bob: the swinging weight that visibly regulates the tower (display level for the going train).",
        "Heavy brass gear pairs, vertical drive shaft to the clock works, and the large curved clock faces mounted on the round shaft.",
        "Great bell and clapper, bell-chamber masonry, tall lancet openings, and the stone sphere below the spire."
    };
    if (level >= 1 && level <= 4) {
        std::cout << "\n--- " << titles[level] << " ---\n" << bodies[level] << "\n";
    }
}

// INPUT & CAMERA
void updateCameraVectors(Camera &cam) {
    glm::vec3 front;
    front.x = cos(glm::radians(cam.yaw)) * cos(glm::radians(cam.pitch));
    front.y = sin(glm::radians(cam.pitch));
    front.z = sin(glm::radians(cam.yaw)) * cos(glm::radians(cam.pitch));
    cam.front = glm::normalize(front);
}

// Great Hall windows: use key callback so we toggle exactly once per physical key press (ignores GLFW_REPEAT; polling alone can mis-edge on some systems)
static void greatHallWindowKeyCallback(GLFWwindow*, int key, int, int action, int) {
    if(key != GLFW_KEY_U) return;
    if(action != GLFW_PRESS) return; // not REPEAT, not RELEASE
    windowOpen = !windowOpen;
    std::cout << "Great Hall windows: " << (windowOpen ? "OPENING" : "CLOSING") << "\n";
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    
    float velocity = cameraSpeed * deltaTime;
    // Must cover all GLFW key codes (many are >255, e.g. ESC=256, arrows 262–265); small array caused UB and spurious toggles
    static std::array<bool, GLFW_KEY_LAST + 1> keyStates{};
    Camera &cam = cameras[activeCamera];
    
    // Light toggles with edge detection
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && !keyStates[GLFW_KEY_1]) {
        directionalLightOn = !directionalLightOn;
        keyStates[GLFW_KEY_1] = true;
        std::cout << "Sun: " << (directionalLightOn ? "ON" : "OFF") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_RELEASE) keyStates[GLFW_KEY_1] = false;
    
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && !keyStates[GLFW_KEY_2]) {
        pointLightsOn = !pointLightsOn;
        keyStates[GLFW_KEY_2] = true;
        std::cout << "Candle Lights: " << (pointLightsOn ? "ON" : "OFF") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_RELEASE) keyStates[GLFW_KEY_2] = false;
    
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && !keyStates[GLFW_KEY_3]) {
        spotLightOn = !spotLightOn;
        keyStates[GLFW_KEY_3] = true;
        std::cout << "Wand: " << (spotLightOn ? "ON" : "OFF") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_RELEASE) keyStates[GLFW_KEY_3] = false;
    
    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS && !keyStates[GLFW_KEY_5]) {
        ambientOn = !ambientOn; keyStates[GLFW_KEY_5] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_RELEASE) keyStates[GLFW_KEY_5] = false;
    
    if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS && !keyStates[GLFW_KEY_6]) {
        diffuseOn = !diffuseOn; keyStates[GLFW_KEY_6] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_6) == GLFW_RELEASE) keyStates[GLFW_KEY_6] = false;
    
    if (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS && !keyStates[GLFW_KEY_7]) {
        specularOn = !specularOn; keyStates[GLFW_KEY_7] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_7) == GLFW_RELEASE) keyStates[GLFW_KEY_7] = false;

    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS && !keyStates[GLFW_KEY_L]) {
        g_lightingModel = 1 - g_lightingModel;
        keyStates[GLFW_KEY_L] = true;
        std::cout << "Lighting: " << (g_lightingModel == 0 ? "Phong (per-fragment)" : "Gouraud (vertex-interpolated)") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_RELEASE) keyStates[GLFW_KEY_L] = false;
    if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS && !keyStates[GLFW_KEY_M]) {
        g_textureBlendMode = 1 - g_textureBlendMode;
        keyStates[GLFW_KEY_M] = true;
        std::cout << "Texture blend: " << (g_textureBlendMode == 0 ? "objectColor * texture" : "texture only (albedo)") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_M) == GLFW_RELEASE) keyStates[GLFW_KEY_M] = false;
    
    // Place new candle
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS && !keyStates[GLFW_KEY_C]) {
        if (candles.size() < MAX_POINT_LIGHTS) {
            candles.push_back({cam.pos, 1.2f, {1.0f, 0.6f, 0.3f}, true});
            std::cout << "Candle placed! Total: " << candles.size() << "\n";
        } else {
            std::cout << "Max candles reached (" << MAX_POINT_LIGHTS << ")\n";
        }
        keyStates[GLFW_KEY_C] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_RELEASE) keyStates[GLFW_KEY_C] = false;
    
    // Front door toggle (O)
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS && !keyStates[GLFW_KEY_O]) {
        doorOpen = !doorOpen;
        keyStates[GLFW_KEY_O] = true;
        std::cout << "Front Door: " << (doorOpen ? "OPENING" : "CLOSING") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_RELEASE) keyStates[GLFW_KEY_O] = false;
    
    // Back door toggle (B)
    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS && !keyStates[GLFW_KEY_B]) {
        backDoorOpen = !backDoorOpen;
        keyStates[GLFW_KEY_B] = true;
        std::cout << "Back Door: " << (backDoorOpen ? "OPENING" : "CLOSING") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_RELEASE) keyStates[GLFW_KEY_B] = false;
    
    // Zoom
    if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS && fov < 90.0f) fov += 2.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS && fov > 15.0f) fov -= 2.0f * deltaTime;
    
    // Fireplace toggle (F)
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !keyStates[GLFW_KEY_F]) {
        g_fireplaceGlow = !g_fireplaceGlow;
        keyStates[GLFW_KEY_F] = true;
        std::cout << "Fireplace Glow: " << (g_fireplaceGlow ? "ON" : "OFF") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE) keyStates[GLFW_KEY_F] = false;

    // Candle Bobbing toggle (H)
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !keyStates[GLFW_KEY_H]) {
        g_candlesBobbing = !g_candlesBobbing;
        keyStates[GLFW_KEY_H] = true;
        std::cout << "Candle Bobbing: " << (g_candlesBobbing ? "ON" : "OFF") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE) keyStates[GLFW_KEY_H] = false;

    // Reset
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS && !keyStates[GLFW_KEY_X]) {
        cameras[0] = {{330,60,420},{-0.55f,-0.08f,-0.83f},{0,1,0},-140,-7};
        cameras[1] = {{0,480,90},{0,-1,0},{0,0,-1},-90,-89.9f};
        cameras[2] = {{0,60,420},{0,0,-1},{0,1,0},-90,0};
        cameras[3] = {{0,16.0f,127.5f},{0,0,1},{0,1,0},90,-3};
        candles = {
            {{-21.0f, 24.0f, 81.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
            {{ 21.0f, 24.0f, 81.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
            {{-21.0f, 24.0f, 105.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
            {{ 21.0f, 24.0f, 105.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
            {{-21.0f, 24.0f, 135.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
            {{ 21.0f, 24.0f, 135.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
            // Library Candles
            {{ 69.0f, 4.3f, 24.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true},
            {{ 81.0f, 4.3f, 24.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true},
            {{ 69.0f, 4.3f, 42.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true},
            {{ 81.0f, 4.3f, 42.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true}
        };
        doorOpen = false; doorAngle = 0.0f;
        backDoorOpen = false; backDoorAngle = 0.0f;
        windowOpen = false; windowAngle = 0.0f;
        g_clockTowerFloorHighlight = 0;
        g_clockTowerShowSpiral = true;
        g_bellRinging = false;
        g_clockSpeedMult = 1.0f;
        g_gearsActive = true;
        g_houseBannerCycle = 0;
        g_feastActive = false;
        g_candlesBobbing = true;
        g_fireplaceGlow = true;
        keyStates[GLFW_KEY_X] = true;
        std::cout << "Reset complete\n";
    }
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_RELEASE) keyStates[GLFW_KEY_X] = false;
    
    // Feast toggle (Y)
    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS && !keyStates[GLFW_KEY_Y]) {
        g_feastActive = !g_feastActive;
        keyStates[GLFW_KEY_Y] = true;
        std::cout << "Great Hall Feast: " << (g_feastActive ? "PREPARED" : "CLEARED") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_RELEASE) keyStates[GLFW_KEY_Y] = false;

    // House Banner cycle (J)
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS && !keyStates[GLFW_KEY_J]) {
        g_houseBannerCycle = (g_houseBannerCycle + 1) % 5;
        keyStates[GLFW_KEY_J] = true;
        const char* bannerModes[] = {"Mixed", "Gryffindor", "Slytherin", "Ravenclaw", "Hufflepuff"};
        std::cout << "House Banners: " << bannerModes[g_houseBannerCycle] << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_RELEASE) keyStates[GLFW_KEY_J] = false;
    
    // Enter Great Hall (G)
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !keyStates[GLFW_KEY_G]) {
        cam.pos = glm::vec3(0.0f, 14.0f, 105.0f);
        cam.yaw = 90.0f; cam.pitch = -3.0f;
        updateCameraVectors(cam);
        keyStates[GLFW_KEY_G] = true;
        std::cout << ">> Great Hall\n";
    }
    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE) keyStates[GLFW_KEY_G] = false;

    // --- TOWER TELEPORT KEYS ---
    // T: Grand Staircase / Clock Tower (Astronomy disabled in scene)
    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS && !keyStates[GLFW_KEY_T]) {
        cam.pos = {0.0f, 38.0f, -40.0f};
        cam.yaw = 0.0f;
        cam.pitch = -15.0f;
        updateCameraVectors(cam);
        keyStates[GLFW_KEY_T] = true;
        std::cout << ">> [T] Grand Staircase / Clock Tower\n";
    }
    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_RELEASE) keyStates[GLFW_KEY_T] = false;

    // Clock tower: Storey guide highlights (4, 8, 9, 0)
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS && !keyStates[GLFW_KEY_4]) {
        g_clockTowerFloorHighlight = 1;
        printClockTowerFloorGuide(1);
        keyStates[GLFW_KEY_4] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_RELEASE) keyStates[GLFW_KEY_4] = false;
    if (glfwGetKey(window, GLFW_KEY_8) == GLFW_PRESS && !keyStates[GLFW_KEY_8]) {
        g_clockTowerFloorHighlight = 2;
        printClockTowerFloorGuide(2);
        keyStates[GLFW_KEY_8] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_8) == GLFW_RELEASE) keyStates[GLFW_KEY_8] = false;
    if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS && !keyStates[GLFW_KEY_9]) {
        g_clockTowerFloorHighlight = 3;
        printClockTowerFloorGuide(3);
        keyStates[GLFW_KEY_9] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_9) == GLFW_RELEASE) keyStates[GLFW_KEY_9] = false;
    if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS && !keyStates[GLFW_KEY_0]) {
        g_clockTowerFloorHighlight = 4;
        printClockTowerFloorGuide(4);
        keyStates[GLFW_KEY_0] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_0) == GLFW_RELEASE) keyStates[GLFW_KEY_0] = false;

    // Clear Tower highlight (P)
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && !keyStates[GLFW_KEY_P]) {
        g_clockTowerFloorHighlight = 0;
        printClockTowerFloorGuide(0);
        keyStates[GLFW_KEY_P] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_RELEASE) keyStates[GLFW_KEY_P] = false;

    // Toggle interior spiral stair (K)
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS && !keyStates[GLFW_KEY_K]) {
        g_clockTowerShowSpiral = !g_clockTowerShowSpiral;
        std::cout << "[Clock tower] Interior spiral stair: " << (g_clockTowerShowSpiral ? "ON" : "OFF") << "\n";
        keyStates[GLFW_KEY_K] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE) keyStates[GLFW_KEY_K] = false;

    // --- NEW CLOCK TOWER INTERACTIONS ---
    // Bell Ringing (N)
    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && !keyStates[GLFW_KEY_N]) {
        g_bellRinging = !g_bellRinging;
        keyStates[GLFW_KEY_N] = true;
        std::cout << "[Clock tower] Bell: " << (g_bellRinging ? "RINGING" : "SILENT") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_RELEASE) keyStates[GLFW_KEY_N] = false;

    // Gears toggle (I)
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS && !keyStates[GLFW_KEY_I]) {
        g_gearsActive = !g_gearsActive;
        keyStates[GLFW_KEY_I] = true;
        std::cout << "[Clock tower] Gears mechanism: " << (g_gearsActive ? "ACTIVE" : "STOPPED") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_RELEASE) keyStates[GLFW_KEY_I] = false;

    // Clock Speed control ([ and ])
    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS && !keyStates[GLFW_KEY_LEFT_BRACKET]) {
        g_clockSpeedMult = std::max(0.1f, g_clockSpeedMult - 0.2f);
        keyStates[GLFW_KEY_LEFT_BRACKET] = true;
        std::cout << "[Clock tower] Mechanism speed: " << g_clockSpeedMult << "x\n";
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_RELEASE) keyStates[GLFW_KEY_LEFT_BRACKET] = false;
    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS && !keyStates[GLFW_KEY_RIGHT_BRACKET]) {
        g_clockSpeedMult = std::min(5.0f, g_clockSpeedMult + 0.2f);
        keyStates[GLFW_KEY_RIGHT_BRACKET] = true;
        std::cout << "[Clock tower] Mechanism speed: " << g_clockSpeedMult << "x\n";
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_RELEASE) keyStates[GLFW_KEY_RIGHT_BRACKET] = false;

#if 0
    // Y: Gryffindor tower (disabled when tower is #if 0 in drawHogwarts)
    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS && !keyStates[GLFW_KEY_Y]) {
        cam.pos = {90.0f, 22.0f, -30.0f}; cam.yaw = 180.0f; cam.pitch = -5.0f;
        updateCameraVectors(cam); keyStates[GLFW_KEY_Y] = true;
        std::cout << ">> [Y] Gryffindor Tower\n";
    }
    if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_RELEASE) keyStates[GLFW_KEY_Y] = false;

#endif
#if 0
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !keyStates[GLFW_KEY_R]) {
        cam.pos = {-105.0f, 22.0f, 15.0f}; cam.yaw = 90.0f; cam.pitch = -5.0f;
        updateCameraVectors(cam); keyStates[GLFW_KEY_R] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE) keyStates[GLFW_KEY_R] = false;
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS && !keyStates[GLFW_KEY_V]) {
        cam.pos = {0.0f, 22.0f, -150.0f}; cam.yaw = 0.0f; cam.pitch = -10.0f;
        updateCameraVectors(cam); keyStates[GLFW_KEY_V] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_RELEASE) keyStates[GLFW_KEY_V] = false;
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS && !keyStates[GLFW_KEY_I]) {
        cam.pos = {-135.0f, 5.0f, -45.0f}; cam.yaw = 45.0f; cam.pitch = 10.0f;
        updateCameraVectors(cam); keyStates[GLFW_KEY_I] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_I) == GLFW_RELEASE) keyStates[GLFW_KEY_I] = false;
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && !keyStates[GLFW_KEY_P]) {
        cam.pos = {60.0f, 140.0f, -135.0f}; cam.yaw = 180.0f; cam.pitch = 0.0f;
        updateCameraVectors(cam); keyStates[GLFW_KEY_P] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_RELEASE) keyStates[GLFW_KEY_P] = false;
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !keyStates[GLFW_KEY_H]) {
        cam.pos = {-45.0f, 62.0f, -75.0f}; cam.yaw = 90.0f; cam.pitch = -5.0f;
        updateCameraVectors(cam); keyStates[GLFW_KEY_H] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE) keyStates[GLFW_KEY_H] = false;
#endif
    
    // Movement
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cam.pos += cam.front * velocity;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cam.pos -= cam.front * velocity;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cam.pos -= glm::normalize(glm::cross(cam.front, cam.up)) * velocity;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cam.pos += glm::normalize(glm::cross(cam.front, cam.up)) * velocity;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) cam.pos.y += velocity;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) cam.pos.y -= velocity;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) cam.yaw -= 60.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) cam.yaw += 60.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) cam.pitch += 60.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) cam.pitch -= 60.0f * deltaTime;
    
    cam.pitch = glm::clamp(cam.pitch, -89.0f, 89.0f);
    updateCameraVectors(cam);
}

// ---------------- SHADERS ----------------
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
uniform mat4 model, view, projection;
uniform vec3 lightDir;
uniform vec3 directionalLightColor;
uniform int directionalLightEnabled;
uniform int lightingModel;
uniform int ambientEnabled, diffuseEnabled;
out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec3 GouraudLight;
void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);
    GouraudLight = vec3(1.0);
    if (lightingModel == 1 && directionalLightEnabled == 1) {
        vec3 n = normalize(Normal);
        vec3 ld = normalize(-lightDir);
        float nd = max(dot(n, ld), 0.0);
        vec3 amb = (ambientEnabled == 1) ? vec3(0.36) * directionalLightColor : vec3(0.0);
        vec3 dif = (diffuseEnabled == 1) ? (nd * directionalLightColor) : vec3(0.0);
        GouraudLight = amb + dif;
    }
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec3 GouraudLight;
out vec4 FragColor;
uniform vec3 viewPos;
uniform vec3 objectColor;
uniform vec3 lightDir;
uniform vec3 directionalLightColor;
uniform int directionalLightEnabled;
uniform int useTexture;
uniform sampler2D tex0;
uniform vec2 uvScale;
uniform vec2 uvOffset;
uniform int lightingModel;
uniform int textureBlendMode;
#define MAX_POINT_LIGHTS 24

struct PointLight {
    vec3 position; vec3 color; float constant, linear, quadratic; int enabled;
};
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int pointLightsEnabled;

struct SpotLight {
    vec3 position; vec3 direction; vec3 color;
    float cutOff, outerCutOff; float constant, linear, quadratic; int enabled;
};
uniform SpotLight spotLight;
uniform int ambientEnabled, diffuseEnabled, specularEnabled;
uniform float emissiveFactor;
uniform int texAlphaCutout; // 1 = discard low-alpha (PNG transparency / checkerboard)

vec3 CalculateDirectionalLight(vec3 norm, vec3 viewDir, vec3 baseCol) {
    vec3 ld = normalize(-lightDir);
    float diff = max(dot(norm, ld), 0.0);
    vec3 ambient = vec3(0.40) * baseCol;
    vec3 diffuse = diff * directionalLightColor * baseCol;
    vec3 reflectDir = reflect(-ld, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.3 * spec * directionalLightColor;
    return (ambientEnabled==1?ambient:vec3(0)) + (diffuseEnabled==1?diffuse:vec3(0)) + (specularEnabled==1?specular:vec3(0));
}

vec3 CalculatePointLight(PointLight light, vec3 norm, vec3 viewDir, vec3 fragPos, vec3 baseCol) {
    vec3 ld = normalize(light.position - fragPos);
    float diff = max(dot(norm, ld), 0.0);
    vec3 ambient = vec3(0.28) * baseCol;
    vec3 diffuse = diff * light.color * baseCol;
    vec3 reflectDir = reflect(-ld, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.35 * spec * light.color;
    float dist = length(light.position - fragPos);
    float att = 1.0 / (light.constant + light.linear*dist + light.quadratic*dist*dist);
    ambient *= att * 1.2; diffuse *= att; specular *= att;
    return (ambientEnabled==1?ambient:vec3(0)) + (diffuseEnabled==1?diffuse:vec3(0)) + (specularEnabled==1?specular:vec3(0));
}

vec3 CalculateSpotLight(SpotLight light, vec3 norm, vec3 viewDir, vec3 fragPos, vec3 baseCol) {
    vec3 ld = normalize(light.position - fragPos);
    float diff = max(dot(norm, ld), 0.0);
    vec3 ambient = vec3(0.28) * baseCol;
    vec3 diffuse = diff * light.color * baseCol;
    vec3 reflectDir = reflect(-ld, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.35 * spec * light.color;
    float theta = dot(ld, normalize(-light.direction));
    float eps = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / eps, 0.0, 1.0);
    float dist = length(light.position - fragPos);
    float att = 1.0 / (light.constant + light.linear*dist + light.quadratic*dist*dist);
    diffuse *= intensity * att; specular *= intensity * att; ambient *= att * 1.2;
    return (ambientEnabled==1?ambient:vec3(0)) + (diffuseEnabled==1?diffuse:vec3(0)) + (specularEnabled==1?specular:vec3(0));
}

void main() {
    vec4 tSample = vec4(1.0);
    vec3 albedo = objectColor;
    if (useTexture == 1) {
        vec2 finalUV = TexCoords * uvScale + uvOffset;
        tSample = texture(tex0, finalUV);
        if (textureBlendMode == 0) albedo *= tSample.rgb;
        else albedo = tSample.rgb;
    }
    if (texAlphaCutout == 1 && useTexture == 1 && tSample.a < 0.42) discard;

    if (emissiveFactor > 0.5) {
        vec3 glow = albedo * 1.35;
        FragColor = vec4(glow, 1.0);
        return;
    }
    if (lightingModel == 1) {
        FragColor = vec4(GouraudLight * albedo + albedo * 0.12, 1.0);
        return;
    }
    vec3 baseCol = albedo;
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 result = vec3(0.0);
    
    if (directionalLightEnabled == 1) result += CalculateDirectionalLight(norm, viewDir, baseCol);
    if (pointLightsEnabled == 1) {
        for(int i = 0; i < MAX_POINT_LIGHTS; i++) {
            if(pointLights[i].enabled == 1) result += CalculatePointLight(pointLights[i], norm, viewDir, FragPos, baseCol);
        }
    }
    if (spotLight.enabled == 1) result += CalculateSpotLight(spotLight, norm, viewDir, FragPos, baseCol);
    result += baseCol * 0.20; // Minimum ambient
    FragColor = vec4(result, 1.0);
}
)";

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[1024];
        glGetShaderInfoLog(shader, 1024, NULL, infoLog);
        std::cerr << "Shader error: " << infoLog << "\n";
    }
    return shader;
}

GLuint createShaderProgram() {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if(!ok) {
        char log[2048];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "Program link failed:\n" << log << "\n";
        glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

glm::mat4 customPerspective(float fovDeg, float aspect, float near, float far) {
    float t = tan(glm::radians(fovDeg) * 0.5f);
    glm::mat4 p(0);
    p[0][0] = 1.0f/(aspect*t); p[1][1] = 1.0f/t;
    p[2][2] = -(far+near)/(far-near); p[2][3] = -1.0f;
    p[3][2] = -2.0f*far*near/(far-near);
    return p;
}

// GEOMETRY SETUP
void setupCube() {
    float v[] = {
        -0.5f,-0.5f,-0.5f, 0,0,-1, 0,0,  0.5f,-0.5f,-0.5f, 0,0,-1, 1,0,  0.5f,0.5f,-0.5f, 0,0,-1, 1,1,
        0.5f,0.5f,-0.5f, 0,0,-1, 1,1, -0.5f,0.5f,-0.5f, 0,0,-1, 0,1, -0.5f,-0.5f,-0.5f, 0,0,-1, 0,0,
        -0.5f,-0.5f, 0.5f, 0,0,1, 0,0,  0.5f,-0.5f, 0.5f, 0,0,1, 1,0,  0.5f,0.5f, 0.5f, 0,0,1, 1,1,
        0.5f,0.5f, 0.5f, 0,0,1, 1,1, -0.5f,0.5f, 0.5f, 0,0,1, 0,1, -0.5f,-0.5f, 0.5f, 0,0,1, 0,0,
        -0.5f, 0.5f, 0.5f,-1,0,0, 1,1, -0.5f, 0.5f,-0.5f,-1,0,0, 0,1, -0.5f,-0.5f,-0.5f,-1,0,0, 0,0,
        -0.5f,-0.5f,-0.5f,-1,0,0, 0,0, -0.5f,-0.5f, 0.5f,-1,0,0, 1,0, -0.5f, 0.5f, 0.5f,-1,0,0, 1,1,
        0.5f, 0.5f, 0.5f, 1,0,0, 0,1,  0.5f, 0.5f,-0.5f, 1,0,0, 1,1,  0.5f,-0.5f,-0.5f, 1,0,0, 1,0,
        0.5f,-0.5f,-0.5f, 1,0,0, 1,0,  0.5f,-0.5f, 0.5f, 1,0,0, 0,0,  0.5f, 0.5f, 0.5f, 1,0,0, 0,1,
        -0.5f,-0.5f,-0.5f, 0,-1,0, 0,0,  0.5f,-0.5f,-0.5f, 0,-1,0, 1,0,  0.5f,-0.5f, 0.5f, 0,-1,0, 1,1,
        0.5f,-0.5f, 0.5f, 0,-1,0, 1,1, -0.5f,-0.5f, 0.5f, 0,-1,0, 0,1, -0.5f,-0.5f,-0.5f, 0,-1,0, 0,0,
        -0.5f, 0.5f,-0.5f, 0,1,0, 0,1,  0.5f, 0.5f,-0.5f, 0,1,0, 1,1,  0.5f, 0.5f, 0.5f, 0,1,0, 1,0,
        0.5f, 0.5f, 0.5f, 0,1,0, 1,0, -0.5f, 0.5f, 0.5f, 0,1,0, 0,0, -0.5f, 0.5f,-0.5f, 0,1,0, 0,1
    };
    glGenVertexArrays(1,&cubeVAO); glGenBuffers(1,&cubeVBO);
    glBindVertexArray(cubeVAO); glBindBuffer(GL_ARRAY_BUFFER,cubeVBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

void setupPyramid() {
    float v[] = {
        0,1,0, 0,0.8,-0.6, 0.5,1,   -0.5,0,-0.5, 0,0.8,-0.6, 0,0,   0.5,0,-0.5, 0,0.8,-0.6, 1,0,
        0,1,0, 0.6,0.8,0, 0.5,1,    0.5,0,-0.5, 0.6,0.8,0, 0,0,    0.5,0,0.5, 0.6,0.8,0, 1,0,
        0,1,0, 0,0.8,0.6, 0.5,1,    0.5,0,0.5, 0,0.8,0.6, 0,0,   -0.5,0,0.5, 0,0.8,0.6, 1,0,
        0,1,0,-0.6,0.8,0, 0.5,1,   -0.5,0,0.5,-0.6,0.8,0, 0,0,   -0.5,0,-0.5,-0.6,0.8,0, 1,0
    };
    glGenVertexArrays(1,&pyramidVAO); glGenBuffers(1,&pyramidVBO);
    glBindVertexArray(pyramidVAO); glBindBuffer(GL_ARRAY_BUFFER,pyramidVBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

void setupSphere(int slices=20, int stacks=20) {
    std::vector<float> verts;
    for(int i=0;i<stacks;i++) {
        float V1=i/(float)stacks, phi1=V1*glm::pi<float>();
        float V2=(i+1)/(float)stacks, phi2=V2*glm::pi<float>();
        for(int j=0;j<=slices;j++) {
            float U=j/(float)slices, theta=U*2.0f*glm::pi<float>();
            float X1=cos(theta)*sin(phi1), Y1=cos(phi1), Z1=sin(theta)*sin(phi1);
            verts.insert(verts.end(),{X1,Y1,Z1,X1,Y1,Z1, U,V1});
            float X2=cos(theta)*sin(phi2), Y2=cos(phi2), Z2=sin(theta)*sin(phi2);
            verts.insert(verts.end(),{X2,Y2,Z2,X2,Y2,Z2, U,V2});
        }
    }
    glGenVertexArrays(1,&sphereVAO); glGenBuffers(1,&sphereVBO);
    glBindVertexArray(sphereVAO); glBindBuffer(GL_ARRAY_BUFFER,sphereVBO);
    glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(float),verts.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

void setupCandle() {
    float v[] = {
        -0.08f,0,-0.08f, -1,0,0, 0,0,  -0.08f,0.4f,-0.08f, -1,0,0, 0,1,  -0.08f,0.4f,0.08f, -1,0,0, 1,1,
        -0.08f,0.4f,0.08f, -1,0,0, 1,1,  -0.08f,0,0.08f, -1,0,0, 1,0,  -0.08f,0,-0.08f, -1,0,0, 0,0,
        0.08f,0,-0.08f, 1,0,0, 0,0,   0.08f,0.4f,-0.08f, 1,0,0, 0,1,   0.08f,0.4f,0.08f, 1,0,0, 1,1,
        0.08f,0.4f,0.08f, 1,0,0, 1,1,   0.08f,0,0.08f, 1,0,0, 1,0,   0.08f,0,-0.08f, 1,0,0, 0,0,
        -0.08f,0,-0.08f, 0,0,-1, 0,0,   0.08f,0,-0.08f, 0,0,-1, 1,0,   0.08f,0.4f,-0.08f, 0,0,-1, 1,1,
        0.08f,0.4f,-0.08f, 0,0,-1, 1,1,  -0.08f,0.4f,-0.08f, 0,0,-1, 0,1,  -0.08f,0,-0.08f, 0,0,-1, 0,0,
        -0.08f,0,0.08f, 0,0,1, 0,0,   0.08f,0,0.08f, 0,0,1, 1,0,   0.08f,0.4f,0.08f, 0,0,1, 1,1,
        0.08f,0.4f,0.08f, 0,0,1, 1,1,  -0.08f,0.4f,0.08f, 0,0,1, 0,1,  -0.08f,0,0.08f, 0,0,1, 0,0
    };
    glGenVertexArrays(1,&candleVAO); glGenBuffers(1,&candleVBO);
    glBindVertexArray(candleVAO); glBindBuffer(GL_ARRAY_BUFFER,candleVBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

void setupCylinder(int slices = 20) {
    std::vector<float> verts;
    for(int i = 0; i < slices; i++) {
        float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
        float u2 = (float)(i+1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
        float x1 = cos(theta1), z1 = sin(theta1);
        float x2 = cos(theta2), z2 = sin(theta2);
        
        verts.insert(verts.end(), {x1,0,z1, x1,0,z1, u1,0.0f});
        verts.insert(verts.end(), {x2,0,z2, x2,0,z2, u2,0.0f});
        verts.insert(verts.end(), {x2,1,z2, x2,0,z2, u2,1.0f});
        
        verts.insert(verts.end(), {x1,0,z1, x1,0,z1, u1,0.0f});
        verts.insert(verts.end(), {x2,1,z2, x2,0,z2, u2,1.0f});
        verts.insert(verts.end(), {x1,1,z1, x1,0,z1, u1,1.0f});
    }
    cylinderVerticesCount = verts.size() / 8;
    glGenVertexArrays(1,&cylinderVAO); glGenBuffers(1,&cylinderVBO);
    glBindVertexArray(cylinderVAO); glBindBuffer(GL_ARRAY_BUFFER,cylinderVBO);
    glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(float),verts.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

void setupDoorCylinder(int slices = 36) {
    std::vector<float> verts;
    for(int i = 0; i < slices; i++) {
        int front = slices / 4;
        if (i == front || i == front - 1) continue; 
        
        float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
        float u2 = (float)(i+1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
        float x1 = cos(theta1), z1 = sin(theta1);
        float x2 = cos(theta2), z2 = sin(theta2);
        
        verts.insert(verts.end(), {x1,0,z1, x1,0,z1, u1,0.0f});
        verts.insert(verts.end(), {x2,0,z2, x2,0,z2, u2,0.0f});
        verts.insert(verts.end(), {x2,1,z2, x2,0,z2, u2,1.0f});
        
        verts.insert(verts.end(), {x1,0,z1, x1,0,z1, u1,0.0f});
        verts.insert(verts.end(), {x2,1,z2, x2,0,z2, u2,1.0f});
        verts.insert(verts.end(), {x1,1,z1, x1,0,z1, u1,1.0f});
    }
    doorCylVerticesCount = verts.size() / 8;
    glGenVertexArrays(1,&doorCylVAO); glGenBuffers(1,&doorCylVBO);
    glBindVertexArray(doorCylVAO); glBindBuffer(GL_ARRAY_BUFFER,doorCylVBO);
    glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(float),verts.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

void setupCone(int slices = 20) {
    std::vector<float> verts;
    for(int i = 0; i < slices; i++) {
        float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
        float u2 = (float)(i+1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
        float x1 = cos(theta1), z1 = sin(theta1);
        float x2 = cos(theta2), z2 = sin(theta2);
        
        verts.insert(verts.end(), {x1,0,z1, x1,0.5f,z1, u1,0.0f});
        verts.insert(verts.end(), {x2,0,z2, x2,0.5f,z2, u2,0.0f});
        verts.insert(verts.end(), {0,1,0, 0,1,0, (u1+u2)*0.5f,1.0f});
    }
    coneVerticesCount = verts.size() / 8;
    glGenVertexArrays(1,&coneVAO); glGenBuffers(1,&coneVBO);
    glBindVertexArray(coneVAO); glBindBuffer(GL_ARRAY_BUFFER,coneVBO);
    glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(float),verts.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

// Horizontal disk in XZ (y=0 local), normal +Y — for solid tower floor plates (p is center of disk at floor height).
void setupDisk(int slices = 36) {
    std::vector<float> verts;
    for(int i = 0; i < slices; i++) {
        float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
        float u2 = (float)(i + 1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
        float x1 = cos(theta1), z1 = sin(theta1);
        float x2 = cos(theta2), z2 = sin(theta2);
        verts.insert(verts.end(), {0, 0, 0, 0, 1, 0, 0.5f, 0.5f});
        verts.insert(verts.end(), {x1, 0, z1, 0, 1, 0, u1, 1.0f});
        verts.insert(verts.end(), {x2, 0, z2, 0, 1, 0, u2, 1.0f});
    }
    diskVerticesCount = (int)(verts.size() / 8);
    glGenVertexArrays(1, &diskVAO);
    glGenBuffers(1, &diskVBO);
    glBindVertexArray(diskVAO);
    glBindBuffer(GL_ARRAY_BUFFER, diskVBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
}

static void setupRingMesh(GLuint* vao, GLuint* vbo, int* vertCount, int slices, float inner) {
    std::vector<float> verts;
    for(int i = 0; i < slices; i++) {
        float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
        float u2 = (float)(i + 1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
        float x1i = cos(theta1)*inner, z1i = sin(theta1)*inner;
        float x2i = cos(theta2)*inner, z2i = sin(theta2)*inner;
        float x1o = cos(theta1), z1o = sin(theta1);
        float x2o = cos(theta2), z2o = sin(theta2);
        
        verts.insert(verts.end(), {x1i, 0, z1i, 0, 1, 0, u1, inner});
        verts.insert(verts.end(), {x1o, 0, z1o, 0, 1, 0, u1, 1.0f});
        verts.insert(verts.end(), {x2o, 0, z2o, 0, 1, 0, u2, 1.0f});
        
        verts.insert(verts.end(), {x1i, 0, z1i, 0, 1, 0, u1, inner});
        verts.insert(verts.end(), {x2o, 0, z2o, 0, 1, 0, u2, 1.0f});
        verts.insert(verts.end(), {x2i, 0, z2i, 0, 1, 0, u2, inner});
    }
    *vertCount = (int)(verts.size() / 8);
    glGenVertexArrays(1, vao);
    glGenBuffers(1, vbo);
    glBindVertexArray(*vao);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
}

void setupRing(int slices = 36, float inner = 0.35f) {
    setupRingMesh(&ringVAO, &ringVBO, &ringVerticesCount, slices, inner);
}

// Wider inner hole than default ring so spiral treads stay outside the floor annulus (no overlap with decking).
void setupRingFloor(int slices = 36, float inner = 0.52f) {
    setupRingMesh(&ringFloorVAO, &ringFloorVBO, &ringFloorVerticesCount, slices, inner);
}

void setupFlame() {
    std::vector<float> verts;
    for(int i=0;i<15;i++) {
        float V1=i/15.0f, phi1=V1*glm::pi<float>();
        float V2=(i+1)/15.0f, phi2=V2*glm::pi<float>();
        for(int j=0;j<=12;j++) {
            float U=j/12.0f, theta=U*2.0f*glm::pi<float>();
            float scale1 = sin(phi1*1.5f) * (1.0f - V1*0.3f);
            verts.insert(verts.end(), {cos(theta)*scale1*0.15f, cos(phi1)*0.3f+0.1f, sin(theta)*scale1*0.15f, 0,1,0, U,V1});
            float scale2 = sin(phi2*1.5f) * (1.0f - V2*0.3f);
            verts.insert(verts.end(), {cos(theta)*scale2*0.15f, cos(phi2)*0.3f+0.1f, sin(theta)*scale2*0.15f, 0,1,0, U,V2});
        }
    }
    glGenVertexArrays(1,&flameVAO); glGenBuffers(1,&flameVBO);
    glBindVertexArray(flameVAO); glBindBuffer(GL_ARRAY_BUFFER,flameVBO);
    glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(float),verts.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

void setupQuad() {
    float v[] = {
        -0.5f,-0.5f, 0.0f,  0,0,1,  0,0,
         0.5f,-0.5f, 0.0f,  0,0,1,  1,0,
         0.5f, 0.5f, 0.0f,  0,0,1,  1,1,
         0.5f, 0.5f, 0.0f,  0,0,1,  1,1,
        -0.5f, 0.5f, 0.0f,  0,0,1,  0,1,
        -0.5f,-0.5f, 0.0f,  0,0,1,  0,0,
    };
    glGenVertexArrays(1,&quadVAO); glGenBuffers(1,&quadVBO);
    glBindVertexArray(quadVAO); glBindBuffer(GL_ARRAY_BUFFER,quadVBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
}

// DRAWING HELPERS
void setTexUniforms(GLuint s, GLuint tex, glm::vec2 uvSc, glm::vec2 uvOff = glm::vec2(0.0f), int texAlphaCutout = 0) {
    glUniform1i(glGetUniformLocation(s,"useTexture"), tex>0?1:0);
    glUniform2fv(glGetUniformLocation(s,"uvScale"), 1, glm::value_ptr(uvSc));
    glUniform2fv(glGetUniformLocation(s,"uvOffset"), 1, glm::value_ptr(uvOff));
    glUniform1i(glGetUniformLocation(s,"texAlphaCutout"), texAlphaCutout);
    if(tex>0) { glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex); glUniform1i(glGetUniformLocation(s,"tex0"), 0); }
}

void drawCube(GLuint s, glm::vec3 p, glm::vec3 sc, glm::vec3 c, bool em=false, GLuint tex=0, glm::vec2 uvSc=glm::vec2(1.0f), glm::vec2 uvOff=glm::vec2(0.0f), int alphaCut=0) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), sc);
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, uvOff, alphaCut);
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES,0,36);
}

void drawPyramid(GLuint s, glm::vec3 p, glm::vec3 sc, glm::vec3 c, GLuint tex=0, glm::vec2 uvSc=glm::vec2(1.0f), glm::vec2 uvOff=glm::vec2(0.0f), int alphaCut=0) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), sc);
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
    setTexUniforms(s, tex, uvSc, uvOff, alphaCut);
    glBindVertexArray(pyramidVAO); glDrawArrays(GL_TRIANGLES,0,12);
}

void drawQuad(GLuint s, glm::vec3 p, glm::vec3 sc, glm::vec3 c, bool em=false, GLuint tex=0, glm::vec2 uvSc=glm::vec2(1.0f), glm::vec2 uvOff=glm::vec2(0.0f), int alphaCut=0) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), sc);
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, uvOff, alphaCut);
    glBindVertexArray(quadVAO); glDrawArrays(GL_TRIANGLES,0,6);
}

// Hogwarts house banner (vertical quad facing inward; +90° Y faces +X from left wall)
void drawHouseBanner(GLuint s, glm::vec3 center, float width, float height, float rotYDeg, GLuint tex, glm::vec3 fallbackColor) {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), center);
    m = glm::rotate(m, glm::radians(rotYDeg), glm::vec3(0,1,0));
    m = glm::scale(m, glm::vec3(width, height, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(tex ? glm::vec3(1.0f) : fallbackColor));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
    setTexUniforms(s, tex, glm::vec2(1.0f,1.0f), glm::vec2(0.0f), 0);
    glBindVertexArray(quadVAO); glDrawArrays(GL_TRIANGLES,0,6);
}

void drawSphere(GLuint s, glm::vec3 p, float r, glm::vec3 c, bool em=false, GLuint tex=0, glm::vec2 uvSc=glm::vec2(1.0f), glm::vec2 uvOff=glm::vec2(0.0f)) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, uvOff, 0);
    glBindVertexArray(sphereVAO);
    for(int i=0; i<20; i++) glDrawArrays(GL_TRIANGLE_STRIP, i*42, 42);
}

void drawCylinder(GLuint s, glm::vec3 p, float r, float h, glm::vec3 c, bool em=false, GLuint tex=0, glm::vec2 uvSc=glm::vec2(1.0f), glm::vec2 uvOff=glm::vec2(0.0f)) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r, h, r));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, uvOff, 0);
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
}

void drawDoorCylinder(GLuint s, glm::vec3 p, float r, float h, glm::vec3 c, bool em=false, GLuint tex=0, glm::vec2 uvSc=glm::vec2(1.0f), glm::vec2 uvOff=glm::vec2(0.0f)) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r, h, r));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, uvOff, 0);
    glBindVertexArray(doorCylVAO);
    glDrawArrays(GL_TRIANGLES, 0, doorCylVerticesCount);
}

void drawCone(GLuint s, glm::vec3 p, float r, float h, glm::vec3 c, bool em=false, GLuint tex=0, glm::vec2 uvSc=glm::vec2(1.0f), glm::vec2 uvOff=glm::vec2(0.0f)) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r, h, r));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, uvOff, 0);
    glBindVertexArray(coneVAO);
    glDrawArrays(GL_TRIANGLES, 0, coneVerticesCount);
}

void drawDisk(GLuint s, glm::vec3 centerY, float radius, glm::vec3 c, bool em = false, GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f)) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1.0f), centerY), glm::vec3(radius, 1.0f, radius));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, glm::vec2(0.0f), 0);
    glBindVertexArray(diskVAO);
    glDrawArrays(GL_TRIANGLES, 0, diskVerticesCount);
}

void drawRing(GLuint s, glm::vec3 centerY, float radius, glm::vec3 c, bool em = false, GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f)) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1.0f), centerY), glm::vec3(radius, 1.0f, radius));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, glm::vec2(0.0f), 0);
    glBindVertexArray(ringVAO);
    glDrawArrays(GL_TRIANGLES, 0, ringVerticesCount);
}

void drawRingFloor(GLuint s, glm::vec3 centerY, float radius, glm::vec3 c, bool em = false, GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f)) {
    glm::mat4 m = glm::scale(glm::translate(glm::mat4(1.0f), centerY), glm::vec3(radius, 1.0f, radius));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uvSc, glm::vec2(0.0f), 0);
    glBindVertexArray(ringFloorVAO);
    glDrawArrays(GL_TRIANGLES, 0, ringFloorVerticesCount);
}

void drawCandle(GLuint s, glm::vec3 p, float flicker=1.0f) {
    glm::mat4 m = glm::translate(glm::mat4(1), p);
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.95f,0.9f,0.85f)));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
    setTexUniforms(s, 0, glm::vec2(1.0f), glm::vec2(0.0f), 0);
    glBindVertexArray(candleVAO); glDrawArrays(GL_TRIANGLES,0,24);
    
    glm::vec3 flamePos = p + glm::vec3(0, 0.42f, 0);
    m = glm::translate(glm::mat4(1), flamePos);
    m = glm::scale(m, glm::vec3(0.8f + flicker*0.2f, 1.2f + flicker*0.3f, 0.8f + flicker*0.2f));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(1.0f,0.6f,0.2f) * flicker));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 1.0f);
    setTexUniforms(s, 0, glm::vec2(1.0f), glm::vec2(0.0f), 0);
    glBindVertexArray(flameVAO);
    for(int i=0; i<15; i++) glDrawArrays(GL_TRIANGLE_STRIP, i*26, 26);
}

// FIXED: Castle door with proper hinge animation (baseRotYDeg: orient the closed door in the wall plane, e.g. 90° for a north/south opening)
void drawCastleDoor(GLuint s, glm::vec3 hingePos, float angle, glm::vec3 doorSize, bool isRightDoor=false, float baseRotYDeg=0.0f) {
    float swingDir = isRightDoor ? -1.0f : 1.0f;
    glm::mat4 model = glm::translate(glm::mat4(1.0f), hingePos);
    model = glm::rotate(model, glm::radians(baseRotYDeg), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(angle * swingDir), glm::vec3(0, 1, 0));
    glm::vec3 doorCenter = glm::vec3(swingDir * doorSize.x * 0.5f, doorSize.y * 0.5f, 0.0f);
    
    // Convert door image mapping using quad
    glm::mat4 m = glm::translate(model, doorCenter);
    m = glm::scale(m, doorSize);
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(1.0f)));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
    // door-part.png is one vertical half of a door leaf — mirror for the opposite leaf
    if(doorPartTex != 0) {
        if(isRightDoor)
            setTexUniforms(s, doorPartTex, glm::vec2(-1.0f, 1.0f), glm::vec2(1.0f, 0.0f), 0);
        else
            setTexUniforms(s, doorPartTex, glm::vec2(1.0f, 1.0f), glm::vec2(0.0f, 0.0f), 0);
    } else
        setTexUniforms(s, doorTex, glm::vec2(0.52f, 0.58f), glm::vec2(0.22f, 0.17f), 0);
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
}


// Gothic window: stone frame + one glazed slab per shutter (fills opening); window-part.png cropped + alpha-cutout
void drawGothicWindow(GLuint s, glm::vec3 pos, float width, float height, float wallThickness, float rotY = 0.0f, float openAngle = 0.0f, bool drawGlass = true) {
    glm::vec3 frameColor(0.20f, 0.18f, 0.15f);
    glm::vec3 glassColor(1.0f, 1.0f, 1.0f);

    float depth = wallThickness * 0.5f;

    glm::mat4 mBase = glm::translate(glm::mat4(1.0f), pos);
    mBase = glm::rotate(mBase, glm::radians(rotY), glm::vec3(0, 1, 0));
    mBase = glm::translate(mBase, glm::vec3(0, 0, 0.01f));

    auto drawPart = [&](GLuint vao, int count, glm::mat4 parentM, glm::vec3 localOff, glm::vec3 size,
                        glm::vec3 color, float emissive, GLuint texId, glm::vec2 uvs, glm::vec2 uvo, int alphaCut) {
        glm::mat4 m = glm::translate(parentM, localOff);
        m = glm::scale(m, size);
        glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
        glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(color));
        glUniform1f(glGetUniformLocation(s,"emissiveFactor"), emissive);
        if(texId != 0) setTexUniforms(s, texId, uvs, uvo, alphaCut);
        else setTexUniforms(s, 0, glm::vec2(1.0f), glm::vec2(0.0f), 0);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, count);
    };

    float baseH = height * 0.7f;
    float archH = height * 0.3f;
    float fT = width * 0.08f;
    float fD = depth * 0.95f;

    drawPart(cubeVAO, 36, mBase, {-width*0.5f + fT*0.5f, -height*0.5f + baseH*0.5f, 0}, {fT, baseH, fD}, frameColor, 0.0f, 0, {1,1}, {0,0}, 0);
    drawPart(cubeVAO, 36, mBase, { width*0.5f - fT*0.5f, -height*0.5f + baseH*0.5f, 0}, {fT, baseH, fD}, frameColor, 0.0f, 0, {1,1}, {0,0}, 0);
    drawPart(cubeVAO, 36, mBase, {0, -height*0.5f + fT*0.5f, 0}, {width - 2*fT, fT, fD}, frameColor, 0.0f, 0, {1,1}, {0,0}, 0);
    drawPart(cubeVAO, 36, mBase, {0, -height*0.5f + baseH - fT*0.5f, 0}, {width - 2*fT, fT, fD}, frameColor, 0.0f, 0, {1,1}, {0,0}, 0);
    drawPart(pyramidVAO, 12, mBase, {0, -height*0.5f + baseH, 0}, {width, archH, fD}, frameColor, 0.0f, 0, {1,1}, {0,0}, 0);
    drawPart(cubeVAO, 36, mBase, {0, -height*0.5f + baseH*0.5f, 0}, {fT*0.5f, baseH, fD}, frameColor, 0.0f, 0, {1,1}, {0,0}, 0);

    if (drawGlass) {
    float shutterW = width * 0.5f - fT;
    float glassD = std::max(depth * 0.35f, 0.08f);
    // Single slab per leaf fills full inner height (no gap under arch)
    float innerH = height - 2.15f * fT;

    GLuint wTex = windowPartTex != 0 ? windowPartTex : windowTex;
    int glassCut = (windowPartTex != 0 && wTex == windowPartTex) ? 1 : 0;
    // window-part.png: left ~28% is exterior wall — use only u in [0.28,1] for the actual glazing half; trim V slightly
    const float wallCropU = 0.28f;
    const float uSpan = 1.0f - wallCropU;
    const float vTrimT = 0.08f;
    const float vSpan = 0.84f;
    glm::vec2 uvL0, uvOffL, uvR0, uvOffR;
    if(wTex == windowPartTex && windowPartTex != 0) {
        uvL0  = glm::vec2(uSpan, vSpan);
        uvOffL = glm::vec2(wallCropU, vTrimT);
        uvR0  = glm::vec2(-uSpan, vSpan);
        uvOffR = glm::vec2(1.0f, vTrimT);
    } else {
        uvL0  = glm::vec2(0.92f, 0.88f); uvOffL = glm::vec2(0.04f, 0.06f);
        uvR0  = glm::vec2(-0.92f, 0.88f); uvOffR = glm::vec2(0.96f, 0.06f);
    }

    glm::mat4 mHingeL = glm::translate(mBase, glm::vec3(-width*0.5f + fT, 0.0f, 0.0f));
    mHingeL = glm::rotate(mHingeL, glm::radians(openAngle), glm::vec3(0, 1, 0));
    drawPart(cubeVAO, 36, mHingeL, {shutterW*0.5f, 0.0f, 0.0f}, {shutterW, innerH, glassD}, glassColor, 0.38f, wTex, uvL0, uvOffL, glassCut);

    glm::mat4 mHingeR = glm::translate(mBase, glm::vec3(width*0.5f - fT, 0.0f, 0.0f));
    mHingeR = glm::rotate(mHingeR, glm::radians(-openAngle), glm::vec3(0, 1, 0));
    drawPart(cubeVAO, 36, mHingeR, {-shutterW*0.5f, 0.0f, 0.0f}, {shutterW, innerH, glassD}, glassColor, 0.38f, wTex, uvR0, uvOffR, glassCut);
    }
}

// Great Hall facade (no separate ground treads — the exterior stair to the clock tower is the only approach stairs).
void drawGrandEntrance(GLuint s, glm::vec3 centerPos, float angle) {
    // Arch frame - taller structure
    // Columns on side
    drawCube(s, centerPos + glm::vec3(-6.0f, 11.0f, 1.0f), {2.0f, 22.0f, 3.0f}, {0.45f, 0.40f, 0.36f}, false, wallTex, glm::vec2(0.2f, 2.2f));
    drawCube(s, centerPos + glm::vec3(6.0f, 11.0f, 1.0f), {2.0f, 22.0f, 3.0f}, {0.45f, 0.40f, 0.36f}, false, wallTex, glm::vec2(0.2f, 2.2f));
    
    // Arch top replacement (pyramid/pointed arch)
    drawPyramid(s, centerPos + glm::vec3(0, 22.0f, 1.0f), {14.0f, 10.0f, 3.0f}, {0.48f, 0.43f, 0.39f}, wallTex, glm::vec2(1.4f, 1.0f));
    
    // Double doors - properly hinged (span exact hole from -5.0 to 5.0) width 5.0 each, height 22.0
    drawCastleDoor(s, centerPos + glm::vec3(-5.0f, 0.0f, 1.5f), angle, {5.0f, 22.0f, 1.0f}, false);
    drawCastleDoor(s, centerPos + glm::vec3(5.0f, 0.0f, 1.5f), angle, {5.0f, 22.0f, 1.0f}, true);
}

// Covered Bridge between towers
void drawCoveredBridge(GLuint s, glm::vec3 start, glm::vec3 end, float width, float height) {
    glm::vec3 dir = end - start;
    float lenXZ = sqrt(dir.x*dir.x + dir.z*dir.z);
    float length = glm::length(dir);
    float yaw = atan2(dir.x, dir.z);
    float pitch = -atan2(dir.y, lenXZ); // Pitch to slope the entire assembly up/down
    
    auto applyBridgeRotations = [&](glm::mat4 m) {
        m = glm::rotate(m, yaw, glm::vec3(0, 1, 0));
        return glm::rotate(m, pitch, glm::vec3(1, 0, 0));
    };
    
    // Bridge floor (base ramp)
    glm::mat4 floorModel = applyBridgeRotations(glm::translate(glm::mat4(1.0f), start));
    floorModel = glm::translate(floorModel, glm::vec3(0, 0, length * 0.5f));
    floorModel = glm::scale(floorModel, glm::vec3(width, 0.4f, length));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(floorModel));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.52f, 0.46f, 0.42f)));
    setTexUniforms(s, wallTex, glm::vec2(width*0.2f, length*0.2f), glm::vec2(0.0f), 0);
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
    
    // Internal Stairs (if noticeable height difference)
    if (abs(dir.y) > 0.5f) {
        int numSteps = (int)(abs(dir.y) / 0.5f); // Step every 0.5 units height
        if (numSteps > 0) {
            float stepD = lenXZ / numSteps;
            for(int i = 0; i < numSteps; i++) {
                float t = (float)i / numSteps;
                glm::vec3 sCenter = start + dir * t;
                // Draw a flat step block pointing purely by yaw, NOT pitched!
                glm::mat4 stepM = glm::translate(glm::mat4(1.0f), sCenter);
                stepM = glm::rotate(stepM, yaw, glm::vec3(0, 1, 0));
                stepM = glm::translate(stepM, glm::vec3(0, 0, stepD * 0.5f));
                stepM = glm::scale(stepM, glm::vec3(width * 0.98f, 0.5f, stepD * 1.5f));
                
                glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(stepM));
                glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.58f, 0.50f, 0.44f)));
                setTexUniforms(s, stairTex, glm::vec2(width*0.2f, stepD*0.2f), glm::vec2(0.0f), 0);
                glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
            }
        }
    }
    
    // Side walls
    for(int side = -1; side <= 1; side += 2) {
        glm::mat4 wallModel = applyBridgeRotations(glm::translate(glm::mat4(1.0f), start));
        wallModel = glm::translate(wallModel, glm::vec3(side * width * 0.5f, height * 0.35f, length * 0.5f));
        wallModel = glm::scale(wallModel, glm::vec3(0.4f, height * 0.7f, length));
        glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(wallModel));
        glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.50f, 0.44f, 0.40f)));
        setTexUniforms(s, wallTex, glm::vec2(length*0.2f, height*0.1f), glm::vec2(0.0f), 0);
        glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    // Bridge roof (gabled)
    for(int side = -1; side <= 1; side += 2) {
        glm::mat4 roofModel = applyBridgeRotations(glm::translate(glm::mat4(1.0f), start));
        roofModel = glm::translate(roofModel, glm::vec3(0, height * 0.75f, length * 0.5f));
        roofModel = glm::rotate(roofModel, glm::radians(side * 30.0f), glm::vec3(0, 0, 1));
        roofModel = glm::translate(roofModel, glm::vec3(side * width * 0.3f, 0, 0));
        roofModel = glm::scale(roofModel, glm::vec3(width * 0.7f, 0.3f, length));
        glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(roofModel));
        glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.18f, 0.15f, 0.22f)));
        setTexUniforms(s, roofTex, glm::vec2(width*0.2f, length*0.2f), glm::vec2(0.0f), 0);
        glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
    }
}


// Spiral Staircase (center.y = floor level where the first tread sits). Tread radial extent stays inside floor ring inner hole.
void drawSpiralStaircase(GLuint s, glm::vec3 center, float radius, float height, int steps, float timeSec = 0.0f, GLuint tex = 0) {
    float moveSpeed = 1.0f; // steps per second
    float offsetObj = fmod(timeSec * moveSpeed, 1.0f);
    GLuint useTex = (tex != 0) ? tex : stairTex;
    const float treadW = 1.75f;
    const float treadD = 1.05f;
    const float firstLift = 0.20f;
    
    for(int i = 0; i < steps; i++) {
        float fstep = (float)i + offsetObj;
        float angle = glm::radians(fstep * 360.0f / steps * 2.5f);
        float y = center.y + firstLift + (fstep / (float)steps) * (height - firstLift);
        float x = center.x + cos(angle) * radius;
        float z = center.z + sin(angle) * radius;
        
        drawCube(s, {x, y, z}, {treadW, 0.1f, treadD}, {0.60f, 0.54f, 0.48f},
                 false, useTex, glm::vec2(0.5f, 0.15f));
    }
    drawCube(s, center + glm::vec3(0, height * 0.5f, 0), {1.2f, height + 0.4f, 1.2f},
             {0.45f, 0.40f, 0.36f}, false, wallTex, glm::vec2(0.1f, height * 0.12f));
}

// Corner Turret
void drawCornerTurret(GLuint s, glm::vec3 basePos, float height) {
    drawCube(s, basePos + glm::vec3(0, height * 0.5f, 0), {3.0f, height, 3.0f}, {0.52f, 0.46f, 0.41f});
    drawPyramid(s, basePos + glm::vec3(0, height, 0), {4.5f, 5.0f, 4.5f}, {0.22f, 0.19f, 0.25f});
    for(int i = 0; i < 3; i++) {
        float y = basePos.y + 2.0f + i * (height - 4.0f) / 2.0f;
        drawCube(s, basePos + glm::vec3(1.6f, y, 0), {0.3f, 1.2f, 0.2f}, {1.0f, 0.85f, 0.6f}, true);
        drawCube(s, basePos + glm::vec3(-1.6f, y, 0), {0.3f, 1.2f, 0.2f}, {1.0f, 0.85f, 0.6f}, true);
    }
}

static float yawForRadialElement(glm::vec3 relXZ) {
    return glm::degrees(atan2(relXZ.x, relXZ.z));
}

// Gothic opening as several narrow windows along a cylinder arc (reads as one curved frame on the round wall).
static void drawGothicWindowCylinder(GLuint s, glm::vec3 towerBase, float R, float y, float width, float height,
                                     float thetaCenter, int strips, bool drawGlass = true) {
    float halfAng = asinf(glm::clamp((width * 0.5f) / R, -0.999f, 0.999f));
    for(int i = 0; i < strips; i++) {
        float t = ((float)i + 0.5f) / (float)strips - 0.5f;
        float ang = thetaCenter + t * 2.0f * halfAng * 0.97f;
        glm::vec3 off(cos(ang) * R, y, sin(ang) * R);
        float sw = width / (float)strips * 1.06f;
        drawGothicWindow(s, towerBase + off, sw, height, 0.5f, yawForRadialElement(off), 0.0f, drawGlass);
    }
}

// Curved clock: thin slabs on the cylinder arc; hands/markers in tangent frame at center.
void drawClockFace(GLuint s, glm::vec3 towerBase, float yWorld, float towerR, float clockR, float timeSec, float theta0) {
    glm::vec3 brass(0.72f, 0.58f, 0.30f);
    glm::vec3 darkFace(0.10f, 0.11f, 0.13f);
    float spanBrass = 2.0f * asinf(glm::clamp(clockR * 2.35f / towerR, 0.03f, 0.999f));
    float spanDark = 2.0f * asinf(glm::clamp(clockR * 2.08f / towerR, 0.03f, 0.999f));
    float spanFace = 2.0f * asinf(glm::clamp(clockR * 2.02f / towerR, 0.03f, 0.999f));

    auto drawSlabRing = [&](float span, int nSeg, float heightY, float thickZ, glm::vec3 col, GLuint tex, glm::vec2 uv, float zPush) {
        for(int i = 0; i < nSeg; i++) {
            float u = ((float)i + 0.5f) / (float)nSeg - 0.5f;
            float delta = u * span;
            float th = theta0 + delta;
            float px = cos(th) * towerR, pz = sin(th) * towerR;
            glm::vec3 p = towerBase + glm::vec3(px, yWorld, pz);
            float yw = yawForRadialElement(glm::vec3(px, 0.0f, pz));
            glm::mat4 Gi = glm::translate(glm::mat4(1.0f), p);
            Gi = glm::rotate(Gi, glm::radians(yw), glm::vec3(0, 1, 0));
            float sw = towerR * (span / (float)nSeg) * 1.1f;
            glm::mat4 m = glm::translate(Gi, glm::vec3(0, 0, zPush));
            m = glm::scale(m, glm::vec3(sw, heightY, thickZ));
            glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
            glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
            glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
            setTexUniforms(s, tex, uv, glm::vec2(0.0f), 0);
            glBindVertexArray(cubeVAO);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
    };
    drawSlabRing(spanBrass, 18, clockR * 2.45f, 0.13f, brass, wallTex, glm::vec2(0.6f, 0.6f), 0.0f);
    drawSlabRing(spanDark, 16, clockR * 2.12f, 0.1f, darkFace, 0, glm::vec2(1.0f), 0.09f);
    drawSlabRing(spanFace, 14, clockR * 2.05f, 0.08f, glm::vec3(0.88f, 0.84f, 0.72f), 0, glm::vec2(1.0f), 0.15f);

    float ctrX = cos(theta0) * towerR, ctrZ = sin(theta0) * towerR;
    glm::vec3 ctr = towerBase + glm::vec3(ctrX, yWorld, ctrZ);
    float yaw0 = yawForRadialElement(glm::vec3(ctrX, 0.0f, ctrZ));
    glm::mat4 G0 = glm::translate(glm::mat4(1.0f), ctr);
    G0 = glm::rotate(G0, glm::radians(yaw0), glm::vec3(0, 1, 0));
    auto drawL = [&](glm::vec3 lp, glm::vec3 sc, glm::vec3 col, bool em = false, GLuint tex = 0, glm::vec2 uv = glm::vec2(1.0f)) {
        glm::mat4 m = glm::translate(G0, lp);
        m = glm::scale(m, sc);
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
        setTexUniforms(s, tex, uv, glm::vec2(0.0f), 0);
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    };
    for(int i = 0; i < 12; i++) {
        float ang = glm::radians(i * 30.0f - 90.0f);
        float mx = cos(ang) * clockR * 0.82f, my = sin(ang) * clockR * 0.82f;
        drawL(glm::vec3(mx, my, 0.52f), {0.34f, 0.42f, 0.22f}, brass, false, tableTex, glm::vec2(0.12f, 0.12f));
    }
    float minRad = glm::radians(fmod(timeSec * 18.0f, 360.0f));
    float hrRad = glm::radians(fmod(timeSec * 18.0f / 12.0f, 360.0f));
    glm::vec3 hingeLocal(0, 0, 0.65f);
    auto hand = [&](float ang, float len, float thick, glm::vec3 col) {
        glm::mat4 mm = glm::translate(G0, hingeLocal);
        mm = glm::rotate(mm, ang, glm::vec3(0, 0, 1));
        mm = glm::translate(mm, glm::vec3(0, len * 0.48f, 0));
        mm = glm::scale(mm, glm::vec3(thick, len, thick));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(mm));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
        setTexUniforms(s, 0, glm::vec2(1.0f), glm::vec2(0.0f), 0);
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    };
    hand(hrRad, clockR * 0.52f, 0.2f, glm::vec3(0.12f, 0.10f, 0.08f));
    hand(minRad, clockR * 0.78f, 0.14f, glm::vec3(0.14f, 0.12f, 0.10f));
}

// Curved stone stair from hall-side ground up to the round tower plinth (no covered bridges).
static void drawOutdoorHallToTowerStair(GLuint s, glm::vec3 towerBase) {
    glm::vec3 p0(0.0f, 0.55f, 74.0f);
    glm::vec3 p1(22.0f, 4.0f, 28.0f);
    glm::vec3 p2 = towerBase + glm::vec3(0.0f, 11.0f, 16.0f);
    const int n = 56;
    auto B = [&](float u) {
        float o = 1.0f - u, t = u;
        return o * o * p0 + 2.0f * o * t * p1 + t * t * p2;
    };
    for(int i = 0; i < n; i++) {
        float u0 = (float)i / (float)n, u1 = (float)(i + 1) / (float)n;
        glm::vec3 a = B(u0), c = B(u1);
        glm::vec3 mid = (a + c) * 0.5f;
        float len = glm::length(c - a);
        if(len < 0.02f) continue;
        float yaw = atan2(c.x - a.x, c.z - a.z);
        
        // Main tread
        glm::mat4 mm = glm::translate(glm::mat4(1.0f), mid);
        mm = glm::rotate(mm, yaw, glm::vec3(0, 1, 0));
        glm::mat4 mBase = glm::scale(mm, glm::vec3(5.2f, 0.34f, len + 0.05f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(mBase));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(glm::vec3(0.55f, 0.50f, 0.46f)));
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
        setTexUniforms(s, stairTex, glm::vec2(1.8f, 0.2f), glm::vec2(0.0f), 0);
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        
        // Railing curb
        if (i % 3 == 0) {
            glm::mat4 rm1 = glm::scale(glm::translate(mm, glm::vec3(2.4f, 1.25f, 0)), glm::vec3(0.4f, 2.5f, len + 0.1f));
            glm::mat4 rm2 = glm::scale(glm::translate(mm, glm::vec3(-2.4f, 1.25f, 0)), glm::vec3(0.4f, 2.5f, len + 0.1f));
            glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(rm1));
            glDrawArrays(GL_TRIANGLES, 0, 36);
            glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(rm2));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
        
        // Handrail
        glm::mat4 hm1 = glm::scale(glm::translate(mm, glm::vec3(2.4f, 2.6f, 0)), glm::vec3(0.5f, 0.2f, len + 0.1f));
        glm::mat4 hm2 = glm::scale(glm::translate(mm, glm::vec3(-2.4f, 2.6f, 0)), glm::vec3(0.5f, 0.2f, len + 0.1f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(hm1));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(glm::vec3(0.35f, 0.30f, 0.26f)));
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(hm2));
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
}

// Clock Tower Courtyard hub: round plinth, tapered shaft, radial Gothic windows/doors, clock, bell chamber,
// single exterior stone stair from hall zone to plinth landing. Cylinder/cone: local y in [0,1], p = mesh bottom.
// Storeys (see printClockTowerFloorGuide): (1) plinth landing + doors, (2) pendulum level, (3) gears + clock faces, (4) bell chamber.
void drawClockTowerHub(GLuint s, glm::vec3 base, float timeSec) {
    glm::vec3 stoneTint(1.0f, 1.0f, 1.0f); // Use full color when using brick texture
    glm::vec3 floorDark(0.28f, 0.26f, 0.24f);
    GLuint st = (wingStoneMidTex != 0) ? wingStoneMidTex : wallTex;
    const float plinthR = 16.0f;
    const float plinthH = 11.0f;
    drawCylinder(s, base + glm::vec3(0, 0, 0), plinthR, plinthH, stoneTint, false, st, glm::vec2(3.2f, 1.2f));
    drawDisk(s, base + glm::vec3(0, 0.08f, 0), plinthR * 0.92f, floorDark, false, floorTex, glm::vec2(5.0f, 5.0f));

    const float wallR = plinthR + 0.05f;
    // Add functional wooden castle doors directly against the wall gap:
    drawCastleDoor(s, base + glm::vec3(-2.8f, 11.0f, 15.8f), doorAngle, {2.8f, 9.8f, 0.4f}, false, 0.0f);
    drawCastleDoor(s, base + glm::vec3( 2.8f, 11.0f, 15.8f), doorAngle, {2.8f, 9.8f, 0.4f}, true,  0.0f);

    for(float thDeg : {0.0f, 180.0f, 270.0f}) {
        float th = glm::radians(thDeg);
        drawGothicWindowCylinder(s, base, wallR, 2.4f, 5.0f, 10.0f, th, 1, false);
    }

    const float y1 = plinthH;
    const float h1 = 34.0f, r1 = 15.5f;
    const float y2 = y1 + h1;
    const float h2 = 20.0f, r2 = 14.0f;
    const float y3 = y2 + h2;
    const float h3 = 20.0f, r3 = 13.0f;
    const float yRoof = y3 + h3;

    // Use door cylinder specifically at the bottom to leave an entry gap, solid cylinder above
    drawDoorCylinder(s, base + glm::vec3(0, y1, 0), r1, 10.5f, stoneTint, false, wallTex, glm::vec2(2.6f, 1.1f));
    drawCylinder(s, base + glm::vec3(0, y1 + 10.5f, 0), r1, h1 - 10.5f, stoneTint, false, wallTex, glm::vec2(2.6f, 2.5f));
    
    drawCylinder(s, base + glm::vec3(0, y2, 0), r2, h2, stoneTint, false, wallTex, glm::vec2(2.3f, 2.6f));
    drawCylinder(s, base + glm::vec3(0, y3, 0), r3, h3, stoneTint, false, wallTex, glm::vec2(2.0f, 2.2f));

    // Cap horizontal wall gaps exteriorly between cylinder setbacks
    drawRing(s, base + glm::vec3(0, y2, 0), r1, stoneTint, false, wallTex, glm::vec2(2.0f, 2.0f));
    drawRing(s, base + glm::vec3(0, y3, 0), r2, stoneTint, false, wallTex, glm::vec2(2.0f, 2.0f));

    // Internal spiral: treads stay radially inside drawRingFloor inner hole (wider annulus than decorative drawRing).
    if (g_clockTowerShowSpiral)
        drawSpiralStaircase(s, base + glm::vec3(0, y1, 0), 4.85f, yRoof - y1, 200, timeSec, clockTex);

    // Floor landings: ring meshes with large inner hole so decking does not intersect the spiral (see setupRingFloor).
    drawRingFloor(s, base + glm::vec3(0, y1 + 0.06f, 0), r1 - 0.2f, floorDark, false, stair2Tex, glm::vec2(4.0f, 4.0f));
    drawRingFloor(s, base + glm::vec3(0, y1 + 16.0f, 0), r1 - 0.2f, floorDark, false, stair2Tex, glm::vec2(4.0f, 4.0f));
    drawRingFloor(s, base + glm::vec3(0, y1 + 28.0f, 0), r1 - 0.2f, floorDark, false, stair2Tex, glm::vec2(4.0f, 4.0f));
    drawRingFloor(s, base + glm::vec3(0, y2 + 0.06f, 0), r2 - 0.2f, floorDark, false, stair2Tex, glm::vec2(3.5f, 3.5f));
    drawRingFloor(s, base + glm::vec3(0, y2 + 0.5f * h2, 0), r2 - 0.2f, floorDark, false, stair2Tex, glm::vec2(3.5f, 3.5f));
    drawRingFloor(s, base + glm::vec3(0, y3 + 0.06f, 0), r3 - 0.2f, floorDark, false, stair2Tex, glm::vec2(3.2f, 3.2f));
    drawRingFloor(s, base + glm::vec3(0, y3 + 0.5f * h3, 0), r3 - 0.2f, floorDark, false, stair2Tex, glm::vec2(3.2f, 3.2f));
    
    // Internal Thematic Components additions
    // Floor 1: Giant swinging pendulum clock bob mechanism
    float gearTime = timeSec * g_clockSpeedMult;
    float swingAngle = g_gearsActive ? sin(gearTime * 2.5f) * 0.5f : 0.4f;
    glm::mat4 pMat = glm::translate(glm::mat4(1), base + glm::vec3(0, y1 + 15.0f, -11.0f));
    pMat = glm::rotate(pMat, swingAngle, glm::vec3(1, 0, 0));
    glm::mat4 pPole = glm::translate(pMat, glm::vec3(0, -5.0f, 0));
    pPole = glm::scale(pPole, glm::vec3(0.3f, 10.0f, 0.3f));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(pPole));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.5f, 0.4f, 0.2f)));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
    glBindVertexArray(cylinderVAO); glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
    glm::mat4 pBob = glm::translate(pMat, glm::vec3(0, -10.0f, 0));
    pBob = glm::scale(pBob, glm::vec3(2.0f));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(pBob));
    glBindVertexArray(sphereVAO); for(int j=0; j<20; j++) glDrawArrays(GL_TRIANGLE_STRIP, j*42, 42);

    // Floor 2: Giant Rotating Power Gears
    for (int side : {-1, 1}) {
        glm::mat4 gMat = glm::translate(glm::mat4(1), base + glm::vec3(side * 11.5f, y1 + 22.0f, 0));
        gMat = glm::rotate(gMat, glm::pi<float>() * 0.5f, glm::vec3(0,0,1));
        float rotation = g_gearsActive ? (gearTime * 1.5f * side) : 0.0f;
        gMat = glm::rotate(gMat, rotation, glm::vec3(0,1,0));
        gMat = glm::scale(gMat, glm::vec3(3.5f, 0.8f, 3.5f));
        glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(gMat));
        glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.3f, 0.25f, 0.2f)));
        glBindVertexArray(cylinderVAO); glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
    }
    
    // Floor 2 (Clock Level): Central Clock Drive Shaft
    glm::mat4 shaft = glm::translate(glm::mat4(1), base + glm::vec3(0, y1 + 22.0f, 11.25f));
    shaft = glm::rotate(shaft, glm::pi<float>()*0.5f, glm::vec3(1,0,0));
    shaft = glm::rotate(shaft, g_gearsActive ? gearTime : 0.0f, glm::vec3(0,1,0));
    shaft = glm::scale(shaft, glm::vec3(0.6f, 8.5f, 0.6f));
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(shaft));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.2f, 0.18f, 0.15f)));
    glBindVertexArray(cylinderVAO); glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
    
    // Top Floor (Bell Tower Level): Giant Bronze Hanging Bell
    float bellSwing = g_bellRinging ? sin(timeSec * 4.0f) * 0.4f : 0.0f;
    glm::mat4 bMat = glm::translate(glm::mat4(1), base + glm::vec3(0, y3 + h3 - 0.5f, -9.0f));
    bMat = glm::rotate(bMat, bellSwing, glm::vec3(1, 0, 0));
    
    // Bell Cone
    drawCone(s, base + glm::vec3(0, y3 + h3 - 6.0f, -9.0f), 2.5f, 4.0f, glm::vec3(0.7f, 0.45f, 0.2f), g_bellRinging, insideTex, glm::vec2(1.0f));
    // Bell support
    drawCylinder(s, base + glm::vec3(0, y3 + h3 - 6.0f, -9.0f), 0.2f, 6.0f, glm::vec3(0.2f, 0.2f, 0.2f), false, wallTex, glm::vec2(1.0f));

    const float wr1 = r1 + 0.2f;
    const float wr3 = r3 + 0.2f;
    for(float wy = y1 + 8.0f; wy < y2 - 4.0f; wy += 11.0f) {
        for(int k = 0; k < 4; k++) {
            float wAng = glm::radians((float)k * 90.0f + 18.0f);
            drawGothicWindowCylinder(s, base, wr1, wy, 2.4f, 5.5f, wAng, 3);
        }
    }
    drawClockFace(s, base, y1 + 22.0f, wr1, 5.25f, timeSec, glm::pi<float>() * 0.5f);
    float bcY = y3 + 0.55f * h3;
    for(int k = 0; k < 8; k++) {
        float wAng = glm::radians((float)k * 45.0f);
        drawGothicWindowCylinder(s, base, wr3, bcY, 3.0f, 7.5f, wAng, 4);
    }
    drawSphere(s, base + glm::vec3(0, y3 + 0.62f * h3, 0), 2.6f, glm::vec3(0.92f, 0.88f, 0.82f), false, wallTex, glm::vec2(2.5f, 2.5f));
    const float roofH = 16.0f;
    const float roofSeal = 0.07f;
    drawCone(s, base + glm::vec3(0, yRoof - roofSeal, 0), 11.5f, roofH + roofSeal, glm::vec3(0.16f, 0.15f, 0.20f), false, roofTex, glm::vec2(2.2f, 2.8f));
    drawCone(s, base + glm::vec3(0, yRoof + roofH, 0), 1.1f, 3.8f, glm::vec3(0.55f, 0.52f, 0.48f), false, roofTex, glm::vec2(0.4f, 1.0f));
    drawSphere(s, base + glm::vec3(14.0f, plinthH + 1.2f, 0.0f), 1.7f, glm::vec3(1.0f, 1.0f, 1.0f), false, stairTex, glm::vec2(1.8f, 1.8f));
    drawCone(s, base + glm::vec3(-14.0f, plinthH + 1.2f, 0.0f), 1.4f, 3.2f, glm::vec3(1.0f, 1.0f, 1.0f), false, roofTex, glm::vec2(1.2f, 1.6f));

    if (g_clockTowerFloorHighlight > 0) {
        glm::vec3 hl(0.30f, 0.75f, 0.38f);
        float hy = 0.f, hr = 0.f;
        switch (g_clockTowerFloorHighlight) {
            case 1: hy = plinthH * 0.52f; hr = plinthR * 0.92f; break;
            case 2: hy = y1 + 16.0f; hr = r1 - 0.2f; break;
            case 3: hy = y1 + 22.0f; hr = r1 - 0.2f; break;
            case 4: hy = y3 + 0.52f * h3; hr = r3 - 0.2f; break;
            default: break;
        }
        if (hy > 0.001f) {
            glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(hl));
            glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 1.0f);
            if (g_clockTowerFloorHighlight == 1)
                drawRing(s, base + glm::vec3(0, hy, 0), hr, hl, true, 0, glm::vec2(1.0f));
            else
                drawRingFloor(s, base + glm::vec3(0, hy, 0), hr, hl, true, 0, glm::vec2(1.0f));
            glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
        }
    }

    drawOutdoorHallToTowerStair(s, base);
}

// Viaduct Bridge
void drawViaductBridge(GLuint s, glm::vec3 start, glm::vec3 end) {
    float length = glm::length(end - start);
    glm::vec3 dir = glm::normalize(end - start);
    for(int i = 0; i < 6; i++) {
        float t = i / 5.0f;
        glm::vec3 pos = start + dir * t * length;
        drawCube(s, pos + glm::vec3(0, 8.0f, 0), {12.0f, 1.0f, 4.0f}, {0.55f, 0.49f, 0.44f});
        if(i > 0 && i < 5) {
            drawSphere(s, pos + glm::vec3(0, 3.0f, 0), 3.5f, {0.48f, 0.42f, 0.38f}, false);
            drawCube(s, pos + glm::vec3(0, 0.5f, 0), {2.0f, 6.0f, 2.0f}, {0.45f, 0.40f, 0.36f});
        }
    }
    for(int side = -1; side <= 1; side += 2) {
        for(float z = 0; z < length; z += 2.5f) {
            glm::vec3 battPos = start + dir * z + glm::vec3(side * 5.5f, 9.2f, 0);
            drawCube(s, battPos, {1.2f, 1.5f, 1.2f}, {0.47f, 0.41f, 0.36f});
        }
    }
}

// Library wing: shell, roof, Gothic windows, double doors, shelves with solid-colour books, tables/chairs
void drawLibraryInterior(GLuint s, glm::vec3 basePos, float width, float height, float length) {
    glm::vec3 wt(0.92f, 0.88f, 0.82f);
    glm::vec3 woodOnTex(1.0f, 1.0f, 1.0f);

    // --- Exterior masonry shell ---
    drawCube(s, basePos + glm::vec3(0, height * 0.5f, 0), {width, height, length}, wt, false, wallTex, glm::vec2((width + length) * 0.07f, height * 0.16f));
    drawCube(s, basePos + glm::vec3(0, height + 0.55f, 0), {width + 1.2f, 1.1f, length + 1.2f}, woodOnTex, false, tableTex, glm::vec2(5.0f, 0.45f));
    float roofH = height * 0.34f;
    drawPyramid(s, basePos + glm::vec3(0, height + 1.15f, 0), {width + 2.5f, roofH, length + 2.5f}, glm::vec3(0.88f, 0.86f, 0.9f), roofTex, glm::vec2((width + length) * 0.07f, roofH * 0.22f));

    // --- Floor & inner ceiling (panelled) ---
    drawCube(s, basePos + glm::vec3(0, 0.55f, 0), {width * 0.97f, 1.1f, length * 0.97f}, glm::vec3(1.0f), false, floorTex, glm::vec2(width * 0.12f, length * 0.12f));
    drawCube(s, basePos + glm::vec3(0, height - 0.55f, 0), {width * 0.94f, 1.05f, length * 0.94f}, wt, false, insideTex, glm::vec2(length * 0.1f, width * 0.1f));

    // --- Tall Gothic windows on long east/west faces (±X) ---
    float wyWin = height * 0.38f;
    for(float zz = -length * 0.5f + 11.0f; zz < length * 0.5f - 9.0f; zz += 17.0f) {
        drawGothicWindow(s, basePos + glm::vec3(width * 0.5f - 0.48f, wyWin, zz), 7.5f, 14.0f, 1.9f, 90.0f);
        drawGothicWindow(s, basePos + glm::vec3(-width * 0.5f + 0.48f, wyWin, zz), 7.5f, 14.0f, 1.9f, -90.0f);
    }
    // North/south end windows (±Z) — skip center bay where doors sit on +Z
    for(float wx = -width * 0.5f + 8.0f; wx < width * 0.5f - 6.0f; wx += 10.0f) {
        drawGothicWindow(s, basePos + glm::vec3(wx, wyWin * 0.95f, -length * 0.5f + 0.48f), 6.0f, 11.0f, 1.75f, 180.0f);
    }
    for(float wx = -width * 0.5f + 8.0f; wx < width * 0.5f - 6.0f; wx += 10.0f) {
        if(fabs(wx) < 7.0f) continue;
        drawGothicWindow(s, basePos + glm::vec3(wx, wyWin * 0.95f, length * 0.5f - 0.48f), 6.0f, 11.0f, 1.75f, 0.0f);
    }

    // --- Double doors on +Z face; baseRotY 0 so leaves sit in the wall plane ---
    float doorHalfW = 3.2f;
    float doorH = 14.0f;
    // Shift door exactly onto the boundary so it pokes through both inside and outside faces
    float zDoor = length * 0.5f;
    drawCastleDoor(s, basePos + glm::vec3(-doorHalfW, 0.0f, zDoor), 0.0f, {doorHalfW, doorH, 1.2f}, false, 0.0f);
    drawCastleDoor(s, basePos + glm::vec3( doorHalfW, 0.0f, zDoor), 0.0f, {doorHalfW, doorH, 1.2f}, true, 0.0f);

    float shelfH = height - 6.0f;
    float r = width * 0.5f;
    // Keep shelf mass inside the wall (past Gothic window reveal at ±(r-0.48)) so nothing reads through the façade
    const float shelfInset = 0.68f;
    const float shelfHalfW = 1.72f;
    const float shelfCxL = -r + shelfInset + shelfHalfW;
    const float shelfCxR =  r - shelfInset - shelfHalfW;

    // --- Bookshelves; shelf boards textured; books = spine + covers + page block (solid colours, no texture) ---
    auto leatherPalette = [](float u) -> glm::vec3 {
        static const glm::vec3 pal[6] = {
            {0.38f, 0.12f, 0.10f}, {0.12f, 0.22f, 0.14f}, {0.14f, 0.16f, 0.38f},
            {0.42f, 0.30f, 0.14f}, {0.22f, 0.18f, 0.18f}, {0.35f, 0.14f, 0.12f}
        };
        int k = (int)floor(fmod((double)fabs(u) * 13.7 + 100.0, 6.0));
        if (k < 0) k += 6;
        if (k > 5) k = 5;
        return pal[k];
    };
    auto drawBookLeft = [&](float z, float yShelf, glm::vec3 cov, glm::vec3 pg) {
        float h = 0.72f + fmod(z * 1.17f + yShelf * 2.3f, 0.38f);
        float dep = 0.26f + fmod(z * 2.1f, 0.14f);
        float zW = 0.34f + fmod(yShelf * 1.9f, 0.12f);
        float xSp = -r + 0.62f;
        float yc = yShelf + 0.11f + h * 0.5f;
        drawCube(s, basePos + glm::vec3(xSp + 0.055f, yc, z), {0.10f, h * 0.98f, zW * 0.96f}, cov * glm::vec3(0.48f, 1.0f, 0.95f));
        drawCube(s, basePos + glm::vec3(xSp + 0.11f + dep * 0.48f, yc, z), {dep * 0.92f, h * 0.97f, zW}, cov);
        drawCube(s, basePos + glm::vec3(xSp + 0.11f + dep * 0.62f, yc + h * 0.28f, z), {dep * 0.42f, h * 0.14f, zW * 0.86f}, pg);
    };
    auto drawBookRight = [&](float z, float yShelf, glm::vec3 cov, glm::vec3 pg) {
        float h = 0.72f + fmod(z * 1.23f + yShelf * 2.1f, 0.38f);
        float dep = 0.26f + fmod(z * 2.0f, 0.14f);
        float zW = 0.34f + fmod(yShelf * 1.85f, 0.12f);
        float xSp = r - 0.62f;
        float yc = yShelf + 0.11f + h * 0.5f;
        drawCube(s, basePos + glm::vec3(xSp - 0.055f, yc, z), {0.10f, h * 0.98f, zW * 0.96f}, cov * glm::vec3(0.48f, 1.0f, 0.95f));
        drawCube(s, basePos + glm::vec3(xSp - 0.11f - dep * 0.48f, yc, z), {dep * 0.92f, h * 0.97f, zW}, cov);
        drawCube(s, basePos + glm::vec3(xSp - 0.11f - dep * 0.62f, yc + h * 0.28f, z), {dep * 0.42f, h * 0.14f, zW * 0.86f}, pg);
    };
    const glm::vec3 pageC(0.93f, 0.90f, 0.82f);

    for(float zz = -length * 0.5f + 4.0f; zz < length * 0.5f - 3.0f; zz += 5.0f) {
        drawCube(s, basePos + glm::vec3(-r + shelfInset * 0.5f + 0.22f, shelfH * 0.5f + 1.0f, zz), {0.55f, shelfH, 5.05f}, woodOnTex, false, tableTex, glm::vec2(1.2f, 2.8f));
        drawCube(s, basePos + glm::vec3(r - shelfInset * 0.5f - 0.22f, shelfH * 0.5f + 1.0f, zz), {0.55f, shelfH, 5.05f}, woodOnTex, false, tableTex, glm::vec2(1.2f, 2.8f));
        drawCube(s, basePos + glm::vec3(shelfCxL, shelfH * 0.5f + 1.0f, zz - 2.5f), {shelfHalfW * 2.0f - 0.15f, shelfH, 0.4f}, woodOnTex, false, tableTex, glm::vec2(1.2f, 2.8f));
        drawCube(s, basePos + glm::vec3(shelfCxR, shelfH * 0.5f + 1.0f, zz - 2.5f), {shelfHalfW * 2.0f - 0.15f, shelfH, 0.4f}, woodOnTex, false, tableTex, glm::vec2(1.2f, 2.8f));
        for(float sy = 2.0f; sy < shelfH; sy += 2.05f) {
            drawCube(s, basePos + glm::vec3(shelfCxL, sy, zz), {shelfHalfW * 2.0f, 0.2f, 5.15f}, glm::vec3(0.45f, 0.28f, 0.18f), false, tableTex, glm::vec2(2.0f, 0.15f));
            drawCube(s, basePos + glm::vec3(shelfCxR, sy, zz), {shelfHalfW * 2.0f, 0.2f, 5.15f}, glm::vec3(0.42f, 0.26f, 0.17f), false, tableTex, glm::vec2(2.0f, 0.15f));
            for(int bi = 0; bi < 13; bi++) {
                float bz = zz - 2.42f + bi * 0.38f;
                float u = zz * 0.09f + sy * 0.13f + bi * 0.27f;
                glm::vec3 cov = leatherPalette(u);
                drawBookLeft(bz, sy, cov, pageC);
                cov = leatherPalette(u + 1.7f);
                drawBookRight(bz, sy, cov, pageC);
            }
        }
    }

    // ── SLIDING LADDERS leaning against INNER FACE of bookshelves ────────────
    // Ladders lean from shelf inner face into the room (toward room centre)
    {
        glm::vec3 ladderCol(0.38f, 0.24f, 0.14f);
        float ladderH  = shelfH - 1.5f;
        int   numRungs = 10;

        for(float zz = -length * 0.5f + 9.0f; zz < length * 0.5f - 8.0f; zz += 15.0f) {
            for(int side : {-1, 1}) {
                // Inner face X of the shelf (the face that faces toward room centre)
                // Left shelf  (side=-1): inner face at shelfCxL + shelfHalfW  (positive X direction)
                // Right shelf (side=+1): inner face at shelfCxR - shelfHalfW  (negative X direction)
                float innerFaceX = (side == -1)
                    ? (shelfCxL + shelfHalfW + 0.05f)   // just off the left-shelf inner face
                    : (shelfCxR - shelfHalfW - 0.05f);  // just off the right-shelf inner face
                // Lean direction: toward room centre (opposite to side)
                float intoRoom = -(float)side;
                float topX = innerFaceX;                      // top rests against shelf
                float botX = innerFaceX + intoRoom * 2.2f;   // foot plants into room

                // Two side rails
                for(float dz : {-0.28f, 0.28f}) {
                    drawCube(s, basePos + glm::vec3((topX+botX)*0.5f, ladderH*0.5f+1.0f, zz+dz),
                             {0.13f, ladderH*1.02f, 0.13f}, ladderCol, false, tableTex, glm::vec2(0.1f,1.5f));
                }
                // Rungs evenly spaced
                for(int ri = 0; ri <= numRungs; ri++) {
                    float frac = (float)ri / numRungs;
                    float rx   = topX*(1.0f-frac) + botX*frac;  // top at shelf, foot in room
                    float ry   = 1.0f + frac * ladderH;          // bottom at floor, top at shelfH
                    drawCube(s, basePos + glm::vec3(rx, ry, zz),
                             {0.11f, 0.12f, 0.62f}, ladderCol, false, tableTex, glm::vec2(0.3f,0.1f));
                }
            }
        }
    }

    auto chairFaceX = [&](glm::vec3 seatCenter, float faceSign) {
        glm::vec3 ch = chairTex ? glm::vec3(1.0f) : glm::vec3(0.55f, 0.45f, 0.38f);
        float syc = seatCenter.y;
        // Seat
        drawCube(s, seatCenter, {1.1f, 0.38f, 1.1f}, ch, false, chairTex, glm::vec2(0.85f, 0.85f));
        // Backrest placed along X (made taller)
        drawCube(s, seatCenter + glm::vec3(faceSign * 0.52f, 0.5f, 0.0f), {0.15f, 1.3f, 1.1f}, ch, false, chairTex, glm::vec2(1.0f, 0.9f));
        // Legs (made longer to reach the ground which is at 1.0f)
        float ly = syc - 0.5f; // if seat is 2.05, ly=1.55. Height=1.1, bottom is 1.0
        drawCube(s, seatCenter + glm::vec3(-0.42f, ly, -0.42f), {0.1f, 1.1f, 0.1f}, ch, false, chairTex, glm::vec2(0.12f, 0.6f));
        drawCube(s, seatCenter + glm::vec3(0.42f, ly, -0.42f), {0.1f, 1.1f, 0.1f}, ch, false, chairTex, glm::vec2(0.12f, 0.6f));
        drawCube(s, seatCenter + glm::vec3(-0.42f, ly, 0.42f), {0.1f, 1.1f, 0.1f}, ch, false, chairTex, glm::vec2(0.12f, 0.6f));
        drawCube(s, seatCenter + glm::vec3(0.42f, ly, 0.42f), {0.1f, 1.1f, 0.1f}, ch, false, chairTex, glm::vec2(0.12f, 0.6f));
    };

    glm::vec3 tblTint = tableTex ? glm::vec3(1.0f) : glm::vec3(0.45f, 0.3f, 0.2f);
    // Draw reading tables, chairs, and table candles
    for(float tz = -length * 0.5f + 9.0f; tz < length * 0.5f - 16.0f; tz += 18.0f) {
        for(float tx : {-6.0f, 6.0f}) {
            drawCube(s, basePos + glm::vec3(tx, 3.6f, tz), {5.0f, 0.45f, 9.0f}, tblTint, false, tableTex, glm::vec2(1.0f, 2.0f));
            drawCube(s, basePos + glm::vec3(tx - 1.8f, 1.85f, tz - 3.5f), {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex, glm::vec2(0.15f, 1.8f));
            drawCube(s, basePos + glm::vec3(tx + 1.8f, 1.85f, tz - 3.5f), {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex, glm::vec2(0.15f, 1.8f));
            drawCube(s, basePos + glm::vec3(tx - 1.8f, 1.85f, tz + 3.5f), {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex, glm::vec2(0.15f, 1.8f));
            drawCube(s, basePos + glm::vec3(tx + 1.8f, 1.85f, tz + 3.5f), {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex, glm::vec2(0.15f, 1.8f));
            
            // Desk books: spine + covers + page strip (solid colours)
            {
                glm::vec3 covO(0.32f, 0.14f, 0.12f), pg(0.93f, 0.90f, 0.82f);
                drawCube(s, basePos + glm::vec3(tx - 1.1f, 3.90f, tz + 0.4f), {0.09f, 0.28f, 1.85f}, covO * glm::vec3(0.5f, 1.0f, 1.0f));
                drawCube(s, basePos + glm::vec3(tx - 0.85f, 3.90f, tz + 0.4f), {0.38f, 0.26f, 1.9f}, covO);
                drawCube(s, basePos + glm::vec3(tx - 0.78f, 3.96f, tz + 0.4f), {0.22f, 0.08f, 1.75f}, pg);
                drawCube(s, basePos + glm::vec3(tx + 0.55f, 3.91f, tz - 0.5f), {0.08f, 0.26f, 1.4f}, covO * glm::vec3(0.5f, 1.0f, 1.0f));
                drawCube(s, basePos + glm::vec3(tx + 0.72f, 3.91f, tz - 0.5f), {0.32f, 0.24f, 1.45f}, covO);
                drawCube(s, basePos + glm::vec3(tx + 0.78f, 3.97f, tz - 0.5f), {0.18f, 0.07f, 1.32f}, pg);
            }
            
            // Candles (geom + matches the pushed lights in global candles vector)
            drawCandle(s, basePos + glm::vec3(tx, 4.3f, tz), 0.8f);

            // Chairs always facing their respective table!
            // Left table (tx = -6.0f) inside aisle chair faces Right (+X), so backrest on Left (-X). faceSign = -1.0f
            // Left table (tx = -6.0f) outside aisle chair faces Right (+X). backrest on Left. faceSign = -1.0f
            // Wait, chair on the outside of Left Table is at tx-3.2f. It must face RIGHT (+X). Backrest at -X => -1.0f
            // Chair on the inside of Left Table is at tx+3.2f. It must face LEFT (-X). Backrest at +X => 1.0f
            chairFaceX(basePos + glm::vec3(tx - 3.2f, 2.05f, tz - 2.0f), -1.0f);
            chairFaceX(basePos + glm::vec3(tx - 3.2f, 2.05f, tz + 0.0f), -1.0f);
            chairFaceX(basePos + glm::vec3(tx - 3.2f, 2.05f, tz + 2.0f), -1.0f);
            chairFaceX(basePos + glm::vec3(tx + 3.2f, 2.05f, tz - 2.0f), 1.0f);
            chairFaceX(basePos + glm::vec3(tx + 3.2f, 2.05f, tz + 0.0f), 1.0f);
            chairFaceX(basePos + glm::vec3(tx + 3.2f, 2.05f, tz + 2.0f), 1.0f);
        }
    }
}

// Hogwarts-style classroom block: central corridor with repeating doors, two teaching rooms,
// fully modelled student&teacher desks + chairs, framed blackboard, scroll shelves, banners.
void drawClassroomWingInterior(GLuint s, glm::vec3 basePos, float width, float height, float length) {
    float ax = width * 0.5f;
    float az = length * 0.5f;
    glm::vec3 wt(0.80f, 0.75f, 0.70f);
    glm::vec3 woodOn(1.0f, 1.0f, 1.0f);
    // Interior plaster/panel (same language as Great Hall — insideTex + warm grey tint)
    glm::vec3 inTint(0.58f, 0.50f, 0.45f);
    GLuint wTex = (wingStoneMidTex != 0) ? wingStoneMidTex : wallTex;

    // ── EXTERIOR SHELL ───────────────────────────────────────────────────────
    drawCube(s, basePos + glm::vec3(0, height * 0.5f, 0), {width, height, length}, wt, false, wTex, glm::vec2((width + length) * 0.07f, height * 0.16f));
    drawCube(s, basePos + glm::vec3(0, height + 0.55f, 0), {width + 1.0f, 1.05f, length + 1.0f}, woodOn, false, tableTex, glm::vec2(4.0f, 0.4f));
    float roofH = height * 0.32f;
    drawPyramid(s, basePos + glm::vec3(0, height + 1.12f, 0), {width + 2.2f, roofH, length + 2.2f}, glm::vec3(0.82f, 0.80f, 0.84f), roofTex, glm::vec2((width + length) * 0.07f, roofH * 0.22f));

    // ── FLOOR & CEILING (hall-style: floor.jpg + inside.jpg) ───────────────
    drawCube(s, basePos + glm::vec3(0, 0.55f, 0), {width * 0.97f, 1.1f, length * 0.97f}, glm::vec3(0.82f, 0.72f, 0.58f), false, floorTex, glm::vec2(width * 0.11f, length * 0.11f));
    drawCube(s, basePos + glm::vec3(0, height - 0.55f, 0), {width * 0.94f, 1.05f, length * 0.94f}, glm::vec3(0.40f, 0.35f, 0.30f), false, insideTex, glm::vec2(length * 0.1f, width * 0.1f));

    // ── CENTRAL CORRIDOR PARTITION WALLS ────────────────────────────────────
    float corridorHW = 2.2f;  // half-width of corridor aisle
    float corrWallH  = height - 1.5f;
    float corrWallY  = 1.0f + corrWallH * 0.5f;
    float doorH      = 9.5f;
    float doorW      = 3.2f;

    // Repeating door segments in corridor walls
    float doorStep = (length > 30.0f) ? length / floor(length / 12.0f) : 12.0f;
    for(float dz = -az + doorStep * 0.5f; dz < az - 1.0f; dz += doorStep) {
        // Solid wall to left-of-door
        float solidBefore = dz - doorW * 0.5f - (-az + 1.0f);
        if(solidBefore > 0.5f) {
            float segC = (-az + 1.0f) + solidBefore * 0.5f;
            drawCube(s, basePos + glm::vec3(-corridorHW, corrWallY, segC), {0.45f, corrWallH, solidBefore}, inTint, false, insideTex, glm::vec2(solidBefore*0.08f, corrWallH*0.08f));
            drawCube(s, basePos + glm::vec3( corridorHW, corrWallY, segC), {0.45f, corrWallH, solidBefore}, inTint, false, insideTex, glm::vec2(solidBefore*0.08f, corrWallH*0.08f));
        }
        // Lintel above door opening
        float lintelH = corrWallH - doorH;
        float lintelY = 1.0f + doorH + lintelH * 0.5f;
        drawCube(s, basePos + glm::vec3(-corridorHW, lintelY, dz), {0.46f, lintelH, doorW + 0.6f}, inTint, false, insideTex, glm::vec2(0.4f, 0.6f));
        drawCube(s, basePos + glm::vec3( corridorHW, lintelY, dz), {0.46f, lintelH, doorW + 0.6f}, inTint, false, insideTex, glm::vec2(0.4f, 0.6f));
        // Double doors — same as Great Hall: drawCastleDoor + door-part.png (fallback door.jpg in drawCastleDoor)
        {
            float leafW = doorW * 0.5f;
            float dt = 0.55f;
            // West partition (x = -corridorHW): leaves in YZ plane, hinges on ±Z edges of opening; baseRotY = -90° aligns leaf with corridor
            drawCastleDoor(s, basePos + glm::vec3(-corridorHW, 0.0f, dz - leafW), 0.0f, {leafW, doorH, dt}, false, -90.0f);
            drawCastleDoor(s, basePos + glm::vec3(-corridorHW, 0.0f, dz + leafW), 0.0f, {leafW, doorH, dt}, true,  -90.0f);
            // East partition (x = +corridorHW): mirrored orientation
            drawCastleDoor(s, basePos + glm::vec3( corridorHW, 0.0f, dz - leafW), 0.0f, {leafW, doorH, dt}, false, 90.0f);
            drawCastleDoor(s, basePos + glm::vec3( corridorHW, 0.0f, dz + leafW), 0.0f, {leafW, doorH, dt}, true,  90.0f);
        }
        // Stone arch keystones
        drawCube(s, basePos + glm::vec3(-corridorHW, doorH + 0.65f, dz - doorW*0.5f), {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f,0.50f,0.46f));
        drawCube(s, basePos + glm::vec3(-corridorHW, doorH + 0.65f, dz + doorW*0.5f), {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f,0.50f,0.46f));
        drawCube(s, basePos + glm::vec3( corridorHW, doorH + 0.65f, dz - doorW*0.5f), {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f,0.50f,0.46f));
        drawCube(s, basePos + glm::vec3( corridorHW, doorH + 0.65f, dz + doorW*0.5f), {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f,0.50f,0.46f));
    }
    // Fill right-end solid walls after last door
    {
        float lastDoor = -az + doorStep * 0.5f + floor((az - (-az + doorStep * 0.5f)) / doorStep - 0.001f) * doorStep;
        float remStart = lastDoor + doorW * 0.5f;
        float remLen   = az - 1.0f - remStart;
        if(remLen > 0.3f) {
            float segC = remStart + remLen * 0.5f;
            drawCube(s, basePos + glm::vec3(-corridorHW, corrWallY, segC), {0.45f, corrWallH, remLen}, inTint, false, insideTex, glm::vec2(remLen*0.08f, corrWallH*0.08f));
            drawCube(s, basePos + glm::vec3( corridorHW, corrWallY, segC), {0.45f, corrWallH, remLen}, inTint, false, insideTex, glm::vec2(remLen*0.08f, corrWallH*0.08f));
        }
    }

    // ── EXTERIOR WINDOWS on ±X outer walls ──────────────────────────────────
    float wyWin = height * 0.55f;
    for(float zz = -az + 7.0f; zz < az - 5.0f; zz += 11.0f) {
        drawGothicWindow(s, basePos + glm::vec3( ax - 0.48f, wyWin, zz), 3.8f, 7.5f, 1.35f, 90.0f);
        drawGothicWindow(s, basePos + glm::vec3(-ax + 0.48f, wyWin, zz), 3.8f, 7.5f, 1.35f, -90.0f);
    }

    // ── STUDENT DESK + CHAIR HELPER ─────────────────────────────────────────
    glm::vec3 tblTint = tableTex ? glm::vec3(1.0f) : glm::vec3(0.48f, 0.32f, 0.22f);
    glm::vec3 chCol   = chairTex ? glm::vec3(1.0f) : glm::vec3(0.50f, 0.38f, 0.28f);

    // Student desk: top slab + four legs, book, ink bottle, chair behind it
    auto studentDesk = [&](glm::vec3 pos, float faceSign) {
        // Table top
        drawCube(s, pos + glm::vec3(0, 3.55f, 0), {3.5f, 0.32f, 1.8f}, tblTint, false, tableTex, glm::vec2(0.9f, 0.45f));
        float legH = 3.35f;
        drawCube(s, pos + glm::vec3(-1.4f, legH*0.5f, -0.7f), {0.22f, legH, 0.22f}, tblTint, false, tableTex, glm::vec2(0.1f, 0.8f));
        drawCube(s, pos + glm::vec3( 1.4f, legH*0.5f, -0.7f), {0.22f, legH, 0.22f}, tblTint, false, tableTex, glm::vec2(0.1f, 0.8f));
        drawCube(s, pos + glm::vec3(-1.4f, legH*0.5f,  0.7f), {0.22f, legH, 0.22f}, tblTint, false, tableTex, glm::vec2(0.1f, 0.8f));
        drawCube(s, pos + glm::vec3( 1.4f, legH*0.5f,  0.7f), {0.22f, legH, 0.22f}, tblTint, false, tableTex, glm::vec2(0.1f, 0.8f));
        // Books on desk
        float t = pos.x * 0.17f + pos.z * 0.11f;
        glm::vec3 bc1(0.18f + 0.14f*sinf(t), 0.08f + 0.1f*cosf(t), 0.55f + 0.12f*sinf(t*1.3f));
        glm::vec3 bc2(0.60f + 0.1f*cosf(t*0.7f), 0.12f, 0.12f + 0.1f*sinf(t));
        drawCube(s, pos + glm::vec3(-0.5f, 3.72f,  0.1f), {1.0f, 0.14f, 1.35f}, bc1);
        drawCube(s, pos + glm::vec3( 0.5f, 3.74f, -0.2f), {0.9f, 0.20f, 1.15f}, bc2);
        drawCylinder(s, pos + glm::vec3(1.1f, 3.73f, 0.0f), 0.10f, 0.28f, glm::vec3(0.1f, 0.08f, 0.22f));
        // Chair (behind desk, facing it)
        glm::vec3 cp = pos + glm::vec3(0, 0, faceSign * 1.45f);
        float seatY = 2.05f;
        drawCube(s, cp, {1.05f, 0.35f, 1.05f}, chCol, false, chairTex, glm::vec2(0.8f, 0.8f));
        drawCube(s, cp + glm::vec3(0, 0.45f, -faceSign * 0.5f), {1.0f, 1.25f, 0.14f}, chCol, false, chairTex, glm::vec2(0.9f, 1.0f));
        float ly = seatY - 0.55f;
        drawCube(s, cp + glm::vec3(-0.4f, ly, -0.4f), {0.1f, 1.10f, 0.1f}, chCol);
        drawCube(s, cp + glm::vec3( 0.4f, ly, -0.4f), {0.1f, 1.10f, 0.1f}, chCol);
        drawCube(s, cp + glm::vec3(-0.4f, ly,  0.4f), {0.1f, 1.10f, 0.1f}, chCol);
        drawCube(s, cp + glm::vec3( 0.4f, ly,  0.4f), {0.1f, 1.10f, 0.1f}, chCol);
    };

    // ── ROOMS A & B: both INSIDE their room wall bounds ─────────────────────
    // Room A occupies X from -ax to -corridorHW   (centre: roomACx)
    // Room B occupies X from +corridorHW to +ax   (centre: roomBCx)
    float roomACx = -(ax + corridorHW) * 0.5f;
    float roomBCx =  (ax + corridorHW) * 0.5f;
    float roomW   = ax - corridorHW;  // actual room width

    // Desk grid — scale columns to fit inside room with 0.8-unit clearance per side
    // A desk is 3.8 wide; chairs extend 1.45 beyond its ±Z edge
    float deskW   = 3.8f;
    float deskSep = 0.6f;   // gap between adjacent desks (X axis)
    int   nCols   = (roomW >= 12.0f) ? 3 : 2;       // 3 cols if room is wide enough
    int   nRows   = (az >= 15.0f)    ? 4 : 3;
    // Total desk span in X = nCols*deskW + (nCols-1)*deskSep; must fit in roomW-1.6
    float colStep = deskW + deskSep;

    // Per-room desk X positions clamped inside room walls
    auto deskXs = [&](float rcx) -> std::vector<float> {
        std::vector<float> xs;
        for(int c = 0; c < nCols; c++) {
            float off = (c - (nCols-1)*0.5f) * colStep;
            float dx  = rcx + off;
            // clamp so desk stays inside room (+/-ax and +/-corridorHW)
            float limit = roomW * 0.5f - deskW * 0.5f - 0.8f;
            if(fabsf(dx - rcx) > limit) dx = rcx + (dx > rcx ? limit : -limit);
            xs.push_back(dx);
        }
        return xs;
    };

    for(int room = 0; room < 2; room++) {
        float rcx  = (room == 0) ? roomACx : roomBCx;
        // Outer wall X and corridor wall X for this room
        float outerX = (room == 0) ? -ax : ax;
        float corrX  = (room == 0) ? -corridorHW : corridorHW;

        auto xs = deskXs(rcx);

        // Desks start near +Z wall, march toward blackboard at -Z
        float rowStart = az - 7.5f;
        float rowStep  = 4.2f;
        for(int row = 0; row < nRows; row++) {
            float dz = rowStart - row * rowStep;
            if(dz < -az + 10.0f) break; // don't overlap stage
            for(float dx : xs) {
                // Table top (wider so more students per bench)
                drawCube(s, basePos + glm::vec3(dx, 3.55f, dz), {deskW, 0.30f, 2.2f}, tblTint, false, tableTex, glm::vec2(1.0f, 0.55f));
                // Four legs reaching floor
                float legH = 3.37f;
                for(float lx : {dx-deskW*0.5f+0.2f, dx+deskW*0.5f-0.2f}) {
                    for(float lz2 : {dz-0.95f, dz+0.95f}) {
                        drawCube(s, basePos + glm::vec3(lx, legH*0.5f, lz2), {0.22f, legH, 0.22f}, tblTint, false, tableTex, glm::vec2(0.1f,0.8f));
                    }
                }
                // 3 seated students along the table width
                int seats = (int)(deskW / 1.3f);
                for(int si = 0; si < seats; si++) {
                    float sx = dx - deskW*0.5f + 0.65f + si * (deskW / seats);
                    // Chair behind desk on +Z side, backrest on +Z, face -Z
                    glm::vec3 cp = basePos + glm::vec3(sx, 0, dz + 1.55f);
                    drawCube(s, cp, {1.0f, 0.35f, 1.0f}, chCol, false, chairTex, glm::vec2(0.8f,0.8f));
                    drawCube(s, cp + glm::vec3(0, 0.44f, 0.48f), {0.95f, 1.2f, 0.13f}, chCol, false, chairTex, glm::vec2(0.9f,1.0f));
                    float ly = 2.05f - 0.55f;
                    for(float cx2 : {-0.38f, 0.38f}) for(float cz2 : {-0.38f, 0.38f})
                        drawCube(s, cp + glm::vec3(cx2, ly, cz2), {0.10f, 1.10f, 0.10f}, chCol);
                }
                // Book on desk
                float t = dx * 0.17f + dz * 0.11f;
                drawCube(s, basePos + glm::vec3(dx-0.4f, 3.72f, dz+0.1f), {0.9f, 0.13f, 1.3f},
                         glm::vec3(0.18f+0.14f*sinf(t), 0.08f+0.1f*cosf(t), 0.55f+0.12f*sinf(t*1.3f)));
            }
        }

        // ── TEACHER STAGE at -Z end ──────────────────────────────────────────
        float stageZ = -az + 3.5f;
        // Stage width fits exactly inside room (outer wall to corridor wall)
        float stageW = roomW - 1.2f;
        drawCube(s, basePos + glm::vec3(rcx, 0.58f, stageZ), {stageW, 1.15f, 5.5f},
                 glm::vec3(0.55f,0.50f,0.44f), false, stairTex, glm::vec2(1.5f,0.3f));
        // Teacher desk: centred on stage, 60% of stageW wide
        float tdW = stageW * 0.60f;
        float tdZ = stageZ + 1.0f;
        drawCube(s, basePos + glm::vec3(rcx, 4.70f, tdZ), {tdW, 0.40f, 3.0f}, tblTint, false, tableTex, glm::vec2(1.5f,0.6f));
        // Desk legs
        float dlhW = tdW * 0.45f;
        for(float lx : {rcx-dlhW, rcx+dlhW}) for(float lz2:{tdZ-1.3f, tdZ+1.3f})
            drawCube(s, basePos+glm::vec3(lx,2.75f,lz2), {0.28f,3.5f,0.28f}, tblTint, false, tableTex, glm::vec2(0.1f,0.9f));
        // Props on desk
        drawCube(s, basePos+glm::vec3(rcx-0.8f,5.02f,tdZ), {1.4f,0.22f,2.0f}, glm::vec3(0.32f,0.18f,0.12f));
        drawCylinder(s, basePos+glm::vec3(rcx+tdW*0.4f,5.12f,tdZ-0.5f), 0.06f,0.9f, glm::vec3(0.90f,0.85f,0.72f));

        // ── BLACKBOARD on -Z inner wall ──────────────────────────────────────
        // sits in the -Z face of the building shell (inner face at -az + wall_thickness ~0.5)
        float bbH  = 8.0f;
        float bbW2 = stageW * 0.85f;
        float bbZ  = -az + 0.50f;
        float bbY  = 1.5f + bbH * 0.5f + 2.5f;
        // Outer wooden frame
        drawCube(s, basePos+glm::vec3(rcx,bbY,bbZ), {bbW2+1.2f,bbH+1.4f,0.45f},
                 glm::vec3(0.30f,0.20f,0.12f), false, tableTex, glm::vec2(3.0f,1.5f));
        // Green board surface
        drawCube(s, basePos+glm::vec3(rcx,bbY,bbZ+0.26f), {bbW2,bbH,0.24f}, glm::vec3(0.11f,0.19f,0.12f));
        // Chalk tray
        drawCube(s, basePos+glm::vec3(rcx,bbY-bbH*0.5f+0.22f,bbZ+0.42f), {bbW2*0.9f,0.28f,0.18f}, glm::vec3(0.38f,0.28f,0.18f));
        // Emissive chalk marks
        drawCube(s, basePos+glm::vec3(rcx-bbW2*0.28f,bbY+1.2f,bbZ+0.42f), {bbW2*0.36f,0.22f,0.06f}, glm::vec3(0.94f,0.94f,0.90f),true);
        drawCube(s, basePos+glm::vec3(rcx+bbW2*0.10f,bbY-0.4f,bbZ+0.42f), {bbW2*0.28f,0.18f,0.06f}, glm::vec3(0.94f,0.94f,0.90f),true);
        drawCube(s, basePos+glm::vec3(rcx,bbY+2.5f,bbZ+0.42f), {bbW2*0.20f,0.15f,0.06f}, glm::vec3(0.94f,0.94f,0.90f),true);

        // ── SCROLL SHELVES on +Z back wall — bounded to room ─────────────────
        float shelfZ  = az - 0.70f;
        // Room A: outerX=-ax, corrX=-corridorHW  →  shX range [-ax+0.9, -corridorHW-0.9]
        // Room B: outerX=+ax,  corrX=+corridorHW →  shX range [corridorHW+0.9, ax-0.9]
        float shX0 = (room == 0) ? (-ax + 0.9f) : ( corridorHW + 0.9f);
        float shX1 = (room == 0) ? (-corridorHW - 0.9f) : (ax - 0.9f);
        for(float sx = shX0 + 2.75f; sx < shX1 - 2.0f; sx += 6.0f) {
            float sw = 5.2f;
            drawCube(s, basePos+glm::vec3(sx,height*0.36f,shelfZ), {sw,height*0.68f,0.55f}, woodOn, false,tableTex, glm::vec2(1.8f,1.8f));
            for(int si = 0; si < 4; si++) {
                float sy = 2.5f + si * 2.6f;
                drawCube(s, basePos+glm::vec3(sx,sy,shelfZ-0.30f), {sw,0.18f,0.58f}, glm::vec3(0.40f,0.26f,0.16f), false,tableTex, glm::vec2(2.0f,0.12f));
                for(int bi = 0; bi < 7; bi++) {
                    float t  = sx*0.13f + si*0.41f + bi*0.37f;
                    float bx = sx - sw*0.42f + bi*(sw*0.14f);
                    float bh = 0.8f + 0.5f*sinf(t*1.8f);
                    float bw = 0.28f + 0.08f*cosf(t);
                    glm::vec3 bc(0.18f+0.14f*sinf(t),0.10f+0.10f*sinf(t*1.5f),0.08f+0.12f*cosf(t*0.9f));
                    drawCube(s, basePos+glm::vec3(bx,sy+0.1f+bh*0.5f,shelfZ-0.30f), {bw,bh,0.55f}, bc);
                }
                drawCylinder(s, basePos+glm::vec3(sx-sw*0.4f,sy+0.55f,shelfZ-0.62f), 0.13f,0.55f, glm::vec3(0.78f,0.68f,0.52f));
                drawCylinder(s, basePos+glm::vec3(sx+sw*0.4f,sy+0.55f,shelfZ-0.62f), 0.13f,0.55f, glm::vec3(0.72f,0.62f,0.46f));
            }
        }

        // ── HOUSE BANNERS on outer ±X wall ───────────────────────────────────
        float bannerX   = (room == 0) ? (-ax + 0.38f) : (ax - 0.38f);
        float bannerRot = (room == 0) ? -90.0f : 90.0f;
        float bannerStp = (az > 12.0f) ? (length / 3.8f) : 8.0f;
        for(int b = 0; b < 4; b++) {
            float bz = -az + 6.0f + b * bannerStp;
            if(bz > az - 5.0f) break;
            drawHouseBanner(s, basePos+glm::vec3(bannerX,height*0.52f,bz), 2.8f,5.5f,bannerRot, houseTex[b%4], glm::vec3(0.45f,0.38f,0.32f));
        }

        // ── CEILING LANTERNS ─────────────────────────────────────────────────
        for(float lz = -az + 7.0f; lz < az - 5.0f; lz += 9.5f) {
            drawCylinder(s, basePos+glm::vec3(rcx,height-0.55f,lz), 0.06f,2.0f, glm::vec3(0.42f,0.38f,0.34f));
            drawCube(s, basePos+glm::vec3(rcx,height-2.75f,lz), {0.9f,0.9f,0.9f}, glm::vec3(0.42f,0.38f,0.34f));
            drawCube(s, basePos+glm::vec3(rcx,height-2.75f,lz), {0.6f,0.6f,0.6f}, glm::vec3(1.0f,0.85f,0.50f),true);
        }
    }

    // ── CORRIDOR FLOOR & LANTERNS ─────────────────────────────────────────────
    drawCube(s, basePos+glm::vec3(0,0.60f,0), {corridorHW*2.0f,1.0f,length*0.97f},
             glm::vec3(0.78f, 0.68f, 0.55f), false, floorTex, glm::vec2(1.5f, length*0.12f));
    for(float lz = -az+6.0f; lz < az-4.0f; lz += 8.0f) {
        drawCylinder(s, basePos+glm::vec3(0,height-0.55f,lz), 0.06f,2.2f, glm::vec3(0.38f,0.34f,0.30f));
        drawCube(s, basePos+glm::vec3(0,height-2.95f,lz), {0.85f,0.85f,0.85f}, glm::vec3(0.45f,0.40f,0.35f));
        drawCube(s, basePos+glm::vec3(0,height-2.95f,lz), {0.55f,0.55f,0.55f}, glm::vec3(1.0f,0.88f,0.55f),true);
    }

    // ── ENTRANCE DOORS centred on corridor at +Z face ─────────────────────────
    float exitZ = az;
    drawCastleDoor(s, basePos+glm::vec3(-doorW*0.5f, 0.0f, exitZ), 0.0f, {doorW, doorH, 1.1f}, false, 0.0f);
    drawCastleDoor(s, basePos+glm::vec3( doorW*0.5f, 0.0f, exitZ), 0.0f, {doorW, doorH, 1.1f}, true,  0.0f);
}

// Hospital Wing: wide bright ward, high airy ceiling, large windows, white beds and curtains, calm healing mood.
// Uses light stone + pale interior; position kept west of the Great Hall (z < ~75) so it does not overlap the hall volume.
void drawHospitalWingInterior(GLuint s, glm::vec3 basePos, float width, float height, float length) {
    float ax = width * 0.5f;
    float az = length * 0.5f;
    glm::vec3 shellTint(0.94f, 0.93f, 0.91f);
    glm::vec3 fabricW(0.98f, 0.99f, 1.0f);
    glm::vec3 inTint(0.90f, 0.92f, 0.94f);
    GLuint wTex = (wingStoneLightTex != 0) ? wingStoneLightTex : wallTex;

    drawCube(s, basePos + glm::vec3(0, height * 0.5f, 0), {width, height, length}, shellTint, false, wTex, glm::vec2((width + length) * 0.055f, height * 0.12f));
    drawCube(s, basePos + glm::vec3(0, height + 0.52f, 0), {width + 1.0f, 0.95f, length + 1.0f}, glm::vec3(0.93f, 0.92f, 0.95f), false, tableTex, glm::vec2(3.5f, 0.35f));
    float roofH = height * 0.20f;
    drawPyramid(s, basePos + glm::vec3(0, height + 1.0f, 0), {width + 2.0f, roofH, length + 2.0f}, glm::vec3(0.91f, 0.92f, 0.95f), roofTex, glm::vec2((width + length) * 0.055f, roofH * 0.18f));

    // Smooth bright tile floor + high pale ceiling (airy)
    drawCube(s, basePos + glm::vec3(0, 0.55f, 0), {width * 0.97f, 1.05f, length * 0.97f}, glm::vec3(0.93f, 0.94f, 0.95f), false, floorTex, glm::vec2(width * 0.16f, length * 0.16f));
    drawCube(s, basePos + glm::vec3(0, height - 0.52f, 0), {width * 0.96f, 1.02f, length * 0.96f}, glm::vec3(0.86f, 0.89f, 0.93f), false, insideTex, glm::vec2(length * 0.07f, width * 0.07f));

    // Large evenly spaced windows on long sides (+ soft natural read)
    float wy = height * 0.42f;
    for(float zz = -az + 7.0f; zz < az - 6.0f; zz += 11.0f) {
        drawGothicWindow(s, basePos + glm::vec3(ax - 0.5f, wy, zz), 5.0f, 10.0f, 1.55f, 90.0f);
        drawGothicWindow(s, basePos + glm::vec3(-ax + 0.5f, wy, zz), 5.0f, 10.0f, 1.55f, -90.0f);
    }
    for(float wx = -ax + 9.0f; wx < ax - 7.0f; wx += 14.0f) {
        drawGothicWindow(s, basePos + glm::vec3(wx, wy * 0.94f, -az + 0.48f), 5.5f, 9.0f, 1.45f, 180.0f);
        drawGothicWindow(s, basePos + glm::vec3(wx, wy * 0.94f, az - 0.48f), 5.5f, 9.0f, 1.45f, 0.0f);
    }

    // Soft ceiling coffers (read as indirect daylight)
    for(float lz = -az + 8.0f; lz < az - 6.0f; lz += 12.0f) {
        drawCube(s, basePos + glm::vec3(0, height - 1.15f, lz), {width * 0.55f, 0.35f, 1.8f}, glm::vec3(0.96f, 0.97f, 1.0f), false, insideTex, glm::vec2(1.2f, 0.2f));
    }

    // Two rows of beds along the ward (minimal clutter)
    const float bedW = 3.4f;
    const float bedL = 6.8f;
    float rowX = ax * 0.58f;
    float bedStep = 9.5f;
    for(float bz = -az + 11.0f; bz < az - 12.0f; bz += bedStep) {
        for(int side = -1; side <= 1; side += 2) {
            float rx = (float)side * rowX;
            // Frame
            drawCube(s, basePos + glm::vec3(rx, 1.05f, bz), {bedW, 0.42f, bedL}, glm::vec3(0.78f, 0.72f, 0.68f), false, tableTex, glm::vec2(1.0f, 1.4f));
            // White mattress + sheet
            drawCube(s, basePos + glm::vec3(rx, 2.05f, bz), {bedW - 0.12f, 0.32f, bedL - 0.2f}, fabricW);
            drawCube(s, basePos + glm::vec3(rx, 2.38f, bz), {bedW - 0.02f, 0.1f, bedL - 0.08f}, glm::vec3(0.995f, 0.995f, 1.0f));
            drawCube(s, basePos + glm::vec3(rx, 2.48f, bz - bedL * 0.32f), {bedW * 0.55f, 0.22f, 0.6f}, fabricW);
            // Sheer curtain panels (between ward and aisle)
            float curX = rx - (float)side * (bedW * 0.5f + 0.35f);
            float curH = height * 0.72f;
            drawCube(s, basePos + glm::vec3(curX, 1.0f + curH * 0.5f, bz), {0.12f, curH, bedL + 0.4f}, glm::vec3(0.96f, 0.97f, 0.99f));
            // Bedside table
            float tx = rx - (float)side * 2.15f;
            drawCube(s, basePos + glm::vec3(tx, 2.0f, bz + bedL * 0.25f), {1.0f, 1.05f, 1.0f}, inTint, false, tableTex, glm::vec2(0.45f, 0.45f));
            drawCube(s, basePos + glm::vec3(tx, 2.68f, bz + bedL * 0.25f), {0.35f, 0.22f, 0.35f}, glm::vec3(0.85f, 0.88f, 0.95f));
        }
        // Divider curtain between bays along Z
        if(bz + bedStep * 0.5f < az - 10.0f) {
            float cz = bz + bedStep * 0.5f;
            float ch = height * 0.68f;
            drawCube(s, basePos + glm::vec3(0, 1.0f + ch * 0.5f, cz), {width * 0.42f, ch, 0.14f}, glm::vec3(0.94f, 0.96f, 0.99f));
        }
    }

    float doorW = 3.2f;
    float doorH = 12.0f;
    float exitZ = az;
    drawCastleDoor(s, basePos + glm::vec3(-doorW * 0.5f, 0.0f, exitZ), 0.0f, {doorW, doorH, 1.05f}, false, 0.0f);
    drawCastleDoor(s, basePos + glm::vec3(doorW * 0.5f, 0.0f, exitZ), 0.0f, {doorW, doorH, 1.05f}, true, 0.0f);
}


// FIXED: GREAT HALL INTERIOR - All walls connected properly
void drawGreatHallInterior(GLuint s) {
    float hallCenterZ = 135.0f; // scaled 1.5x
    float hallWidth = 90.0f;    // scaled 1.5x
    float hallHeight = 28.0f;
    float hallLength = 120.0f;  // scaled 1.5x
    float wallThickness = 1.5f;
    
    // Floor — use tiled-stones.jpg for a more realistic courtyard-hall feel
    drawCube(s, {0, 0.5f, hallCenterZ}, {hallWidth, 1.0f, hallLength}, {0.85f, 0.75f, 0.60f}, false, floorTex, glm::vec2(8.0f, 6.0f));
    
    // Ceiling — use inside.jpg
    drawCube(s, {0, hallHeight - 0.5f, hallCenterZ}, {hallWidth, 1.0f, hallLength}, {0.40f, 0.35f, 0.30f}, false, insideTex, glm::vec2(6.0f, 4.0f));
    
    // Main Wall Base Texture
    GLuint hallWallTex = (wingStoneMidTex != 0) ? wingStoneMidTex : wallTex;
    
    auto drawFrontBackWall = [&](glm::vec3 p, glm::vec3 d, bool isFront) {
        float sgn = isFront ? 1.0f : -1.0f;
        drawCube(s, p + glm::vec3(0, 0, sgn*d.z/4.0f), {d.x, d.y, d.z/2.0f}, {0.58f,0.5f,0.45f}, false, wallTex, glm::vec2(d.x*0.1f, d.y*0.1f));
        drawCube(s, p + glm::vec3(0, 0, -sgn*d.z/4.0f), {d.x, d.y, d.z/2.0f}, {0.58f,0.5f,0.45f}, false, insideTex, glm::vec2(d.x*0.1f, d.y*0.1f));
    };

    // BACK Wall
    float bZ = hallCenterZ - hallLength/2.0f + wallThickness/2.0f;
    float sideWallWidth = (hallWidth - 8.0f) / 2.0f;
    float leftCenter = -4.0f - sideWallWidth/2.0f;
    float rightCenter = 4.0f + sideWallWidth/2.0f;
    drawFrontBackWall({leftCenter, hallHeight/2.0f, bZ}, {sideWallWidth, hallHeight, wallThickness}, false); // Left
    drawFrontBackWall({rightCenter, hallHeight/2.0f, bZ}, {sideWallWidth, hallHeight, wallThickness}, false); // Right
    drawFrontBackWall({ 0.0f,  22.0f, bZ}, {8.0f,  6.0f, wallThickness}, false); // Lintel
    // Arch frame pillars around back opening
    drawCube(s, {-4.5f, 9.0f, bZ - 0.5f}, {1.0f, 18.0f, 1.5f}, {0.48f, 0.42f, 0.38f}); // Left doorframe
    drawCube(s, { 4.5f, 9.0f, bZ - 0.5f}, {1.0f, 18.0f, 1.5f}, {0.48f, 0.42f, 0.38f}); // Right doorframe
    // Back exit doors
    drawCastleDoor(s, {-4.0f, 0.0f, bZ - 0.5f}, backDoorAngle, {4.0f, 18.0f, 0.6f}, false);
    drawCastleDoor(s, { 4.0f, 0.0f, bZ - 0.5f}, backDoorAngle, {4.0f, 18.0f, 0.6f}, true);

    // FRONT Wall
    float fZ = hallCenterZ + hallLength/2.0f - wallThickness/2.0f;
    float fSideWidth = (hallWidth - 12.0f) / 2.0f;
    float fLeftC = -6.0f - fSideWidth/2.0f;
    float fRightC = 6.0f + fSideWidth/2.0f;
    drawFrontBackWall({fLeftC, hallHeight/2.0f, fZ}, {fSideWidth, hallHeight, wallThickness}, true); // Left
    drawFrontBackWall({fRightC, hallHeight/2.0f, fZ}, {fSideWidth, hallHeight, wallThickness}, true); // Right
    drawFrontBackWall({0.0f, 25.0f, fZ}, {12.0f, 6.0f, wallThickness}, true); // Top

    // LEFT & RIGHT Walls
    float lX = -hallWidth/2.0f + wallThickness/2.0f;
    float rX = hallWidth/2.0f - wallThickness/2.0f;
    
    auto drawSplitWall = [&](glm::vec3 p, glm::vec3 d, glm::vec2 uv, bool isR) {
        float sgn = isR ? -1.0f : 1.0f;
        drawCube(s, p + glm::vec3(-sgn*d.x/4.0f, 0, 0), {d.x/2.0f, d.y, d.z}, {0.58f,0.5f,0.45f}, false, wallTex, uv);
        drawCube(s, p + glm::vec3(sgn*d.x/4.0f, 0, 0), {d.x/2.0f, d.y, d.z}, {0.58f,0.5f,0.45f}, false, insideTex, uv);
    };

    // ======================================================
    // SIDE WALL WINDOW SYSTEM — Properly gapped mullion design
    // ------------------------------------------------------
    // Total hall inner length: 118.5 units (bZ to fZ)
    // Layout: [end7] [gap8] [pillar8] [gap8] [pillar8] [gap8] [pillar8]
    //         [gap8] [pillar8] [gap8] [pillar8] [gap8] [pillar8] [gap8] [end7]
    // = 2*7 + 7*8 + 6*8 = 14 + 56 + 48 = 118  (matches 118.5, ~0.5 rounding)
    // Pillar Y: from base strip top (y=9) to cornice bottom (y=26) => centre=17.5, height=17
    auto drawWallSection = [&](float x, bool isRight) {
        // Full-length horizontal strips
        drawSplitWall({x, 4.5f,  hallCenterZ}, {wallThickness, 9.0f, hallLength}, glm::vec2(8.0f, 0.9f), isRight); // base
        drawSplitWall({x, 27.0f, hallCenterZ}, {wallThickness, 2.0f, hallLength}, glm::vec2(8.0f, 0.4f), isRight); // cornice

        // End pillars (7 wide)
        drawSplitWall({x, 17.5f, bZ + 3.5f},   {wallThickness, 17.0f,  7.0f}, glm::vec2(0.7f, 1.8f), isRight);
        drawSplitWall({x, 17.5f, bZ + 114.5f}, {wallThickness, 17.0f,  7.0f}, glm::vec2(0.7f, 1.8f), isRight);
        // 6 inner mullion pillars (8 wide) between the 7 window bays
        for(int p = 0; p < 6; p++) {
            float pc = bZ + 19.0f + p * 16.0f; // centres at bZ+19, +35, +51, +67, +83, +99
            drawSplitWall({x, 17.5f, pc}, {wallThickness, 17.0f, 8.0f}, glm::vec2(0.8f, 1.8f), isRight);
        }
    };
    drawWallSection(lX, false);
    drawWallSection(rX, true);

    // WINDOWS — centred in the 8-unit gaps between pillars
    // Window gap centres: bZ+11, bZ+27, bZ+43, bZ+59, bZ+75, bZ+91, bZ+107
    // (gap starts at end of end-pillar bZ+7, then every 16 units)
    for(int c = 0; c < 7; c++) {
        float wz = bZ + 11.0f + c * 16.0f;
        // Single tall gothic window filling each gap
        drawGothicWindow(s, {lX, 17.5f, wz}, 7.5f, 17.0f, wallThickness + 0.1f, -90.0f, windowAngle);
        drawGothicWindow(s, {rX, 17.5f, wz}, 7.5f, 17.0f, wallThickness + 0.1f,  90.0f, windowAngle);
    }

    // (Removed orphan exterior floor strip at z≈30 — it sat under Hospital / dungeon Z range and did not meet the hall floor)

    // ====== INTERIOR PILLARS textured like outside ======
    float pillarX = hallWidth / 2.0f - 5.5f; // 39.5 — clear of wall AND tables
    for(float pz = hallCenterZ - 40.0f; pz <= hallCenterZ + 50.0f; pz += 16.0f) {
        drawCube(s, {-pillarX, hallHeight * 0.5f, pz}, {2.0f, hallHeight, 2.0f}, {0.55f,0.48f,0.42f}, false, outsideTex, glm::vec2(0.2f, 2.8f));
        drawCube(s, { pillarX, hallHeight * 0.5f, pz}, {2.0f, hallHeight, 2.0f}, {0.55f,0.48f,0.42f}, false, outsideTex, glm::vec2(0.2f, 2.8f));
        // Wall-mounted candle sconce
        drawCube(s, {-pillarX + 1.1f, 14.0f, pz}, {0.35f, 0.35f, 0.35f}, {1.0f, 0.82f, 0.3f}, true);
        drawCube(s, { pillarX - 1.1f, 14.0f, pz}, {0.35f, 0.35f, 0.35f}, {1.0f, 0.82f, 0.3f}, true);
    }

    // House banners — hang inside the hall (inset from inner wall) so they do not z-fight / overlap the Gothic windows
    // House banners — hang inside the hall
    const glm::vec3 houseCol[4] = {
        {0.55f, 0.12f, 0.12f}, {0.12f, 0.42f, 0.18f}, {0.18f, 0.22f, 0.55f}, {0.55f, 0.48f, 0.12f}
    };
    float innerLeftX  = -hallWidth * 0.5f + wallThickness;
    float innerRightX =  hallWidth * 0.5f - wallThickness;
    const float bannerHallInset = 2.8f;
    for(int i = 0; i < 6; i++) {
        float bz = hallCenterZ - 28.0f + i * 15.0f;
        int hL = (g_houseBannerCycle == 0) ? (i % 4) : (g_houseBannerCycle - 1);
        int hR = (g_houseBannerCycle == 0) ? ((i + 2) % 4) : (g_houseBannerCycle - 1);
        drawHouseBanner(s, {innerLeftX + bannerHallInset, 19.5f, bz}, 5.2f, 8.2f, 90.0f,  houseTex[hL], houseCol[hL]);
        drawHouseBanner(s, {innerRightX - bannerHallInset, 19.5f, bz}, 5.2f, 8.2f, -90.0f, houseTex[hR], houseCol[hR]);
    }

    // ====== FIREPLACE AT THE STAGE END ======
    // Located at the left side wall near the high table
    float fpX = innerLeftX + 0.5f, fpZ = hallCenterZ - 52.0f, fpY = 6.0f;
    drawCube(s, {fpX, fpY, fpZ}, {2.0f, 10.0f, 12.0f}, {0.5f, 0.45f, 0.4f}, false, outsideTex, glm::vec2(1.0f, 2.0f)); // Chimney breast
    drawCube(s, {fpX + 0.6f, fpY - 2.5f, fpZ}, {0.5f, 5.0f, 6.0f}, {0.1f, 0.1f, 0.1f}); // Firebox
    if (g_fireplaceGlow) {
        drawSphere(s, {fpX + 0.8f, fpY - 3.5f, fpZ}, 1.8f, {1.2f, 0.4f, 0.1f}, true); // The flame/embers
    }
    // Decorative Wall Rug
    drawHouseBanner(s, {fpX + 1.1f, fpY + 2.0f, fpZ}, 8.0f, 6.0f, 90.0f, outsideTex, {0.3f, 0.2f, 0.25f});

    // ====== DINING TABLES — legs start at floor surface ======
    glm::vec3 tableColor(0.42f, 0.28f, 0.15f);
    glm::vec3 chairColor(0.30f, 0.20f, 0.11f);
    const float tableW = 18.0f, tableD = 2.5f;
    const float floorY  = 1.05f;   // floor TOP surface Y (adjusted up to prevent clipping)
    const float tableTopH = 0.3f;
    const float legH = 1.3f;       // leg height from floor surface to table underside
    const float tableTopY = floorY + legH + tableTopH * 0.5f; // 2.45
    const float legW = 0.4f;
    const float lxOff = tableW * 0.5f - 0.6f;
    const float lzOff = tableD * 0.5f - 0.3f;

    for(int i = 0; i < 8; i++) {
        float tz = hallCenterZ - 45.0f + i * 12.0f;
        for(int side = -1; side <= 1; side += 2) {
            float tx = side * hallWidth / 4.0f;

            glm::vec3 tblTint = tableTex ? glm::vec3(1.0f) : tableColor;
            drawCube(s, {tx, tableTopY, tz}, {tableW, tableTopH, tableD}, tblTint, false, tableTex, glm::vec2(3.2f, 0.45f));

            float legCY = floorY + legH * 0.5f;
            drawCube(s, {tx - lxOff, legCY, tz - lzOff}, {legW, legH, legW}, tblTint, false, tableTex, glm::vec2(0.12f, 1.6f));
            drawCube(s, {tx + lxOff, legCY, tz - lzOff}, {legW, legH, legW}, tblTint, false, tableTex, glm::vec2(0.12f, 1.6f));
            drawCube(s, {tx - lxOff, legCY, tz + lzOff}, {legW, legH, legW}, tblTint, false, tableTex, glm::vec2(0.12f, 1.6f));
            drawCube(s, {tx + lxOff, legCY, tz + lzOff}, {legW, legH, legW}, tblTint, false, tableTex, glm::vec2(0.12f, 1.6f));

            // Gold plates
            for(int p = 0; p < 8; p++) {
                float px = tx - 7.0f + p * 1.8f;
                drawSphere(s, {px, tableTopY + tableTopH * 0.5f + 0.12f, tz}, 0.22f, {0.85f, 0.72f, 0.2f}, true);
                
                // Feast Food Addition
                if (g_feastActive) {
                    float fy = tableTopY + tableTopH * 0.5f + 0.35f;
                    if (p % 3 == 0) drawSphere(s, {px, fy, tz}, 0.25f, {0.8f, 0.1f, 0.05f}); // Red Apple
                    else if (p % 3 == 1) drawCube(s, {px, fy, tz}, {0.4f, 0.2f, 0.3f}, {0.6f, 0.4f, 0.2f}); // Bread
                    else drawSphere(s, {px, fy, tz}, 0.2f, {0.4f, 0.8f, 0.1f}); // Green Grape
                }
            }

            // Chairs — seat at floorY + 0.6f
            const float seatY   = floorY + 0.6f;  // seat TOP surface
            const float seatH   = 0.10f;
            const float backH   = 0.65f;
            const float clegH   = seatY - floorY - seatH; // chair leg reaches from floorY to seat bottom
            const float clegCY  = floorY + clegH * 0.5f;
            for(int frontBack = -1; frontBack <= 1; frontBack += 2) {
                float cz = tz + frontBack * (tableD * 0.5f + 0.6f);
                for(int ci = 0; ci < 8; ci++) {
                    float cx = tx - 6.3f + ci * 1.8f;
                    glm::vec3 chTint = chairTex ? glm::vec3(1.0f) : chairColor;
                    drawCube(s, {cx, seatY, cz}, {1.1f, seatH, 1.1f}, chTint, false, chairTex, glm::vec2(0.85f, 0.85f));
                    drawCube(s, {cx, seatY + backH * 0.5f, cz + frontBack * 0.5f}, {1.1f, backH, 0.1f}, chTint, false, chairTex, glm::vec2(0.9f, 1.1f));
                    drawCube(s, {cx - 0.4f, clegCY, cz - 0.4f}, {0.08f, clegH, 0.08f}, chTint, false, chairTex, glm::vec2(0.15f, 1.2f));
                    drawCube(s, {cx + 0.4f, clegCY, cz - 0.4f}, {0.08f, clegH, 0.08f}, chTint, false, chairTex, glm::vec2(0.15f, 1.2f));
                    drawCube(s, {cx - 0.4f, clegCY, cz + 0.4f}, {0.08f, clegH, 0.08f}, chTint, false, chairTex, glm::vec2(0.15f, 1.2f));
                    drawCube(s, {cx + 0.4f, clegCY, cz + 0.4f}, {0.08f, clegH, 0.08f}, chTint, false, chairTex, glm::vec2(0.15f, 1.2f));
                }
            }
        }
    }

    // ====== HEADMASTER'S STAGE & HIGH TABLE ======
    // Elevated wooden platform at the far end of the hall (Z = 75 to 87 space)
    float stageZ = 81.0f; 
    float stageW = 60.0f; // Width spanning the hall
    float stageD = 10.0f;
    float stageH = 1.0f;
    float stageTopY = floorY + stageH;
    float stageCY = floorY + stageH * 0.5f;
    glm::vec3 stCol = stageTex ? glm::vec3(1.0f) : glm::vec3(0.32f, 0.22f, 0.14f);
    drawCube(s, {0, stageCY, stageZ}, {stageW, stageH, stageD}, stCol, false, stageTex, glm::vec2(4.0f, 0.75f));

    for(int i = 0; i < 3; i++) {
        float stepH = 0.33f;
        float stepZ = stageZ + 5.0f + 0.4f + (2 - i) * 0.8f;
        drawCube(s, {0, floorY + stepH * 0.5f + i * stepH, stepZ}, {16.0f, stepH, 0.8f}, stCol, false, stageTex, glm::vec2(2.5f, 0.35f));
    }

    float htY = stageTopY + legH + tableTopH * 0.5f;
    drawCube(s, {0, htY, stageZ + 2.0f}, {stageW * 0.85f, tableTopH, tableD * 0.35f}, tableTex ? glm::vec3(1.0f) : tableColor, false, tableTex, glm::vec2(2.8f, 0.35f));

    float htSeatY = stageTopY + 0.6f;
    for(int i = -6; i <= 6; i++) {
        if(i == 0) continue;
        float cx = i * 3.8f;
        glm::vec3 stCh = chairTex ? glm::vec3(1.0f) : chairColor;
        drawCube(s, {cx, htSeatY, stageZ - 0.5f}, {1.2f, 0.1f, 1.2f}, stCh, false, chairTex, glm::vec2(0.9f, 0.75f));
        drawCube(s, {cx, htSeatY + 0.45f, stageZ - 1.0f}, {1.2f, 0.9f, 0.15f}, stCh, false, chairTex, glm::vec2(0.95f, 1.0f));
        float clY = stageTopY + 0.25f;
        drawCube(s, {cx - 0.45f, clY, stageZ - 0.9f}, {0.1f, 0.5f, 0.1f}, stCh, false, chairTex, glm::vec2(0.12f, 0.6f));
        drawCube(s, {cx + 0.45f, clY, stageZ - 0.9f}, {0.1f, 0.5f, 0.1f}, stCh, false, chairTex, glm::vec2(0.12f, 0.6f));
        drawCube(s, {cx - 0.45f, clY, stageZ - 0.1f}, {0.1f, 0.5f, 0.1f}, stCh, false, chairTex, glm::vec2(0.12f, 0.6f));
        drawCube(s, {cx + 0.45f, clY, stageZ - 0.1f}, {0.1f, 0.5f, 0.1f}, stCh, false, chairTex, glm::vec2(0.12f, 0.6f));
    }

    // Headmaster's Grand Chair (Centerpiece)
    glm::vec3 goldDark(0.7f, 0.55f, 0.15f);
    glm::vec3 velvetRed(0.4f, 0.05f, 0.08f);
    drawCube(s, {0, htSeatY + 0.1f, stageZ - 0.5f}, {1.6f, 0.2f, 1.4f}, velvetRed); // Plush seat
    drawCube(s, {0, htSeatY + 1.25f, stageZ - 1.1f}, {1.4f, 2.5f, 0.25f}, velvetRed); // Very tall back
    drawPyramid(s, {0, htSeatY + 2.5f, stageZ - 1.1f}, {1.5f, 0.8f, 0.3f}, goldDark); // Gold spire/crown
    drawCube(s, {-0.75f, htSeatY + 0.4f, stageZ - 0.5f}, {0.2f, 0.15f, 1.3f}, goldDark); // Left ornate armrest
    drawCube(s, { 0.75f, htSeatY + 0.4f, stageZ - 0.5f}, {0.2f, 0.15f, 1.3f}, goldDark); // Right ornate armrest

    // Golden Owl Podium / Lectern
    // Reduced height and scale for realistic proportion
    float podiumH = 1.3f; // shorter pillar
    float podiumCY = stageTopY + 0.1f + podiumH * 0.5f; 
    drawCube(s, {0, podiumCY, stageZ + 4.5f}, {0.3f, podiumH, 0.3f}, goldDark); // Slimmer central pillar
    drawCube(s, {0, stageTopY + 0.05f, stageZ + 4.5f}, {1.2f, 0.1f, 1.2f}, goldDark); // Smaller base
    drawPyramid(s, {0, stageTopY + 0.1f + podiumH + 0.15f, stageZ + 4.5f}, {1.4f, 0.3f, 0.8f}, goldDark); // Smaller winged top

    // ====== FLOATING CANDLES above central aisle — evenly spaced ======
    float cTime = (float)glfwGetTime();
    for(int ci = 0; ci < 7; ci++) {
        float cx = (ci - 3) * 2.8f; // spread across aisle in X
        for(int cj = 0; cj < 7; cj++) {
            float cz2 = hallCenterZ - 36.0f + cj * 12.0f;
            float wobble = g_candlesBobbing ? sin(cTime * 1.8f + ci * 0.6f + cj * 0.4f) * 0.4f : 0.0f;
            drawCandle(s, {cx, hallHeight - 4.5f + wobble, cz2}, 0.85f + sin(cTime * 4.0f + ci) * 0.12f);
        }
    }
}
// ===================================================================
// TOWER NAVIGATION — enabled: Great Hall + Grand Staircase/Clock; Gryffindor round tower optional (#if 0); other towers in #if 0 (not deleted).

// Draw a stone spiral staircase inside a tower from baseY to topY
void drawSpiralStair(GLuint s, glm::vec3 towerPos, float innerR, float baseY, float topY,
                     glm::vec3 stoneColor = {0.45f, 0.40f, 0.35f}) {
    float y = baseY;
    float angle = 0.0f;
    while(y < topY - 0.5f) {
        float r = innerR * 0.8f;
        float sx = towerPos.x + cos(glm::radians(angle)) * r;
        float sz = towerPos.z + sin(glm::radians(angle)) * r;
        glm::mat4 m = glm::translate(glm::mat4(1.0f), {sx, y + sin(g_sceneTime * 2.0f) * 0.1f, sz});
        m = glm::rotate(m, glm::radians(angle), {0,1,0});
        m = glm::scale(m, {innerR * 0.6f, 0.15f, innerR * 0.4f});
        glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
        glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(stoneColor));
        glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
        setTexUniforms(s, stairTex, glm::vec2(0.5f, 0.15f), glm::vec2(0.0f), 0);
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        y     += 0.55f;
        angle += 18.0f;
    }
}

// Draw a stone bridge between two 3-D world points at a given deck Y
void drawStoneBridge(GLuint s, glm::vec3 a, glm::vec3 b, float deckY,
                     glm::vec3 stoneColor = {0.48f, 0.42f, 0.37f}) {
    glm::vec3 mid   = (a + b) * 0.5f;
    mid.y = deckY;
    float len  = glm::length(b - a);
    float yaw  = glm::degrees(atan2(b.z - a.z, b.x - a.x));
    glm::mat4 m = glm::translate(glm::mat4(1.0f), mid);
    m = glm::rotate(m, glm::radians(yaw), {0,1,0});
    m = glm::scale(m, {len, 1.8f, 4.5f});
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(stoneColor));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"), 0.0f);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    // Railings
    for(int side : {-1, 1}) {
        glm::mat4 rm = glm::translate(glm::mat4(1.0f), mid + glm::vec3(0, 1.5f, side * 2.0f));
        rm = glm::rotate(rm, glm::radians(yaw), {0,1,0});
        rm = glm::scale(rm, {len, 0.7f, 0.3f});
        glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(rm));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
}

// Draw a glowing secret threshold (portrait door / vanishing stair marker)
void drawSecretThreshold(GLuint s, glm::vec3 pos, glm::vec3 color = {0.85f, 0.70f, 0.25f}) {
    // Doorframe pillars
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glm::vec3(0.45f,0.38f,0.30f)));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"),0.0f);
    glm::mat4 lp = glm::translate(glm::mat4(1.0f), pos + glm::vec3(-1.2f, 3.0f, 0));
    lp = glm::scale(lp, {0.4f, 6.0f, 0.4f});
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(lp));
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES,0,36);
    glm::mat4 rp = glm::translate(glm::mat4(1.0f), pos + glm::vec3( 1.2f, 3.0f, 0));
    rp = glm::scale(rp, {0.4f, 6.0f, 0.4f});
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(rp));
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES,0,36);
    // Lintel — glowing emissive
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(color));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"),1.0f);
    glm::mat4 li = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0, 6.3f, 0));
    li = glm::scale(li, {2.8f, 0.5f, 0.4f});
    glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(li));
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES,0,36);
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"),0.0f);
}

// Draw a teleport portal ring (portal/portkey connection)
void drawTeleportPortal(GLuint s, glm::vec3 pos, glm::vec3 color = {0.4f, 0.8f, 1.0f}) {
    float t = (float)glfwGetTime();
    glm::vec3 glow = color * (0.9f + 0.1f * sin(t * 3.0f));
    glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(glow));
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"),1.0f);
    // Ring of small cubes
    for(int i = 0; i < 12; i++) {
        float ang = glm::radians(i * 30.0f + t * 40.0f);
        float rx = cos(ang) * 2.2f, ry = sin(ang) * 2.2f;
        glm::mat4 m = glm::translate(glm::mat4(1.0f), pos + glm::vec3(rx, ry, 0));
        m = glm::scale(m, {0.45f, 0.45f, 0.45f});
        glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(m));
        glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES,0,36);
    }
    glUniform1f(glGetUniformLocation(s,"emissiveFactor"),0.0f);
}

// ===== TOWER FLOOR LAYER WITH THEMED FURNISHINGS =====
// type: 0=astronomy, 1=library, 2=potion, 3=divination, 4=trophy, 5=prison, 6=office, 7=owlery
void drawTowerFloorLayer(GLuint s, glm::vec3 center, float radius, int type) {
    glm::vec3 stoneFloor(0.48f, 0.42f, 0.37f);
    // Floor disc using cylinder (thin, full-radius)
    drawCylinder(s, center + glm::vec3(0, -0.25f, 0), radius * 0.92f, 0.3f, stoneFloor);
    // Wall torch sconces (2 per floor, opposing)
    drawCube(s, center + glm::vec3(radius*0.85f,  0.6f, 0), {0.35f, 0.35f, 0.25f}, {0.9f, 0.65f, 0.2f}, true);
    drawCube(s, center + glm::vec3(-radius*0.85f, 0.6f, 0), {0.35f, 0.35f, 0.25f}, {0.9f, 0.65f, 0.2f}, true);

    switch(type % 8) {
        case 0: { // Astronomy - telescope + star globe
            drawCylinder(s, center + glm::vec3(radius*0.45f, 0.3f, 0), 0.3f, 3.0f, {0.35f,0.30f,0.25f}); // Tripod stand
            drawCone(s,    center + glm::vec3(radius*0.45f, 3.3f, 0), 0.45f, 1.8f, {0.28f,0.25f,0.22f});  // Telescope tube
            drawSphere(s,  center + glm::vec3(-radius*0.4f, 0.8f, 0), 0.7f, {0.15f,0.25f,0.55f}, true);   // Star globe glowing blue
            drawCube(s,    center + glm::vec3(0, 0.25f, radius*0.4f), {radius*0.6f, 0.5f, radius*0.5f}, {0.38f,0.28f,0.18f}); // Map table
            break; }
        case 1: { // Library - bookshelf + reading desk
            drawCube(s, center + glm::vec3(radius*0.55f, 0.9f, 0), {0.4f, 1.8f, radius*0.75f}, {0.28f,0.20f,0.14f}); // Shelf back
            for(int b=0;b<5;b++) { // Books
                glm::vec3 bc(0.3f+b*0.12f, 0.1f+b*0.05f, 0.05f);
                drawCube(s, center+glm::vec3(radius*0.5f, 0.3f+b*0.28f, -radius*0.3f+b*0.12f), {0.35f,0.25f,0.3f}, bc);
            }
            drawCube(s, center+glm::vec3(-radius*0.4f, 0.25f, 0), {radius*0.5f, 0.5f, radius*0.4f}, {0.40f,0.28f,0.16f}); // Desk
            drawSphere(s, center+glm::vec3(-radius*0.4f, 0.8f, 0), 0.3f, {0.9f, 0.85f, 0.5f}, true); // Candle light
            break; }
        case 2: { // Potions - cauldron + workbench
            drawSphere(s, center + glm::vec3(0, 0.45f, 0), 0.75f, {0.12f,0.12f,0.12f});           // Cauldron body
            drawSphere(s, center + glm::vec3(0, 0.95f, 0), 0.5f,  {0.15f,0.75f,0.25f}, true);     // Glowing potion
            drawCylinder(s, center + glm::vec3(0, -0.05f, 0), 0.25f, 0.55f, {0.18f,0.15f,0.12f}); // Tripod legs
            drawCube(s, center+glm::vec3(radius*0.45f, 0.3f, 0), {radius*0.6f, 0.6f, radius*0.5f}, {0.38f,0.26f,0.16f}); // Workbench
            // Potion bottles on bench (glowing spheres)
            for(int p=0;p<3;p++) drawSphere(s, center+glm::vec3(radius*0.35f+p*0.35f, 0.7f, 0), 0.18f, {0.4f+p*0.25f, 0.8f-p*0.2f, 0.3f}, true);
            break; }
        case 3: { // Divination - crystal ball + cushions
            drawCylinder(s, center + glm::vec3(0, 0.25f, 0), 0.35f, 0.4f, {0.45f,0.35f,0.25f}); // Pedestal
            drawSphere(s,   center + glm::vec3(0, 0.85f, 0), 0.55f, {0.7f,0.85f,1.0f}, true);    // Crystal ball
            // Cushion seats around the ball
            for(int c=0;c<4;c++) {
                float ca = glm::radians(c*90.0f);
                drawCube(s, center+glm::vec3(cos(ca)*radius*0.55f, 0.2f, sin(ca)*radius*0.55f),
                         {radius*0.35f, 0.28f, radius*0.35f}, {0.55f+c*0.05f, 0.15f, 0.15f});
            }
            break; }
        case 4: { // Trophy/Gryffindor - sword + house crest
            drawCube(s, center+glm::vec3(0, 1.5f, 0), {0.12f, 3.2f, 0.12f}, {0.75f, 0.70f, 0.55f}); // Sword blade
            drawCube(s, center+glm::vec3(0, 0.9f, 0),  {1.4f, 0.18f, 0.18f}, {0.55f,0.45f,0.30f});  // Cross guard
            drawSphere(s, center+glm::vec3(0, 0.55f, 0), 0.22f, {0.75f,0.65f,0.30f}); // Pommel
            // Trophy cases
            for(int t=0;t<3;t++) {
                float ta = glm::radians(t*120.0f);
                drawCube(s, center+glm::vec3(cos(ta)*radius*0.55f, 0.5f, sin(ta)*radius*0.55f), {0.6f,1.0f,0.4f}, {0.25f,0.20f,0.15f});
                drawSphere(s, center+glm::vec3(cos(ta)*radius*0.55f, 1.2f, sin(ta)*radius*0.55f), 0.3f, {0.85f,0.72f,0.25f}, true);
            }
            break; }
        case 5: { // Prison - shackles + torch
            drawCube(s, center+glm::vec3(0, 1.0f, 0), {0.22f, 2.2f, 0.22f}, {0.28f,0.28f,0.28f}); // Iron post
            for(int c=0;c<4;c++) { // Chain links
                float ca = glm::radians(c*90.0f);
                drawCube(s, center+glm::vec3(cos(ca)*0.85f, 0.5f, sin(ca)*0.85f), {0.85f, 0.15f, 0.15f}, {0.32f,0.30f,0.28f});
            }
            drawCube(s, center+glm::vec3(radius*0.7f, 1.2f, 0), {0.25f, 0.8f, 0.35f}, {0.6f,0.45f,0.15f}, true); // Wall torch
            break; }
        case 6: { // Headmaster's office - desk + portraits
            drawCube(s, center+glm::vec3(0, 0.35f, -radius*0.3f), {radius*0.85f, 0.7f, radius*0.45f}, {0.35f,0.22f,0.12f}); // Large desk
            drawCube(s, center+glm::vec3(0, 0.85f, -radius*0.3f), {radius*0.4f,  0.4f, 0.1f}, {0.5f,0.45f,0.38f}); // Papers
            // Portrait frames on wall
            for(int p=0;p<3;p++) {
                float pa = glm::radians(-30.0f + p*30.0f);
                drawCube(s, center+glm::vec3(cos(pa)*radius*0.82f, 1.0f, sin(pa)*radius*0.82f), {1.2f,1.6f,0.15f}, {0.35f,0.28f,0.18f});
                drawCube(s, center+glm::vec3(cos(pa)*radius*0.82f, 1.0f, sin(pa)*radius*0.82f), {0.9f,1.2f,0.18f}, {0.55f+p*0.1f,0.45f,0.35f});
            }
            break; }
        case 7: { // Owlery - perches + droppings (white)
            for(int o=0;o<5;o++) {
                float oa = glm::radians(o*72.0f);
                drawCylinder(s, center+glm::vec3(cos(oa)*radius*0.65f, 0.25f, sin(oa)*radius*0.65f), 0.12f, 1.4f, {0.42f,0.32f,0.22f}); // Perch post
                drawCube(s,     center+glm::vec3(cos(oa)*radius*0.65f, 1.55f, sin(oa)*radius*0.65f), {0.55f, 0.12f, 0.4f}, {0.40f,0.30f,0.20f}); // Perch bar
                drawSphere(s,   center+glm::vec3(cos(oa)*radius*0.65f, 1.85f, sin(oa)*radius*0.65f), 0.28f, {0.88f,0.85f,0.82f}); // Owl body
                drawSphere(s,   center+glm::vec3(cos(oa)*radius*0.65f, 2.18f, sin(oa)*radius*0.65f), 0.18f, {0.80f,0.76f,0.72f}); // Owl head
            }
            break; }
    }
}

// ===== MAIN CASTLE DRAWING =====
void drawHogwarts(GLuint s, bool forceInside=false, Camera* vc=nullptr) {
    // Light shines DOWN from upper-left (y must be negative so tops get positive diffuse)
    glUniform3fv(glGetUniformLocation(s,"lightDir"),1,glm::value_ptr(glm::normalize(glm::vec3(0.4f,-1.0f,0.3f))));
    
    // Ground — outside.jpg texture on the grass plane
    drawCube(s, {0,-2,0}, {400,2,450}, {1.0f,1.0f,1.0f}, false, outsideTex, glm::vec2(22.0f, 25.0f));
    drawCube(s, {0,-1.9f,120}, {280,0.2f,160}, {0.25f,0.45f,0.85f});
    
    // Building Builders
    auto drawRoundTower = [&](glm::vec3 pos, float radius, float height, float roofHeight, glm::vec3 color, glm::vec3 rColor, float winOffset = 0.0f) {
        drawCylinder(s, pos, radius, height, color, false, wallTex, glm::vec2(radius*0.5f, height*0.2f));
        // Automatic internal floors every 20 units
        for (float fy = 0.0f; fy < height - 5.0f; fy += 20.0f) {
            drawCylinder(s, pos + glm::vec3(0, fy - 0.2f, 0), radius * 0.95f, fy == 0.0f ? 0.8f : 0.4f, {0.45f, 0.40f, 0.35f});
            if(fy > 0) drawTowerFloorLayer(s, pos + glm::vec3(0, fy, 0), radius * 0.9f, (int)(fy/20));
        }
        // Automatic windows every 35 units — recessed to sit flush with wall
        for (float wy = 35.0f; wy < height - 10.0f; wy += 35.0f) {
            for (int a = 0; a < 3; a++) {
                float ang = a * 120.0f + winOffset;
                float wx = cos(glm::radians(ang)) * radius;
                float wz = sin(glm::radians(ang)) * radius;
                // Place at 94% of radius so window is inside wall, depth spans wall thickness
                drawGothicWindow(s, pos + glm::vec3(wx * 0.940f, wy, wz * 0.940f), radius * 0.38f, 6.5f, 1.6f, ang + 90.0f);
            }
        }
        // Decorative accent band near top
        drawCylinder(s, pos + glm::vec3(0, height*0.85f, 0), radius*1.04f, height*0.04f, {0.38f,0.33f,0.28f}, false, wallTex, glm::vec2(radius*0.3f, 0.5f));
        // Battlement crown (8 merlons)
        for(int b=0;b<8;b++) {
            float ang = glm::radians(b*45.0f);
            float bx = cos(ang)*(radius*0.9f), bz = sin(ang)*(radius*0.9f);
            drawCube(s, pos+glm::vec3(bx, height+1.5f, bz), {radius*0.35f, 3.0f, radius*0.35f}, color);
        }
        drawCone(s, pos + glm::vec3(0, height, 0), radius * 1.05f, roofHeight, rColor, false, roofTex, glm::vec2(radius, roofHeight)*0.2f);
    };
    auto drawSquareTower = [&](glm::vec3 pos, float w, float d, float h, float rH, glm::vec3 color, glm::vec3 rColor) {
        drawCube(s, pos + glm::vec3(0, h*0.5f, 0), {w, h, d}, color, false, wallTex, glm::vec2((w+d)*0.1f, h*0.2f));
        // Automatic internal floors
        for (float fy = 0.0f; fy < h - 5.0f; fy += 20.0f) {
            drawCube(s, pos + glm::vec3(0, fy - 0.2f, 0), {w * 0.95f, (fy == 0.0f ? 0.8f : 0.4f), d * 0.95f}, {0.45f, 0.40f, 0.35f});
        }
        // Automatic windows
        for (float wy = 35.0f; wy < h - 10.0f; wy += 35.0f) {
            drawGothicWindow(s, pos + glm::vec3(0, wy,  d * 0.5f - 0.4f), w * 0.4f, 6.0f, 1.8f, 0.0f);   // South
            drawGothicWindow(s, pos + glm::vec3(0, wy, -d * 0.5f + 0.4f), w * 0.4f, 6.0f, 1.8f, 180.0f); // North
            // The Dark Tower mainly uses SquareTower, its east/west sides can be left alone.
            drawGothicWindow(s, pos + glm::vec3( w * 0.5f - 0.4f, wy, 0), d * 0.4f, 6.0f, 1.8f, 90.0f);  // East
            drawGothicWindow(s, pos + glm::vec3(-w * 0.5f + 0.4f, wy, 0), d * 0.4f, 6.0f, 1.8f, -90.0f); // West
        }
        // Battlement crown ring
        for(float bx = -w*0.5f; bx <= w*0.5f; bx += w*0.22f) {
            drawCube(s, pos + glm::vec3(bx, h + 1.2f,  d*0.5f), {w*0.15f, 2.5f, w*0.12f}, color);
            drawCube(s, pos + glm::vec3(bx, h + 1.2f, -d*0.5f), {w*0.15f, 2.5f, w*0.12f}, color);
        }
        for(float bz = -d*0.5f; bz <= d*0.5f; bz += d*0.22f) {
            drawCube(s, pos + glm::vec3( w*0.5f, h + 1.2f, bz), {w*0.12f, 2.5f, d*0.15f}, color);
            drawCube(s, pos + glm::vec3(-w*0.5f, h + 1.2f, bz), {w*0.12f, 2.5f, d*0.15f}, color);
        }
        drawPyramid(s, pos + glm::vec3(0, h, 0), {w*1.05f, rH, d*1.05f}, rColor, roofTex, glm::vec2((w+d)*0.1f, rH*0.2f));
    };

    [[maybe_unused]] glm::vec3 tC(0.55f,0.48f,0.42f); // Default Tower Color (used in #if 0 tower blocks)
    [[maybe_unused]] glm::vec3 rC(0.18f,0.15f,0.22f); // Default Roof Color

    // ---------------- THE ICONIC TOWERS ----------------
    // HP scene guide (this codebase):
    // - Great Hall (drawn later): feasting hall, Sorting, meals — the big hall with long tables.
    // - Clock Tower hub at (0,-22.5): round plinth + tapered shaft + radial Gothic openings + animated clock + bell chamber + exterior stair to hall (see drawClockTowerHub).
    // - School wings below: library + hospital ward interior + two wider classroom blocks — not the four Hogwarts *houses*.
    //   In canon, Gryffindor/Slytherin/Ravenclaw/Hufflepuff live in separate towers/dungeons; here the four wings are generic.
    // - Three WHITE glasshouses (greenhouse loop): Herbology greenhouses; small flags = house colours for identification only.
    // - Gryffindor common room TOWER (optional): round tower at (90,-30) — commented out via #if 0 when disabled (red roof was easy to confuse with “the red house”).
#if 0
    // === ASTRONOMY TOWER (h=150, r=13) ===
    drawRoundTower({30.0f, 0.0f, -100.0f}, 13.0f, 150.0f, 40.0f, tC, rC);
    { // Interior: spiral stair + storage cabinets + observation deck telescopes
        glm::vec3 ap{30.0f, 0.0f, -100.0f}; float r=13.0f, h=150.0f;
        for(int i=0;i<120;i++){float a=glm::radians(i*5.5f),fy=i*(h-12.0f)/120.0f;
            drawCube(s,ap+glm::vec3(cos(a)*r*0.72f,fy+0.15f,sin(a)*r*0.72f),{2.7f,0.3f,1.5f},{0.62f,0.54f,0.48f},false,stairTex,glm::vec2(0.55f,0.15f));}
        for(int f=1;f<7;f++){float fy=f*20.0f;
            drawCylinder(s,ap+glm::vec3(0,fy-0.2f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
            float ca=glm::radians(f*60.0f);
            drawCube(s,ap+glm::vec3(cos(ca)*r*0.55f,fy+0.9f,sin(ca)*r*0.55f),{3.75f, 1.8f, 1.35f},{0.495f, 0.26f, 0.24f});}
        float topY=h-6.0f;
        for(int t=0;t<4;t++){float ta=glm::radians(t*90.0f);glm::vec3 tp=ap+glm::vec3(cos(ta)*r*0.55f,topY,sin(ta)*r*0.55f);
            drawCylinder(s,tp,0.28f,3.2f,{0.44999999999999996f, 0.26f, 0.30000000000000004f});drawCone(s,tp+glm::vec3(0,3.2f,0),0.38f,1.8f,{0.33f, 0.18f, 0.21000000000000002f});}
    }
#endif
#if 0
    // === GRYFFINDOR TOWER (h=110, r=11) — Gryffindor common room + dorms (red roof); off by default so “four wings” read as main castle, not duplicate Gryffindor ===
    drawRoundTower({90.0f, 0.0f, -30.0f}, 11.0f, 110.0f, 30.0f, tC, {0.6000000000000001f, 0.1f, 0.15000000000000002f});
    { glm::vec3 gp{90.0f, 0.0f, -30.0f}; float r=11.0f;
        drawCylinder(s,gp+glm::vec3(0,19.8f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
        drawCube(s,gp+glm::vec3(0,21.5f,-r*0.75f),{6.0f, 4.0f, 1.5f},{0.375f, 0.18f, 0.18f});
        drawCube(s,gp+glm::vec3(0,20.8f,-r*0.72f),{4.800000000000001f, 2.4f, 0.6000000000000001f},{1.275f, 0.35f, 0.15000000000000002f},true);
        for(int c=0;c<5;c++){float ca=glm::radians(c*72.0f+18.0f);
            drawCube(s,gp+glm::vec3(cos(ca)*r*0.55f,20.5f,sin(ca)*r*0.55f),{2.4000000000000004f, 1.2f, 2.4000000000000004f},{0.9750000000000001f, 0.28f, 0.27f});}
        for(int b=0;b<4;b++){float ba=glm::radians(b*90.0f);
            drawCube(s,gp+glm::vec3(cos(ba)*r*0.82f,22.5f,sin(ba)*r*0.82f),{0.44999999999999996f, 5.0f, 5.25f},{0.9750000000000001f, 0.12f, 0.18f});}
        for(int i=0;i<30;i++){float a=glm::radians(i*12.0f);
            drawCube(s,gp+glm::vec3(cos(a)*r*0.55f,20.0f+i*0.5f,sin(a)*r*0.55f),{2.25f,0.25f,1.35f},{0.60f,0.48f,0.44f},false,stairTex,glm::vec2(0.45f,0.12f));
            drawCube(s,gp+glm::vec3(cos(a+3.14f)*r*0.55f,20.0f+i*0.5f,sin(a+3.14f)*r*0.55f),{2.25f,0.25f,1.35f},{0.60f,0.48f,0.44f},false,stairTex,glm::vec2(0.45f,0.12f));}
        for(int fl=2;fl<5;fl++){float fy=fl*20.0f;
            drawCylinder(s,gp+glm::vec3(0,fy-0.2f,0),r*0.88f,0.35f,{0.48f,0.40f,0.36f});
            for(int bd=0;bd<5;bd++){float ba=glm::radians(bd*72.0f);glm::vec3 bp=gp+glm::vec3(cos(ba)*r*0.55f,fy+0.35f,sin(ba)*r*0.55f);
                drawCube(s,bp,{4.5f,0.5f,2.25f},{0.85f,0.72f,0.72f});
                drawCube(s,bp+glm::vec3(0,1.5f,0),{4.8f,0.2f,2.4f},{0.55f,0.10f,0.12f});
                for(int p=0;p<4;p++){float px=p<2?-1.4f:1.4f,pz=p%2==0?-0.7f:0.7f;
                    drawCube(s,bp+glm::vec3(px,0.75f,pz),{0.18f,1.5f,0.18f},{0.38f,0.25f,0.20f});}}}} // Bedposts
    drawCylinder(s, {90.0f, 104.0f, -30.0f}, 0.22f, 18.0f, {0.44f, 0.39f, 0.35f});
    drawHouseBanner(s, {79.5f, 116.0f, -30.0f}, 4.2f, 8.0f, 90.0f, houseTex[0], glm::vec3(0.55f, 0.12f, 0.12f));
#endif
#if 0
    // === RAVENCLAW TOWER (h=105, r=10) ===
    drawRoundTower({-105.0f, 0.0f, 15.0f}, 10.0f, 105.0f, 28.0f, tC, {0.15000000000000002f, 0.2f, 0.6000000000000001f});
    { glm::vec3 rp{-105.0f, 0.0f, 15.0f}; float r=10.0f;
        // Eagle knocker at base door
        drawCylinder(s,rp+glm::vec3(r*0.95f,2.0f,0),0.5f,0.3f,{0.8999999999999999f, 0.55f, 0.5249999999999999f}); // Bronze disc
        drawSphere(s,rp+glm::vec3(r*0.95f,2.5f,0),0.35f,{0.9299999999999999f, 0.57f, 0.495f}); // Eagle head
        // Common room at y=20: blue carpet + statue of Ravenclaw
        drawCylinder(s,rp+glm::vec3(0,19.8f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
        drawCube(s,rp+glm::vec3(0,19.8f,0),{r*1.6f,0.12f,r*1.6f},{0.15000000000000002f, 0.15f, 0.63f}); // Blue carpet
        // Statue of Rowena Ravenclaw
        drawCube(s,rp+glm::vec3(-r*0.6f,20.3f,0),{1.5f, 0.4f, 1.5f},{0.72f, 0.68f, 0.75f}); // Plinth
        drawCube(s,rp+glm::vec3(-r*0.6f,21.5f,0),{1.2f, 2.5f, 0.9f},{0.65f, 0.60f, 0.70f}); // Body
        drawSphere(s,rp+glm::vec3(-r*0.6f,23.3f,0),0.45f,{0.65f, 0.60f, 0.70f}); // Head
        drawCube(s,rp+glm::vec3(-r*0.6f,23.8f,0),{1.35f, 0.2f, 1.35f},{0.95f, 0.80f, 0.35f},true); // Diadem glow
        // Library alcove bookshelves
        for(int s2=0;s2<4;s2++){float sa=glm::radians(s2*90.0f+45.0f);
            glm::vec3 sp=rp+glm::vec3(cos(sa)*r*0.80f,21.5f,sin(sa)*r*0.80f);
            drawCube(s,sp,{0.4f,2.0f,r*0.55f},{0.42000000000000004f, 0.2f, 0.21000000000000002f});
            for(int b=0;b<6;b++)drawCube(s,sp+glm::vec3(0,-0.8f+b*0.3f,0),{0.35f,0.25f,r*0.2f},{0.3f+b*0.08f,0.2f,0.2f});}}
    // === NORTH TOWER / DIVINATION (h=95, r=9) ===
    drawRoundTower({0.0f, 0.0f, -150.0f}, 9.0f, 95.0f, 25.0f, tC, rC);
    { glm::vec3 np{0.0f, 0.0f, -150.0f}; float r=9.0f;
        // Trapdoor at base of classroom floor
        drawCylinder(s,np+glm::vec3(0,19.8f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
        drawCube(s,np+glm::vec3(0,20.05f,0),{2.25f, 0.15f, 2.25f},{0.5249999999999999f, 0.28f, 0.27f}); // Trapdoor hatch
        // Always-lit fireplace
        drawCube(s,np+glm::vec3(0,21.0f,-r*0.78f),{4.5f, 3.5f, 1.2000000000000002f},{0.33f, 0.16f, 0.18f}); // Surround
        drawCube(s,np+glm::vec3(0,21.0f,-r*0.72f),{3.3000000000000003f, 2.5f, 0.6000000000000001f},{1.35f, 0.5f, 0.15000000000000002f},true); // Fire
        // Small circular tables + pouffes
        for(int t=0;t<5;t++){float ta=glm::radians(t*72.0f);glm::vec3 tp=np+glm::vec3(cos(ta)*r*0.5f,20.4f,sin(ta)*r*0.5f);
            drawCylinder(s,tp,0.9f,0.2f,{0.63f, 0.32f, 0.33f}); // Table
            drawSphere(s,tp+glm::vec3(0,0.5f,0),0.38f,{1.0499999999999998f, 0.85f, 1.5f},true); // Crystal ball
            for(int p=0;p<3;p++){float pa=glm::radians(p*120.0f);
                drawSphere(s,tp+glm::vec3(cos(pa)*1.4f,0.15f,sin(pa)*1.4f),0.4f,{0.8999999999999999f, 0.18f, 0.27f});}}} // Pouffes
    // === WEST TOWER / OWLERY (h=80, r=8) ===
    drawRoundTower({-135.0f, 0.0f, -45.0f}, 8.0f, 80.0f, 15.0f, tC, {0.22499999999999998f, 0.15f, 0.30000000000000004f});
    drawCylinder(s, {-135.0f, 75.0f, -45.0f}, 7.5f, 10.0f, {0.15000000000000002f, 0.1f, 0.15000000000000002f});
    { glm::vec3 op{-135.0f, 0.0f, -45.0f}; float r=8.0f;
        // Floor-to-ceiling perches on walls every 5 units
        for(int y=3;y<78;y+=5){for(int p=0;p<8;p++){float pa=glm::radians(p*45.0f);
            glm::vec3 pp=op+glm::vec3(cos(pa)*r*0.85f,(float)y,sin(pa)*r*0.85f);
            drawCube(s,pp,{r*0.25f,0.15f,0.4f},{0.5700000000000001f, 0.28f, 0.27f}); // Perch bar
            if((y+p)%3==0)drawSphere(s,pp+glm::vec3(0,0.35f,0),0.22f,{1.32f, 0.84f, 1.2000000000000002f});}}
        // Straw/droppings floor covering (brown flat at ground)
        drawCylinder(s,op+glm::vec3(0,0.15f,0),r*0.88f,0.3f,{0.78f, 0.38f, 0.33f});
        // Central stone pedestal for letter-tying
        drawCylinder(s,op+glm::vec3(0,0.45f,0),0.8f,0.9f,{0.75f, 0.45f, 0.6000000000000001f});
        drawCube(s,op+glm::vec3(0,1.5f,0),{3.0f, 0.2f, 3.0f},{0.675f, 0.4f, 0.5249999999999999f});}
    // === DARK TOWER / PRISON (h=140, 12x12) ===
    drawSquareTower({60.0f, 0.0f, -135.0f}, 12.0f, 12.0f, 140.0f, 40.0f, {0.44999999999999996f, 0.28f, 0.42000000000000004f}, {0.12f, 0.08f, 0.12f});
    { // Dark Tower interior: iron bars at each floor level, prison cell at apex
        glm::vec3 dt{60.0f, 0.0f, -135.0f}; float dh=140.0f, dhw=12.0f;
        // Iron bar grilles on south & north walls at each floor
        for(int i=0;i<6;i++){
            float y=20.0f+i*20.0f;
            for(int b=-2;b<=2;b++){
                drawCube(s,dt+glm::vec3(b*2.0f, y,-dhw*0.5f+0.2f),{0.5f,3.0f,0.45f},{0.12f,0.08f,0.12f}); // South bars
                drawCube(s,dt+glm::vec3(b*2.0f, y, dhw*0.5f-0.2f),{0.5f,3.0f,0.45f},{0.12f,0.08f,0.12f}); // North bars
            }
        }
        // High landing + iron cell at apex
        float top=138.0f;
        drawCube(s,dt+glm::vec3(0,top,0),{10.0f,0.4f,10.0f},{0.48f,0.28f,0.375f}); // Landing floor (inside tower)
        for(int b=-2;b<=2;b++){
            drawCube(s,dt+glm::vec3(b*2.0f,top+2.5f,-dhw*0.5f+0.2f),{0.4f,5.0f,0.4f},{0.33f,0.22f,0.33f}); // South bars
            drawCube(s,dt+glm::vec3(b*2.0f,top+2.5f, dhw*0.5f-0.2f),{0.4f,5.0f,0.4f},{0.33f,0.22f,0.33f}); // North bars
        }
        drawCube(s,dt+glm::vec3(0,top+1.5f,-dhw*0.5f+0.2f),{10.0f,0.25f,0.4f},{0.33f,0.22f,0.33f}); // Horizontal rail S
        drawCube(s,dt+glm::vec3(0,top+3.5f,-dhw*0.5f+0.2f),{10.0f,0.25f,0.4f},{0.33f,0.22f,0.33f});   // Horizontal rail S2
    }
    // === HEADMASTER'S TOWER CLUSTER (h=120, r=9) ===
    drawRoundTower({-45.0f, 0.0f, -75.0f}, 9.0f, 120.0f, 35.0f, tC, rC);
    // Headmaster cluster sub-turrets — drawn as plain shells (no auto interior to avoid floating furniture)
    drawCylinder(s, {-36.0f, 105.0f, -66.0f}, 4.0f, 30.0f, tC, false, wallTex, glm::vec2(0.5f, 3.0f));
    drawCone(s,    {-36.0f, 135.0f, -66.0f}, 4.2f, 15.0f, rC, false, roofTex, glm::vec2(0.5f, 1.5f));
    for(int b=0;b<6;b++){float a=glm::radians(b*60.0f);
        drawCube(s,{-36.0f+cos(a)*3.6f,136.5f,-66.0f+sin(a)*3.6f},{1.5f,2.5f,1.5f},tC);}
    drawCylinder(s, {-54.0f, 127.5f, -67.5f}, 3.0f, 20.0f, tC, false, wallTex, glm::vec2(0.4f, 2.0f));
    drawCone(s,    {-54.0f, 147.5f, -67.5f}, 3.15f, 10.0f, rC, false, roofTex, glm::vec2(0.4f, 1.0f));
    for(int b=0;b<6;b++){float a=glm::radians(b*60.0f);
        drawCube(s,{-54.0f+cos(a)*2.7f,148.5f,-67.5f+sin(a)*2.7f},{1.2f,2.0f,1.2f},tC);}
    // Structural support columns — rise from ground (y=0) to the base of each sub-turret
    drawCylinder(s, {-36.0f, 0.0f, -66.0f},  2.5f, 105.0f, tC); // supports sub-turret at y=105
    drawCylinder(s, {-54.0f, 0.0f, -67.5f},  2.0f, 127.5f, tC); // supports sub-turret at y=127.5
    { glm::vec3 hp{-45.0f, 0.0f, -75.0f}; float r=9.0f;
        // Gargoyle at base
        drawSphere(s,hp+glm::vec3(r*0.9f,3.5f,0),0.7f,{0.5700000000000001f, 0.34f, 0.44999999999999996f}); // Gargoyle head
        drawCube(s,hp+glm::vec3(r*0.9f,2.2f,0),{1.5f, 2.4f, 1.2000000000000002f},{0.54f, 0.32f, 0.42000000000000004f}); // Gargoyle body
        // Moving spiral staircase — stair.jpg textured treads
        for(int i=0;i<60;i++){float a=glm::radians(i*7.0f);
            drawCube(s,hp+glm::vec3(cos(a)*r*0.65f,i*2.0f,sin(a)*r*0.65f),{2.4f,0.3f,1.35f},{0.62f,0.50f,0.46f},false,stairTex,glm::vec2(0.48f,0.12f));}
        // Circular office at y=60: portrait frames all around
        float oY=60.0f; drawCylinder(s,hp+glm::vec3(0,oY-0.2f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
        for(int p=0;p<8;p++){float pa=glm::radians(p*45.0f);
            drawCube(s,hp+glm::vec3(cos(pa)*r*0.84f,oY+2.0f,sin(pa)*r*0.84f),{1.9500000000000002f, 2.0f, 0.27f},{0.48f, 0.24f, 0.21000000000000002f}); // Frame
            drawCube(s,hp+glm::vec3(cos(pa)*r*0.84f,oY+2.0f,sin(pa)*r*0.84f),{1.5f, 1.6f, 0.33f},{0.55f+p*0.04f,0.48f,0.38f});} // Portrait
        // Spindly instrument tables
        for(int t=0;t<4;t++){float ta=glm::radians(t*90.0f+22.5f);glm::vec3 tp=hp+glm::vec3(cos(ta)*r*0.5f,oY+0.4f,sin(ta)*r*0.5f);
            drawCylinder(s,tp,0.12f,1.0f,{0.6000000000000001f, 0.34f, 0.36f}); // Leg
            drawCube(s,tp+glm::vec3(0,1.1f,0),{1.7999999999999998f, 0.12f, 1.2000000000000002f},{0.5249999999999999f, 0.28f, 0.27f}); // Tabletop
            drawSphere(s,tp+glm::vec3(0,1.5f,0),0.25f,{1.0499999999999998f, 0.8f, 1.35f},true);} // Instrument glow
        // Phoenix perch + Sorting Hat + Sword of Gryffindor
        drawCylinder(s,hp+glm::vec3(0,oY+0.4f,r*0.5f),0.15f,1.8f,{0.5700000000000001f, 0.28f, 0.27f}); // Fawkes perch
        drawSphere(s,hp+glm::vec3(0,oY+2.4f,r*0.5f),0.4f,{1.35f, 0.4f, 0.07500000000000001f},true); // Fawkes (glowing)
        drawCone(s,hp+glm::vec3(r*0.55f,oY+0.6f,0),0.28f,0.8f,{0.5700000000000001f, 0.3f, 0.27f}); // Sorting Hat
        drawCube(s,hp+glm::vec3(-r*0.5f,oY+1.5f,0),{0.18f, 2.8f, 0.18f},{1.125f, 0.7f, 0.8250000000000001f}); // Sword blade
        drawCube(s,hp+glm::vec3(-r*0.5f,oY+1.0f,0),{1.7999999999999998f, 0.15f, 0.22499999999999998f},{0.8250000000000001f, 0.45f, 0.44999999999999996f});} // Crossguard
#endif
    // === CLOCK TOWER HUB (courtyard plinth + arches + tapered shaft + clock + bell chamber + roof; bridges to hall & library) ===
    drawClockTowerHub(s, glm::vec3(0.0f, 0.0f, -22.5f), g_sceneTime);

    // ---------------- MAIN HUBS & WINGS (library + hospital ward + two wider classroom blocks — hospital moved -Z to clear Great Hall) ----------------
    drawLibraryInterior(s, {75.0f, 0.0f, 45.0f}, 30.0f, 45.0f, 60.0f);   // majestic medieval library wing (east)
    drawHospitalWingInterior(s, {-75.0f, 0.0f, 30.0f}, 50.0f, 44.0f, 50.0f); // bright hospital wing (west of castle; z < hall front)
    drawClassroomWingInterior(s, {-75.0f, 0.0f, -30.0f}, 38.0f, 36.0f, 42.0f); // west classrooms — wider for readability
    drawClassroomWingInterior(s, {45.0f, 0.0f, -60.0f}, 54.0f, 36.0f, 34.0f);  // south classrooms — wider

    // ---------------- GREENHOUSE COMPLEX (3 white-roofed houses + house flags) ----------------
    const glm::vec3 ghHouseCol[4] = {
        {0.55f, 0.12f, 0.12f}, {0.12f, 0.42f, 0.18f}, {0.18f, 0.22f, 0.55f}, {0.55f, 0.48f, 0.12f}
    };
    for(int i=0; i<3; i++) {
        glm::vec3 gp = {100.0f + i*26.0f, 0.0f, 100.0f};
        drawCube(s, gp + glm::vec3(0, 10.0f, 0), {22.5f, 20.0f, 45.0f}, {1.2000000000000002f, 0.9f, 1.275f}, false, wallTex, glm::vec2(1.5f, 2.0f));
        drawCube(s, gp + glm::vec3(0, 11.0f,  15.1f), {19.5f, 18.0f, 0.44999999999999996f}, {1.275f, 0.95f, 1.35f}, false, windowTex, glm::vec2(1.8f, 1.8f));
        drawCube(s, gp + glm::vec3(0, 11.0f, -15.1f), {19.5f, 18.0f, 0.44999999999999996f}, {1.275f, 0.95f, 1.35f}, false, windowTex, glm::vec2(1.8f, 1.8f));
        drawCube(s, gp + glm::vec3( 7.6f, 11.0f, 0), {0.44999999999999996f, 18.0f, 42.0f}, {1.275f, 0.95f, 1.35f}, false, windowTex, glm::vec2(2.8f, 1.8f));
        drawCube(s, gp + glm::vec3(-7.6f, 11.0f, 0), {0.44999999999999996f, 18.0f, 42.0f}, {1.275f, 0.95f, 1.35f}, false, windowTex, glm::vec2(2.8f, 1.8f));
        // Bright white-ish glasshouse roofs (readable as “three white houses”)
        drawPyramid(s, gp + glm::vec3(0, 20.0f, 0), {22.799999999999997f, 10.0f, 45.3f}, {0.94f, 0.94f, 0.97f});
        drawCube(s, gp + glm::vec3(0, 3.5f, 0), {15.0f, 7.0f, 36.0f}, {0.30000000000000004f, 0.8f, 0.30000000000000004f}, true);
        drawCube(s, gp + glm::vec3(0, 0.3f, 0), {24.75f, 0.6f, 47.25f}, {0.675f, 0.42f, 0.5700000000000001f});
        int hi = i % 4;
        drawCylinder(s, gp + glm::vec3(-7.0f, 10.0f, 16.0f), 0.14f, 20.0f, {0.42f, 0.38f, 0.34f});
        drawHouseBanner(s, gp + glm::vec3(-8.2f, 22.0f, 17.0f), 3.2f, 5.0f, 15.0f, houseTex[hi], ghHouseCol[hi]);
    }

    // ---------------- DUNGEONS & UNDERGROUND ----------------
    // Potions classroom - fully underground (top at Y=-4, below ground surface at Y=0)
    drawCube(s, {0.0f, -16.0f, 37.5f}, {60.0f, 18.0f, 45.0f}, {0.33f, 0.2f, 0.30000000000000004f});
    // Slytherin Common Room glowing windows (lake bed level)
    for(int i=0; i<4; i++) {
        drawCube(s, {20.0f + i*10.0f, -3.5f, 120.0f}, {6.0f, 3.0f, 1.5f}, {0.15000000000000002f, 0.8f, 0.44999999999999996f}, true);
    }
    // Chamber of secrets entrance - shifted so only top ring shows at surface
    drawCylinder(s, {-22.5f, -28.0f, 30.0f}, 6.0f, 28.0f, {0.12f, 0.07f, 0.10500000000000001f});

    // --- TOWER DOOR ARCHES & ENTRY STEPS ---
    glm::vec3 archC(0.50f,0.44f,0.39f), stepC(0.52f,0.46f,0.42f);
    // Helper: draw a gothic arch portal at pos, facing rotY (0=south/+Z, 90=east/+X)
    auto drawTowerArch = [&](glm::vec3 pos, float rotY, float w=5.0f, float h=9.0f, bool withDoors = true) {
        glm::mat4 base = glm::rotate(glm::mat4(1), glm::radians(rotY), glm::vec3(0,1,0));
        glm::vec3 fw = glm::vec3(base * glm::vec4(0,0,1,0)); // forward direction
        glm::vec3 rt = glm::vec3(base * glm::vec4(1,0,0,0)); // right direction
        // Left pillar
        drawCube(s, pos - rt*(w*0.5f+0.6f) + glm::vec3(0,h*0.5f,0), {1.2f,h,1.5f}, archC, false, wallTex, glm::vec2(0.15f,0.9f));
        // Right pillar
        drawCube(s, pos + rt*(w*0.5f+0.6f) + glm::vec3(0,h*0.5f,0), {1.2f,h,1.5f}, archC, false, wallTex, glm::vec2(0.15f,0.9f));
        // Keystone arch over opening
        drawPyramid(s, pos + glm::vec3(0,h,0), {w+2.5f, h*0.4f, 2.0f}, archC, wallTex, glm::vec2(0.5f,0.4f));
        // Lintel beam
        drawCube(s, pos + glm::vec3(0,h-0.6f,0), {w+2.4f,1.2f,1.6f}, {0.63f, 0.36f, 0.44999999999999996f});
        if(withDoors) {
            drawCastleDoor(s, pos - rt*(w*0.5f) - fw*0.2f, 0.0f, {w*0.5f, h-1.0f, 0.4f}, false);
            drawCastleDoor(s, pos + rt*(w*0.5f) - fw*0.2f, 0.0f, {w*0.5f, h-1.0f, 0.4f}, true);
        }
    };

    // ---------------- COURTYARDS & BRIDGES (Beautified) ----------------
    // 1. CLOCK TOWER COURTYARD (Central)
    glm::vec3 clockCourtyardPos = {0.0f, 0.5f, -22.5f};
    drawCube(s, clockCourtyardPos, {90.0f, 1.0f, 75.0f}, {0.48f, 0.47f, 0.50f}, false, floorTex, glm::vec2(18.0f, 15.0f));
    // Central Fountain in Clock Courtyard
    drawCylinder(s, clockCourtyardPos + glm::vec3(0, 0.5f, 0), 6.5f, 1.2f, {0.42f, 0.44f, 0.46f}, false, wallTex, glm::vec2(2.0f, 0.5f));
    drawDisk(s, clockCourtyardPos + glm::vec3(0, 1.6f, 0), 6.0f, {0.2f, 0.4f, 0.8f}, true, outsideTex, glm::vec2(1.0f)); // Water
    drawCylinder(s, clockCourtyardPos + glm::vec3(0, 0.5f, 0), 1.2f, 4.5f, {0.4f, 0.42f, 0.45f}, false, wallTex, glm::vec2(0.5f, 1.5f)); // Fountain core
    drawSphere(s, clockCourtyardPos + glm::vec3(0, 5.0f, 0), 1.5f, {0.7f, 0.8f, 0.9f}, true); // Fountain topper

    // 2. ENTRANCE COURTYARD (Viaduct)
    glm::vec3 entryCourtyardPos = {108.0f, 0.51f, 0.0f};
    drawCube(s, entryCourtyardPos, {36.0f, 1.0f, 58.0f}, {0.72f, 0.45f, 0.63f}, false, floorTex, glm::vec2(6.0f, 10.0f));
    // Stone benches and small archways
    for (int side : {-1, 1}) {
        for (float bz = -20.0f; bz <= 20.0f; bz += 15.0f) {
            drawCube(s, entryCourtyardPos + glm::vec3(side * 14.0f, 1.5f, bz), {2.5f, 1.2f, 6.0f}, {0.55f, 0.52f, 0.50f}, false, wallTex, glm::vec2(0.5f, 1.0f));
        }
    }

    // 3. MIDDLE COURTYARD (Transfiguration) - Between Library and Classrooms
    glm::vec3 midCourtyardPos = {-85.0f, 0.5f, -85.0f};
    drawCube(s, midCourtyardPos, {60.0f, 1.0f, 50.0f}, {0.45f, 0.55f, 0.45f}, false, floorTex, glm::vec2(12.0f, 10.0f));
    // Garden plot (grass)
    drawCube(s, midCourtyardPos + glm::vec3(0, 0.1f, 0), {40.0f, 1.1f, 30.0f}, {0.15f, 0.45f, 0.15f}, false, outsideTex, glm::vec2(4.0f, 3.0f));
    // Central Statue
    drawCube(s, midCourtyardPos + glm::vec3(0, 1.5f, 0), {3.0f, 1.2f, 3.0f}, {0.4f, 0.38f, 0.35f}, false, wallTex);
    drawCylinder(s, midCourtyardPos + glm::vec3(0, 2.7f, 0), 0.8f, 4.0f, {0.6f, 0.62f, 0.65f});
    drawSphere(s, midCourtyardPos + glm::vec3(0, 7.0f, 0), 1.2f, {0.7f, 0.72f, 0.75f});

#if 0
    // ====== BRIDGES — Mathematical surface-to-surface connections ======
    // Formula: start = centerA + normalize(centerB-centerA) * radiusA
    //          end   = centerB + normalize(centerA-centerB) * radiusB
    // All heights (Y) reflect realistic door heights on that tower

    // BRIDGE 1: Gryffindor (90,0,-30) r=11  →  Astronomy (30,0,-100) r=13
    // d = normalize(-60, 0, -70) = (-0.6509, 0, -0.7590)
    // start = (90-7.16, 50, -30-8.35) = (82.84, 50, -38.35)
    // end   = (30+8.46, 60, -100+9.87) = (38.46, 60, -90.13)
    {
        glm::vec3 cA{90.f,0.f,-30.f}, cB{30.f,0.f,-100.f};
        glm::vec3 d = glm::normalize(cB-cA);
        glm::vec3 s1 = cA + d*11.f; s1.y = 50.f;
        glm::vec3 e1 = cB - d*13.f; e1.y = 60.f;
        drawCoveredBridge(s, s1, e1, 7.5f, 6.5f);
        float angA = glm::degrees(atan2(d.x, d.z));
        float angB = glm::degrees(atan2(-d.x, -d.z));
        drawTowerArch(s1, angA, 6.0f, 7.0f);
        drawTowerArch(e1, angB, 5.5f, 7.0f);
    }

    // BRIDGE 2: NorthTower (0,0,-150) r=9  →  Headmaster (-45,0,-75) r=9
    // d = normalize(-45, 0, 75) = (-0.5145, 0, 0.8575)
    // start = (0-4.63, 45, -150+7.72) = (-4.63, 45, -142.28)
    // end   = (-45+4.63, 55, -75-7.72) = (-40.37, 55, -82.72)
    {
        glm::vec3 cA{0.f,0.f,-150.f}, cB{-45.f,0.f,-75.f};
        glm::vec3 d = glm::normalize(cB-cA);
        glm::vec3 s2 = cA + d*9.f; s2.y = 45.f;
        glm::vec3 e2 = cB - d*9.f; e2.y = 55.f;
        drawCoveredBridge(s, s2, e2, 6.0f, 6.0f);
        float angA = glm::degrees(atan2(d.x, d.z));
        float angB = glm::degrees(atan2(-d.x, -d.z));
        drawTowerArch(s2, angA, 4.5f, 6.5f);
        drawTowerArch(e2, angB, 4.5f, 6.5f);
    }

    // BRIDGE 3: Ravenclaw (-105,0,15) r=10  →  Hospital Wing east face (-80,0,35)
    // d = normalize(25, 0, 20) = (0.7809, 0, 0.6247)
    // start = (-105+7.81, 35, 15+6.25) = (-97.19, 35, 21.25)
    // end   = fixed at wing east face (-80, 35, 35)
    {
        glm::vec3 cA{-105.f,0.f,15.f};
        glm::vec3 target{-80.f,0.f,35.f}; // wing east-face centre
        glm::vec3 d = glm::normalize(target - cA);
        glm::vec3 s3 = cA + d*10.f; s3.y = 35.f;
        glm::vec3 e3 = target; e3.y = 35.f;
        drawCoveredBridge(s, s3, e3, 6.0f, 5.5f);
        float angA = glm::degrees(atan2(d.x, d.z));
        float angB = glm::degrees(atan2(-d.x, -d.z));
        drawTowerArch(s3, angA, 4.0f, 6.0f);
        drawTowerArch(e3, angB, 4.0f, 6.0f);
    }

    // BRIDGE 4: Grand Staircase (0,0,-22.5) r=16  →  Dark Tower (60,0,-135) entry (r=9)
    // d = normalize(60, 0, -112.5) = (0.4706, 0, -0.8824)
    // start = (0+7.53, 42, -22.5-14.12) = (7.53, 42, -36.62)
    // end   = (60-4.24, 42, -135+7.94) = (55.76, 42, -127.06)
    {
        glm::vec3 cA{0.f,0.f,-22.5f}, cB{60.f,0.f,-135.f};
        glm::vec3 d = glm::normalize(cB-cA);
        glm::vec3 s4 = cA + d*16.f; s4.y = 42.f;
        glm::vec3 e4 = cB - d*9.f;  e4.y = 42.f;
        drawCoveredBridge(s, s4, e4, 6.0f, 6.0f);
        float angA = glm::degrees(atan2(d.x, d.z));
        float angB = glm::degrees(atan2(-d.x, -d.z));
        drawTowerArch(s4, angA, 4.0f, 6.5f);
        drawTowerArch(e4, angB, 4.5f, 6.5f);
    }
#endif
    auto drawEntrySteps = [&](glm::vec3 base, float rotY, int n=5) {
        glm::mat4 rot = glm::rotate(glm::mat4(1), glm::radians(rotY), glm::vec3(0,1,0));
        glm::vec3 fw = glm::vec3(rot * glm::vec4(0,0,1,0));
        const float stepH = 0.45f, stepW = 6.0f, stepD = 2.0f;
        for(int i=0;i<n;i++) {
            // i=0 is closest to tower (highest step), i=n-1 is farthest (ground level)
            // Each step sits on top of the previous — properly stacked stairs
            float stepBottom = (float)(n - 1 - i) * stepH;
            float stepCenter = stepBottom + stepH * 0.5f;
            drawCube(s, base + fw*(i*stepD + stepD*0.5f) + glm::vec3(0, stepCenter, 0),
                     {stepW, stepH, stepD}, stepC, false, stairTex, glm::vec2(0.5f, 0.2f));
        }
    };
#if 0
    drawTowerArch({30.0f, 0.0f, -80.5f}, 0.0f);
    drawEntrySteps({30.0f, 0.0f, -80.5f}, 0.0f);
    drawTowerArch({-90.0f, 0.0f, 15.0f}, -90.0f);
    drawEntrySteps({-90.0f, 0.0f, 15.0f}, 90.0f);
    drawTowerArch({0.0f, 0.0f, -136.5f}, 0.0f);
    drawEntrySteps({0.0f, 0.0f, -136.5f}, 0.0f);
    drawTowerArch({-123.0f, 0.0f, -45.0f}, -90.0f);
    drawEntrySteps({-123.0f, 0.0f, -45.0f}, 90.0f);
    drawTowerArch({-31.5f, 0.0f, -75.0f}, -90.0f);
    drawEntrySteps({-31.5f, 0.0f, -75.0f}, 90.0f);
    drawTowerArch({60.0f, 0.0f, -126.0f}, 0.0f, 4.0f, 9.0f);
    drawEntrySteps({60.0f, 0.0f, -126.0f}, 0.0f);
#endif
#if 0
    // Gryffindor round tower entry (when tower enabled)
    drawTowerArch({73.5f, 0.0f, -30.0f}, 90.0f);
    drawEntrySteps({73.5f, 0.0f, -30.0f}, -90.0f);
#endif

    // ============================================================
    // TOWER NAVIGATION SYSTEM — Structural Connectors & Markers
    // ------------------------------------------------------------
    // Each tower is divided into three vertical zones:
    //   BASE  — Foundation entry ring + physical door arch (drawn above)
    //   MID   — Primary functional area (interior furnishings already drawn)
    //   APEX  — Defensive/aesthetic roof element and connection point
    //
    // Connection types rendered here:
    //   Physical  → Stone bridge or visible spiral staircase (drawn as geometry)
    //   Secret    → Glowing portrait/vanishing-stair threshold frame
    //   Teleport  → Animated spinning portal ring
    // ============================================================

#if 0
    // --- T: ASTRONOMY TOWER — Physical connection; observation deck at tower apex ---
    drawCylinder(s, {30.0f, 0.02f, -100.0f}, 14.5f, 0.18f, {0.55f, 0.48f, 0.38f});
    {
        float apY = 148.0f;
        drawCylinder(s, {30.0f, apY, -100.0f}, 12.0f, 1.2f, {0.48f, 0.42f, 0.37f});
        for(int b = 0; b < 10; b++) {
            float ang = glm::radians(b * 36.0f);
            float rx = cos(ang) * 12.0f, rz = sin(ang) * 12.0f;
            drawCube(s, {30.0f + rx, apY + 2.2f, -100.0f + rz}, {2.0f, 2.5f, 2.0f}, {0.50f, 0.44f, 0.39f});
        }
        drawCylinder(s, {30.0f + 4.0f, apY + 1.2f, -100.0f}, 0.35f, 3.5f, {0.30f, 0.26f, 0.22f});
        drawCone(s,    {30.0f + 4.0f, apY + 4.7f, -100.0f}, 0.5f, 2.0f, {0.25f, 0.22f, 0.18f});
    }
#endif

#if 0
    // --- Y: GRYFFINDOR TOWER — portrait threshold (only with tower) ---
    drawCylinder(s, {90.0f, 0.02f, -30.0f}, 12.5f, 0.18f, {0.68f, 0.30f, 0.28f});
    drawSecretThreshold(s, {81.0f, 20.0f, -30.0f}, {1.0f, 0.75f, 0.25f});
#endif

    // --- T: CLOCK / GRAND STAIRCASE TOWER — courtyard ring at base ---
    drawCylinder(s, {0.0f, 0.02f, -22.5f}, 17.5f, 0.2f, {0.56f, 0.50f, 0.44f});

#if 0
    // --- R: RAVENCLAW TOWER — Secret connection (logical riddle knocker) ---
    // BASE ground paving ring
    drawCylinder(s, {-105.0f, 0.02f, 15.0f}, 11.5f, 0.18f, {0.30f, 0.35f, 0.72f});
    // MID: riddle-door threshold inside wall (x=-105+8=-97, inside tower wall at x=-105+10=-95)
    drawSecretThreshold(s, {-97.0f, 20.0f, 15.0f}, {0.55f, 0.65f, 1.0f});
    // Ravenclaw has no explicit interior staircase — add one inside the tower wall
    drawSpiralStair(s, {-105.0f, 0.0f, 15.0f}, 8.0f, 0.0f, 22.0f, {0.38f, 0.42f, 0.68f});

    // --- I: OWLERY — Physical connection (interior spiral staircase, open-top roost) ---
    // BASE ground paving ring
    drawCylinder(s, {-135.0f, 0.02f, -45.0f}, 9.5f, 0.18f, {0.52f, 0.44f, 0.35f});
    // Interior spiral stair inside Owlery wall (r=7 < tower r=8)
    drawSpiralStair(s, {-135.0f, 0.0f, -45.0f}, 7.0f, 0.0f, 78.0f, {0.48f, 0.40f, 0.33f});

    // --- H: HEADMASTER'S TOWER — Secret connection (gargoyle staircase) ---
    // BASE ground paving ring
    drawCylinder(s, {-45.0f, 0.02f, -75.0f}, 10.5f, 0.18f, {0.60f, 0.35f, 0.50f});
    // MID: secret threshold inside tower wall (x=-45+7.5=-37.5, inside wall at x=-45+9=-36)
    drawSecretThreshold(s, {-37.5f, 60.0f, -75.0f}, {0.85f, 0.45f, 1.0f});
    // APEX: floor ring marking the isolated office floor (inside wall r=8 < tower r=9)
    drawCylinder(s, {-45.0f, 61.5f, -75.0f}, 8.0f, 0.4f, {0.42f, 0.36f, 0.50f});

    // --- V: DIVINATION TOWER (North) — Physical connection via internal trapdoor ladder ---
    // BASE ground paving ring (slightly larger than tower r=9 → ring at r=10.5 is a ground border, fine)
    drawCylinder(s, {0.0f, 0.02f, -150.0f}, 10.5f, 0.18f, {0.72f, 0.55f, 0.30f});
    // MID: narrow vertical ladder centred inside tower (1 unit from center, stays inside r=9)
    for(int rung = 0; rung < 18; rung++) {
        float ry = 2.0f + rung * 1.1f;
        drawCube(s, {1.0f, ry, -150.0f}, {0.12f, 0.12f, 0.9f}, {0.42f, 0.35f, 0.28f}); // rung
        drawCube(s, {1.0f, ry, -149.55f}, {0.08f, 1.2f, 0.08f}, {0.38f, 0.30f, 0.22f}); // left rail
        drawCube(s, {1.0f, ry, -150.45f}, {0.08f, 1.2f, 0.08f}, {0.38f, 0.30f, 0.22f}); // right rail
    }
    // Trapdoor hatch frame at classroom floor (y=20), centred inside tower
    drawCube(s, {1.0f, 20.2f, -150.0f}, {2.5f, 0.2f, 2.5f}, {0.50f, 0.30f, 0.25f});
    drawCube(s, {1.0f, 20.3f, -150.0f}, {2.2f, 0.12f, 2.2f}, {0.35f, 0.22f, 0.15f}, true); // glowing open hatch

    // --- P: DARK TOWER — Teleport portal (exterior-only portkey, apex isolation) ---
    // BASE ground paving ring (square tower ~12x12 so inscribed r≈6; ring at r=7 is fine as border)
    drawCylinder(s, {60.0f, 0.02f, -135.0f}, 7.0f, 0.18f, {0.25f, 0.15f, 0.28f});
    // APEX: spinning teleport portal at prison apex (y=140)
    drawTeleportPortal(s, {60.0f, 140.0f, -135.0f}, {0.5f, 0.3f, 1.0f}); // purple portkey
    // No interior staircase — access is exterior portkey only
    // Exterior-only access marker (thin glowing column up the outside)
    for(int ec = 0; ec < 7; ec++) {
        float ey = 20.0f + ec * 18.0f;
        drawCube(s, {60.0f + 7.0f, ey, -135.0f}, {0.4f, 2.0f, 0.4f}, {0.4f, 0.2f, 0.55f}, true); // purple wall torches
    }
#endif

    // Great Hall
    // Great Hall & Library Lighting Checks
    bool insideHall = (vc && vc->pos.x >= HALL_MIN_X && vc->pos.x <= HALL_MAX_X &&
                       vc->pos.y >= HALL_MIN_Y && vc->pos.y <= HALL_MAX_Y &&
                       vc->pos.z >= HALL_MIN_Z && vc->pos.z <= HALL_MAX_Z);
    bool insideLibrary = (vc && vc->pos.x >= 60.0f && vc->pos.x <= 90.0f &&
                          vc->pos.y >= 0.0f && vc->pos.y <= 45.0f &&
                          vc->pos.z >= 15.0f && vc->pos.z <= 75.0f);
    bool inside = forceInside || insideHall || insideLibrary;
    // Exterior Great Hall Roof and Details
    drawPyramid(s, {0, 28.0f, 135.0f}, {96.0f, 22.0f, 126.0f}, {0.33f, 0.19f, 0.405f}, roofTex, glm::vec2(4.0f, 2.0f)); // Fixed Z coordinate from 90 to 135
    
    // Grand entrance
    drawGrandEntrance(s, {0, 2.0f, 195.0f}, doorAngle);
    
    // Unified Great Hall (Walls, Interior, and exact holes for windows/doors)
    drawGreatHallInterior(s);
    
    // Legacy exterior Great Hall windows completely removed here because 
    // `drawGreatHallInterior` now renders the correct, fully hierarchical Gothic windows 
    // accurately aligned inside structural wall gaps.
    // Exterior buttresses aligned with actual hall Z-range (75–195)
    for(float bz = 90.0f; bz <= 180.0f; bz += 30.0f) {
        drawCube(s, {-47.5f, 14.0f, bz}, {5.0f, 28.0f, 5.5f}, {0.68f, 0.45f, 0.55f}, false, wallTex, glm::vec2(0.35f, 2.8f));
        drawCube(s, { 47.5f, 14.0f, bz}, {5.0f, 28.0f, 5.5f}, {0.68f, 0.45f, 0.55f}, false, wallTex, glm::vec2(0.35f, 2.8f));
    }
    
    // Trees removed temporarily for clearer view of the castle outdoors
    // glm::vec3 tree(0.10f,0.18f,0.08f);
    // for(int i=0;i<80;i++) {
    //     float a=i*4.5f, d=140+(i%5)*15;
    //     float x=d*cos(glm::radians(a)), z=140+d*sin(glm::radians(a));
    //     drawCube(s, {x,9.0f,z}, {4.4f,20.0f,4.4f}, tree);
    //     drawPyramid(s, {x,20.0f,z}, {7.5f,14.0f,7.5f}, {0.14f,0.25f,0.12f});
    // }
    
    // Boathouse
    drawCube(s, {35.0f, 2.0f, 180.0f}, {12.0f, 4.0f, 8.0f}, {0.42f, 0.35f, 0.28f});
    drawPyramid(s, {35.0f, 6.0f, 180.0f}, {14.0f, 4.0f, 10.0f}, {0.25f, 0.20f, 0.18f});
    drawCube(s, {30.0f, 3.5f, 182.0f}, {0.6f, 0.8f, 0.6f}, {1.0f, 0.6f, 0.2f}, true); // Orange lantern left
    drawCube(s, {40.0f, 3.5f, 182.0f}, {0.6f, 0.8f, 0.6f}, {1.0f, 0.6f, 0.2f}, true); // Orange lantern right
    
    // Candles (exterior only)
    if(pointLightsOn && !inside) {
        for(auto &c : candles) {
            if(c.enabled) {
                if(c.position.y > 10.0f) {
                    drawCube(s, c.position + glm::vec3(0,-3.0f,0), {0.5f,6.0f,0.5f}, {0.35f,0.28f,0.22f});
                }
                drawCandle(s, c.position, c.intensity);
            }
        }
    }
}

// RENDER FUNCTION
void renderViewport(GLuint s, Camera &cam, int mode, int fbW, int fbH) {
    if(fbW < 1) fbW = 1;
    if(fbH < 1) fbH = 1;
    glViewport(0, 0, fbW, fbH);
    bool amb=ambientOn, diff=diffuseOn, spec=specularOn, dir=directionalLightOn, pt=pointLightsOn, spot=spotLightOn, forceInside=false;
    bool inHall = cam.pos.x>=HALL_MIN_X&&cam.pos.x<=HALL_MAX_X&&cam.pos.y>=HALL_MIN_Y&&cam.pos.y<=HALL_MAX_Y&&cam.pos.z>=HALL_MIN_Z&&cam.pos.z<=HALL_MAX_Z;
    float sunStr = inHall ? 0.12f : 1.0f;
    glm::vec3 sunCol = glm::vec3(1.0f,0.96f,0.88f) * sunStr;
    
    glUniform1i(glGetUniformLocation(s,"ambientEnabled"),amb?1:0);
    glUniform1i(glGetUniformLocation(s,"diffuseEnabled"),diff?1:0);
    glUniform1i(glGetUniformLocation(s,"specularEnabled"),spec?1:0);
    glUniform1i(glGetUniformLocation(s,"directionalLightEnabled"),dir?1:0);
    glUniform1i(glGetUniformLocation(s,"pointLightsEnabled"),pt?1:0);
    glUniform3fv(glGetUniformLocation(s,"directionalLightColor"),1,glm::value_ptr(sunCol));
    
    glm::mat4 view=glm::lookAt(cam.pos, cam.pos+cam.front, cam.up);
    glm::mat4 proj=customPerspective(fov,(float)fbW/(float)fbH,0.1f,1200.0f);
    glUniformMatrix4fv(glGetUniformLocation(s,"view"),1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(s,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(s,"viewPos"),1,glm::value_ptr(cam.pos));
    
    spotLightData.position = cam.pos;
    spotLightData.direction = cam.front;
    glUniform3fv(glGetUniformLocation(s,"spotLight.position"),1,glm::value_ptr(spotLightData.position));
    glUniform3fv(glGetUniformLocation(s,"spotLight.direction"),1,glm::value_ptr(spotLightData.direction));
    glUniform1i(glGetUniformLocation(s,"spotLight.enabled"),(spot&&spotLightOn)?1:0);
    glUniform1i(glGetUniformLocation(s,"lightingModel"), g_lightingModel);
    glUniform1i(glGetUniformLocation(s,"textureBlendMode"), g_textureBlendMode);
    
    drawHogwarts(s, forceInside, &cam);
}

// MAIN
int main() {
    if(!glfwInit()){std::cerr<<"GLFW init failed\n";return -1;}
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3); glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE); glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
    GLFWwindow* win=glfwCreateWindow(SCR_WIDTH,SCR_HEIGHT,"Hogwarts Castle - Gothic Edition",nullptr,nullptr);
    if(!win){std::cerr<<"Window failed\n";glfwTerminate();return -1;}
    glfwMakeContextCurrent(win); glfwSetInputMode(win,GLFW_CURSOR,GLFW_CURSOR_NORMAL);
    glfwSetKeyCallback(win, greatHallWindowKeyCallback);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){std::cerr<<"GLAD failed\n";return -1;}
    
    glEnable(GL_DEPTH_TEST); glEnable(GL_PROGRAM_POINT_SIZE);
    GLuint prog=createShaderProgram();
    if(!prog){std::cerr<<"Shader program creation failed\n";glfwTerminate();return -1;}
    glUseProgram(prog);
    
    stbi_set_flip_vertically_on_load(true);
    wallTex    = loadTexture("brick_texture.jpg");
    roofTex    = loadTexture("roof.jpg");
    doorTex    = loadTexture("door.jpg");
    windowTex  = loadTexture("window.jpg");
    insideTex  = loadTexture("inside.jpg");
    floorTex   = loadTexture("floor.jpg");
    outsideTex = loadTexture("outside.jpg");
    stairTex   = loadTexture("stair.jpg");
    stair2Tex  = loadTexture("stair2.jpg");
    clockTex   = loadTexture("clock.jpg");
    tableTex   = loadTexture("table.jpg");
    chairTex   = loadTexture("chair.jpg");
    stageTex   = loadTexture("Stage.jpg");
    doorPartTex   = loadTexture("door-part.png");
    windowPartTex = loadTexture("window-part.png");
    houseTex[0] = loadTexture("gryff.jpeg");
    houseTex[1] = loadTexture("Sly.jpeg");
    houseTex[2] = loadTexture("Rav.jpeg");
    houseTex[3] = loadTexture("Haff.jpeg");
    
    wingStoneDarkTex  = loadTexture("stone_dark.jpg");
    wingStoneLightTex = loadTexture("stone_light.jpg");
    wingStoneMidTex   = loadTexture("stone_mid.jpg");
    
    setupCube(); setupPyramid(); setupSphere(); setupCylinder(); setupCone(); setupDisk(); setupRing(); setupRingFloor(); setupDoorCylinder(); setupCandle(); setupFlame(); setupQuad();
    
    cameras[0] = {{330,60,420},{-0.55f,-0.08f,-0.83f},{0,1,0},-140,-7};
    cameras[1] = {{0,480,90},{0,-1,0},{0,0,-1},-90,-89.9f};
    cameras[2] = {{0,60,420},{0,0,-1},{0,1,0},-90,0};
    cameras[3] = {{0,16.0f,127.5f},{0,0,1},{0,1,0},90,-3};
    
    printControls();
    
    while(!glfwWindowShouldClose(win)) {
        float cf=glfwGetTime(); deltaTime=cf-lastFrame; lastFrame=cf;
        g_sceneTime = cf;
        processInput(win);
        
        // Smooth door animation - constant speed
        float step = DOOR_SPEED * deltaTime;
        float targetAngle = doorOpen ? DOOR_OPEN_ANGLE : DOOR_CLOSE_ANGLE;
        if (doorAngle < targetAngle) {
            doorAngle += step;
            if (doorAngle > targetAngle) doorAngle = targetAngle;
        } else if (doorAngle > targetAngle) {
            doorAngle -= step;
            if (doorAngle < targetAngle) doorAngle = targetAngle;
        }
        
        // Back door animation (opens inward toward hall, positive angle)
        float backTargetAngle = backDoorOpen ? 80.0f : 0.0f;
        if (backDoorAngle < backTargetAngle) {
            backDoorAngle += step;
            if (backDoorAngle > backTargetAngle) backDoorAngle = backTargetAngle;
        } else if (backDoorAngle > backTargetAngle) {
            backDoorAngle -= step;
            if (backDoorAngle < backTargetAngle) backDoorAngle = backTargetAngle;
        }
        
        float targetWinAngle = windowOpen ? WINDOW_OPEN_ANGLE : 0.0f;
        if (windowAngle < targetWinAngle) {
            windowAngle += step;
            if (windowAngle > targetWinAngle) windowAngle = targetWinAngle;
        } else if (windowAngle > targetWinAngle) {
            windowAngle -= step;
            if (windowAngle < targetWinAngle) windowAngle = targetWinAngle;
        }
        windowAngle = std::min(WINDOW_OPEN_ANGLE, std::max(0.0f, windowAngle));
        
        glClearColor(0.42f,0.62f,0.92f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUseProgram(prog);
        
        float t=glfwGetTime();
        for(int i=0; i<candles.size() && i<MAX_POINT_LIGHTS; i++) {
            Candle &c = candles[i];
            float flick = 0.92f + sin(t*7+i*2.3f)*0.08f + sin(t*13+i*1.7f)*0.05f;
            glm::vec3 flamePos = c.position + glm::vec3(0, 0.42f, 0);
            glm::vec3 flickCol = c.color * flick * c.intensity;
            std::string base="pointLights["+std::to_string(i)+"].";
            glUniform3fv(glGetUniformLocation(prog,(base+"position").c_str()),1,glm::value_ptr(flamePos));
            glUniform3fv(glGetUniformLocation(prog,(base+"color").c_str()),1,glm::value_ptr(flickCol));
            glUniform1f(glGetUniformLocation(prog,(base+"constant").c_str()),0.4f);
            glUniform1f(glGetUniformLocation(prog,(base+"linear").c_str()),0.15f);
            glUniform1f(glGetUniformLocation(prog,(base+"quadratic").c_str()),0.08f);
            glUniform1i(glGetUniformLocation(prog,(base+"enabled").c_str()),c.enabled?1:0);
        }
        int nextLight = (int)candles.size();
        if(castleHallLights && nextLight <= 6) {
            glm::vec3 warm(1.15f, 1.05f, 0.88f);
            glm::vec3 pVault(0.0f, 24.5f, 135.0f);
            glUniform3fv(glGetUniformLocation(prog,"pointLights[6].position"),1,glm::value_ptr(pVault));
            glUniform3fv(glGetUniformLocation(prog,"pointLights[6].color"),1,glm::value_ptr(warm * 1.1f));
            glUniform1f(glGetUniformLocation(prog,"pointLights[6].constant"),0.32f);
            glUniform1f(glGetUniformLocation(prog,"pointLights[6].linear"),0.07f);
            glUniform1f(glGetUniformLocation(prog,"pointLights[6].quadratic"),0.018f);
            glUniform1i(glGetUniformLocation(prog,"pointLights[6].enabled"),1);
            glm::vec3 pFront(0.0f, 21.0f, 108.0f);
            glUniform3fv(glGetUniformLocation(prog,"pointLights[7].position"),1,glm::value_ptr(pFront));
            glUniform3fv(glGetUniformLocation(prog,"pointLights[7].color"),1,glm::value_ptr(warm));
            glUniform1f(glGetUniformLocation(prog,"pointLights[7].constant"),0.35f);
            glUniform1f(glGetUniformLocation(prog,"pointLights[7].linear"),0.08f);
            glUniform1f(glGetUniformLocation(prog,"pointLights[7].quadratic"),0.022f);
            glUniform1i(glGetUniformLocation(prog,"pointLights[7].enabled"),1);
            nextLight = 8;
        }
        for(int i=nextLight; i<MAX_POINT_LIGHTS; i++) {
            std::string base="pointLights["+std::to_string(i)+"].enabled";
            glUniform1i(glGetUniformLocation(prog,base.c_str()),0);
        }
        
        glUniform3fv(glGetUniformLocation(prog,"spotLight.color"),1,glm::value_ptr(spotLightData.color));
        glUniform1f(glGetUniformLocation(prog,"spotLight.cutOff"),spotLightData.cutOff);
        glUniform1f(glGetUniformLocation(prog,"spotLight.outerCutOff"),spotLightData.outerCutOff);
        glUniform1f(glGetUniformLocation(prog,"spotLight.constant"),spotLightData.constant);
        glUniform1f(glGetUniformLocation(prog,"spotLight.linear"),spotLightData.linear);
        glUniform1f(glGetUniformLocation(prog,"spotLight.quadratic"),spotLightData.quadratic);
        
        int fw,fh; glfwGetFramebufferSize(win,&fw,&fh);
        if(activeCamera < 0 || activeCamera > 3) activeCamera = 0;
        renderViewport(prog, cameras[activeCamera], 0, fw, fh);
        
        glfwSwapBuffers(win);
        glfwPollEvents();
    }
    
    glDeleteVertexArrays(1,&cubeVAO);glDeleteBuffers(1,&cubeVBO);
    glDeleteVertexArrays(1,&pyramidVAO);glDeleteBuffers(1,&pyramidVBO);
    glDeleteVertexArrays(1,&sphereVAO);glDeleteBuffers(1,&sphereVBO);
    glDeleteVertexArrays(1,&candleVAO);glDeleteBuffers(1,&candleVBO);
    glDeleteVertexArrays(1,&flameVAO);glDeleteBuffers(1,&flameVBO);
    glDeleteProgram(prog); glfwTerminate();
    return 0;
}