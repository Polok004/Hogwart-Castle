#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <ctime>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#define MAX_POINT_LIGHTS 32

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

struct Camera {
  glm::vec3 pos;
  glm::vec3 front;
  glm::vec3 up;
  float yaw;
  float pitch;
};

struct Candle {
  glm::vec3 position;
  float intensity;
  glm::vec3 color;
  bool enabled;
};

Camera cameras[4];
int activeCamera = 0;

float deltaTime = 0.0f, lastFrame = 0.0f;
float g_sceneTime = 0.0f;

int g_lightingModel = 0;
int g_textureBlendMode = 0;

int g_clockTowerFloorHighlight = 0;
bool g_clockTowerShowSpiral = true;
float cameraSpeed = 30.0f;
float fov = 75.0f;
bool g_telescopeView = false; 
float g_savedFov = 60.0f;     

bool g_bellRinging = false;
float g_clockSpeedMult = 1.0f;
bool g_gearsActive = true;
bool g_isDay = false;
bool g_dayCycleRunning = true;
float g_dayCycleTime = 0.25f; 
const float DAY_CYCLE_DURATION = 60.0f; 
glm::vec3 g_skyColor(0.45f, 0.70f, 1.00f);
glm::vec3 g_sunDirection(0.4f, -1.0f, 0.3f);
float g_sunAngle = 0.0f;
float g_sunElev = 0.0f;
glm::vec3 g_sunBaseCol(0.0f);

int g_houseBannerCycle = 0;
bool g_feastActive = false;
bool g_candlesBobbing = true;
bool g_fireplaceGlow = true;
bool g_fireplaceActive = false;   
bool g_libBookFloat = false;      
float g_libBookAngle = 0.0f;      
bool g_showTextures = true;
bool g_polygonMode = false; 

bool g_astro_domeRotating = true;     
bool g_astro_slitOpen = false;        
bool g_astro_lanterns = true;         
float g_astro_telesElevation = 35.0f; 
float g_astro_domeAngle = 0.0f;       

bool g_astro_autoScan = true;   
float g_astro_scanAngle = 0.0f; 

bool g_astro_pendulumActive = true;  
float g_astro_pendulumTime = 0.0f;   
bool g_astro_tellurionActive = true; 
float g_astro_tellurionTime = 0.0f;  
bool g_astro_anemometerOn = true;    
float g_astro_windAngle = 0.0f;     
bool g_astroModeActive = false;    

bool doorOpen = false;
bool windowOpen = false;
bool backDoorOpen = false;
float windowAngle = 0.0f;
const float WINDOW_OPEN_ANGLE = 100.0f;
float doorAngle = 0.0f;
float backDoorAngle = 0.0f;
const float DOOR_OPEN_ANGLE = -80.0f;
const float DOOR_CLOSE_ANGLE = 0.0f;
const float DOOR_SPEED = 60.0f;

bool g_stairMagicRevealed = false;
float g_stairMagicProgress = 0.0f;
bool g_stairMagicAnimating = false;
const float MAGIC_STAIR_SPEED = 0.25f; 
bool g_headmasterDoorOpen = false;
float g_headmasterDoorAngle = 0.0f;

bool g_roadOpen = false;
float g_roadProgress = 0.0f; 
bool g_roadAnimating = false;
const float ROAD_ANIM_SPEED = 0.40f; 

bool g_secretRoomOpen = false;
bool g_secretRoomAnimating = false;
float g_secretRoomProgress = 0.0f;     
const float SECRET_ROOM_SPEED = 0.50f; 

float g_chamberSinkAngle = 0.0f;   
float g_chamberStatueMouth = 0.0f; 
bool g_chamberStatueMouthOpen = false;
float g_chamberBasiliskSwayT = 0.0f; 
float g_chamberSpiderEscapeT = 0.0f; 
bool g_chamberRoosterCrow = false;   
float g_chamberRoosterCrowT = 0.0f;  

const float FENCE_RADIUS = 340.0f;   
const float FENCE_PILLAR_R = 9.0f;  
const float FENCE_PILLAR_H = 135.0f; 
const float FENCE_PILLAR_Y = -67.5f; 
const float FENCE_PILLAR_ARC =14.0f; 
const float FENCE_GATE_HW = 32.0f; 

const float LIFT_Z_START =
    FENCE_RADIUS + 12.0f;            
const float LIFT_Y_CLOSED = -120.0f; 
const float LIFT_Y_OPEN = -6.15f;    
const float LIFT_WIDTH = 22.0f;      
const float LIFT_DEPTH = 22.0f;

struct SortedSeat {
  glm::vec3 pos;
  int houseID;
};
bool g_sortingActive = false;
float g_sortingStartTime = 0.0f;
int g_sortingHouse = -1; 
glm::vec3 g_sortingChairPos(0.0f);
float g_sortingLightDim = 1.0f;
glm::vec3 g_sortingSpotColor(0.0f);
std::vector<SortedSeat> g_persistentFlags;
void startSortingCeremony();

const float HILL_A_Y = 16.0f; 
const float HILL_B_Y = 14.0f; 
const float HILL_C_Y =
    12.0f;
const float HILL_D_Y =
    13.0f; 
const float HILL_E_Y = 14.0f; 
const float HILL_F_Y = 14.0f; 

const float HALL_MIN_X = -30.0f;
const float HALL_MAX_X = 30.0f;
const float HALL_MIN_Y = HILL_A_Y;
const float HALL_MAX_Y = HILL_A_Y + 36.0f;
const float HALL_MIN_Z = 50.0f;
const float HALL_MAX_Z = 130.0f;

GLuint cubeVAO, cubeVBO;
GLuint pyramidVAO, pyramidVBO;
GLuint sphereVAO, sphereVBO;
GLuint candleVAO, candleVBO;
GLuint flameVAO, flameVBO;

bool directionalLightOn = true;
bool pointLightsOn = true;
bool spotLightOn = true;
bool ambientOn = true;
bool diffuseOn = true;
bool specularOn = true;

GLuint wallTex, roofTex, doorTex, windowTex, insideTex, floorTex, outsideTex,
    stairTex, stair2Tex, clockTex;
GLuint tableTex, chairTex, stageTex, doorPartTex, windowPartTex;

GLuint wingStoneDarkTex = 0, wingStoneLightTex = 0, wingStoneMidTex = 0;
GLuint cliffRockTex = 0, darkWaterTex = 0, forestBarkTex = 0, forestLeavesTex = 0, grassyHillTex = 0;
GLuint houseTex[4];
GLuint marbleFloorTex = 0, ancientWoodTex = 0, stainedGlassTex = 0;
GLuint slimyStoneTex = 0, snakeScalesTex = 0;
GLuint daySkyTex = 0, nightSkyTex = 0;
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
GLuint frustumConeVAO, frustumConeVBO;
int frustumConeVerticesCount = 0;
GLuint rectFrustumVAO, rectFrustumVBO;
int rectFrustumVerticesCount = 0;
GLuint doorCylVAO, doorCylVBO;
int doorCylVerticesCount = 0;

GLuint loadTexture(const char *path) {
  GLuint textureID;
  glGenTextures(1, &textureID);
  int width, height, nrComponents;
  unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
  if (data) {
    GLenum format = (nrComponents == 4) ? GL_RGBA : GL_RGB;

    if (nrComponents == 1)
      format = GL_RED;

    glBindTexture(GL_TEXTURE_2D, textureID);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
                 GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
  } else {
    std::cerr << "Texture failed to load at path: " << path << std::endl;
    std::cerr << "stbi_failure_reason: " << stbi_failure_reason() << "\n";
    if (data)
      stbi_image_free(data);
    glDeleteTextures(1, &textureID);
    return 0;
  }
  return textureID;
}

std::vector<Candle> candles = {
    {{-14.0f, 24.0f, 94.0f}, 1.2f, {0.8f, 0.4f, 0.15f}, true},
    {{14.0f, 24.0f, 94.0f}, 1.2f, {0.8f, 0.4f, 0.15f}, true},
    {{-14.0f, 24.0f, 110.0f}, 1.2f, {0.8f, 0.4f, 0.15f}, true},
    {{14.0f, 24.0f, 110.0f}, 1.2f, {0.8f, 0.4f, 0.15f}, true},
    {{-14.0f, 24.0f, 130.0f}, 1.2f, {0.8f, 0.4f, 0.15f}, true},
    {{14.0f, 24.0f, 130.0f}, 1.2f, {0.8f, 0.4f, 0.15f}, true},

    {{-6.0f, 18.0f, 193.0f}, 0.8f, {0.3f, 0.2f, 0.1f}, true},
    {{6.0f, 18.0f, 193.0f}, 0.8f, {0.3f, 0.2f, 0.1f}, true},
    {{206.0f, 15.0f, 150.0f}, 0.6f, {0.3f, 0.2f, 0.1f}, true},
    {{214.0f, 15.0f, 150.0f}, 0.6f, {0.3f, 0.2f, 0.1f}, true}};

struct SpotLightData {
  glm::vec3 position;
  glm::vec3 direction;
  glm::vec3 color;
  float cutOff;
  float outerCutOff;
  float constant, linear, quadratic;
  bool enabled;
} spotLightData = {glm::vec3(0.0f),
                   glm::vec3(0.0f),
                   glm::vec3(2.5f, 2.3f, 2.0f),
                   glm::cos(glm::radians(10.0f)),
                   glm::cos(glm::radians(30.0f)),
                   1.0f,
                   0.007f,
                   0.0005f,
                   false};

void printControls() {
  std::cout << "\n========== HOGWARTS CASTLE - GOTHIC EDITION ==========\n";
  std::cout << "WASD/QE: Move    Arrows: Rotate    -/=: Zoom\n";
  std::cout << "1/2/3: Sun/Candles/Wand (Lumos Spotlight)    5/6/7: Toggle "
               "Shading Components\n";
  std::cout << "V: Toggle ALL lights ON/OFF\n";
  std::cout << "L: Toggle Day/Night Mode\n";
  std::cout
      << "M: Toggle Mode -> [Colored-over-Texture] vs [Pure Real-Texture]\n";
  std::cout << "Z: Toggle All Textures ON/OFF\n";
  std::cout << "Hall ceiling fill lights use slots 6–7 (on by default; "
               "castleHallLights in code)\n";
  std::cout << "O: Front Door    B: Back Door    U: Windows\n";
  std::cout << "G: Great Hall    X: Reset all states & positions\n";
  std::cout << " F      Fireplace Glow                    H: *START* Sorting "
               "Hat Ceremony\n";
  std::cout
      << " Shift+H Toggle Candle Bobbing            J: Cycle House Banners\n";
  std::cout << " Y      Toggle Feast\n";
  std::cout << "\n--- TOWER NAVIGATION & INTERACTION ---\n";
  std::cout << " T      Teleport to Clock Tower\n";
  std::cout << " 4/8/9/0 Highlight Tower Storeys (1-4)    P: Clear Highlight\n";
  std::cout << " K      Toggle Interior Spiral Stair      N: Ring Tower Bell\n";
  std::cout << " R      *REVEAL* Magical Outdoor Stair    ENTER: Toggle Secret "
               "Floor\n";
  std::cout << " [ / ] Decrease/Increase Clock Speed\n";
  std::cout << " I      Toggle Clock Gears\n";
  std::cout << "-------------------------------------------------------\n";
  std::cout << "ESC: Exit\n";
  std::cout << "=======================================================\n";
}

static void printClockTowerFloorGuide(int level) {
  if (level == 0) {
    std::cout << "[Clock tower] Storey highlight off (all levels normal).\n";
    return;
  }
  static const char *titles[] = {
      "", "1 — Plinth & entry landing", "2 — Pendulum mechanism level",
      "3 — Clock drive & gear level", "4 — Bell chamber & crown"};
  static const char *bodies[] = {
      "",
      "Round stone plinth with south-facing timber doors and narrow slit "
      "windows. The exterior stair from the hall zone meets the landing; the "
      "interior spiral stair begins here around the open well.",
      "Master pendulum, rod, and bob: the swinging weight that visibly "
      "regulates the tower (display level for the going train).",
      "Heavy brass gear pairs, vertical drive shaft to the clock works, and "
      "the large curved clock faces mounted on the round shaft.",
      "Great bell and clapper, bell-chamber masonry, tall lancet openings, and "
      "the stone sphere below the spire."};
  if (level >= 1 && level <= 4) {
    std::cout << "\n--- " << titles[level] << " ---\n" << bodies[level] << "\n";
  }
}

void updateCameraVectors(Camera &cam) {
  glm::vec3 front;
  front.x = cos(glm::radians(cam.yaw)) * cos(glm::radians(cam.pitch));
  front.y = sin(glm::radians(cam.pitch));
  front.z = sin(glm::radians(cam.yaw)) * cos(glm::radians(cam.pitch));
  cam.front = glm::normalize(front);
}

static void greatHallWindowKeyCallback(GLFWwindow *, int key, int, int action,
                                       int) {

}

void processInput(GLFWwindow *window) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);

  float velocity = cameraSpeed * deltaTime;

  static std::array<bool, GLFW_KEY_LAST + 1> keyStates{};
  Camera &cam = cameras[activeCamera];

  if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS &&
      !keyStates[GLFW_KEY_TAB]) {
    g_astroModeActive = !g_astroModeActive;
    keyStates[GLFW_KEY_TAB] = true;
    std::cout << "[Astronomy] Manual Mode: "
              << (g_astroModeActive ? "ENABLED" : "DISABLED") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_RELEASE)
    keyStates[GLFW_KEY_TAB] = false;

  if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS && !keyStates[GLFW_KEY_J]) {
    if (g_astroModeActive) {
      g_astro_slitOpen = !g_astro_slitOpen;
      std::cout << "[Astronomy] Dome slit: "
                << (g_astro_slitOpen ? "OPEN — sky visible!" : "CLOSED") << "\n";
    } else {
      g_houseBannerCycle = (g_houseBannerCycle + 1) % 5;
      const char *bannerModes[] = {"Mixed", "Gryffindor", "Slytherin",
                                   "Ravenclaw", "Hufflepuff"};
      std::cout << "House Banners: " << bannerModes[g_houseBannerCycle] << "\n";
    }
    keyStates[GLFW_KEY_J] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_J) == GLFW_RELEASE)
    keyStates[GLFW_KEY_J] = false;

  if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && !keyStates[GLFW_KEY_P]) {
    if (g_astroModeActive) {

      g_telescopeView = !g_telescopeView;
      if (g_telescopeView) {
        g_savedFov = fov;
        fov = 4.0f;
      } else {
        fov = g_savedFov;
      }
      std::cout << "[Telescope] Eyepiece view: "
                << (g_telescopeView ? "ON (4 deg FOV)" : "OFF") << "\n";
    } else {

      g_clockTowerFloorHighlight = 0;
      printClockTowerFloorGuide(0);
    }
    keyStates[GLFW_KEY_P] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_P) == GLFW_RELEASE)
    keyStates[GLFW_KEY_P] = false;

  if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS &&
      !keyStates[GLFW_KEY_ENTER]) {
    g_secretRoomOpen = !g_secretRoomOpen;
    g_secretRoomAnimating = true;
    keyStates[GLFW_KEY_ENTER] = true;
    std::cout << "[Headmaster] Secret Floor: "
              << (g_secretRoomOpen ? "REVEALING" : "CONCEALING") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_RELEASE)
    keyStates[GLFW_KEY_ENTER] = false;

  if (g_astroModeActive) {

    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS &&
        !keyStates[GLFW_KEY_H]) {
      g_astro_domeRotating = !g_astro_domeRotating;
      keyStates[GLFW_KEY_H] = true;
      std::cout << "[Astronomy] Dome rotation: "
                << (g_astro_domeRotating ? "ON" : "OFF") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE)
      keyStates[GLFW_KEY_H] = false;

    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS &&
        !keyStates[GLFW_KEY_V]) {
      g_astro_lanterns = !g_astro_lanterns;
      keyStates[GLFW_KEY_V] = true;
      std::cout << "[Astronomy] Lanterns: " << (g_astro_lanterns ? "ON" : "OFF")
                << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_RELEASE)
      keyStates[GLFW_KEY_V] = false;

    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS &&
        !keyStates[GLFW_KEY_L]) {
      g_astro_pendulumActive = !g_astro_pendulumActive;
      keyStates[GLFW_KEY_L] = true;
      std::cout << "[Astronomy] Pendulum: "
                << (g_astro_pendulumActive ? "SWINGING" : "HALTED") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_RELEASE)
      keyStates[GLFW_KEY_L] = false;

    if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS &&
        !keyStates[GLFW_KEY_M]) {
      g_astro_tellurionActive = !g_astro_tellurionActive;
      keyStates[GLFW_KEY_M] = true;
      std::cout << "[Astronomy] Tellurion: "
                << (g_astro_tellurionActive ? "ACTIVE" : "STOPPED") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_M) == GLFW_RELEASE)
      keyStates[GLFW_KEY_M] = false;

    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS &&
        !keyStates[GLFW_KEY_T]) {
      g_astro_anemometerOn = !g_astro_anemometerOn;
      keyStates[GLFW_KEY_T] = true;
      std::cout << "[Astronomy] Anemometer: "
                << (g_astro_anemometerOn ? "SPINNING" : "STOPPED") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_RELEASE)
      keyStates[GLFW_KEY_T] = false;

    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS &&
        !keyStates[GLFW_KEY_O]) {
      g_astro_autoScan = !g_astro_autoScan;
      keyStates[GLFW_KEY_O] = true;
      std::cout << "[Astronomy] Telescope Auto-Scan: "
                << (g_astro_autoScan ? "ACTIVE" : "INACTIVE") << "\n";
    }
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_RELEASE)
      keyStates[GLFW_KEY_O] = false;
  }

  if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && !keyStates[GLFW_KEY_1]) {
    directionalLightOn = !directionalLightOn;
    keyStates[GLFW_KEY_1] = true;
    std::cout << "Sun: " << (directionalLightOn ? "ON" : "OFF") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_1) == GLFW_RELEASE)
    keyStates[GLFW_KEY_1] = false;

  if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && !keyStates[GLFW_KEY_2]) {
    pointLightsOn = !pointLightsOn;
    keyStates[GLFW_KEY_2] = true;
    std::cout << "Candle Lights: " << (pointLightsOn ? "ON" : "OFF") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_2) == GLFW_RELEASE)
    keyStates[GLFW_KEY_2] = false;

  if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && !keyStates[GLFW_KEY_3]) {
    spotLightOn = !spotLightOn;
    keyStates[GLFW_KEY_3] = true;
    std::cout << "Wand: " << (spotLightOn ? "ON" : "OFF") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_3) == GLFW_RELEASE)
    keyStates[GLFW_KEY_3] = false;

  if (!g_astroModeActive && glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS && !keyStates[GLFW_KEY_V]) {
    bool anyOn = directionalLightOn || pointLightsOn || spotLightOn;
    directionalLightOn = !anyOn;
    pointLightsOn = !anyOn;
    spotLightOn = !anyOn;
    keyStates[GLFW_KEY_V] = true;
    std::cout << "All Lights: " << (anyOn ? "OFF" : "ON") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_V) == GLFW_RELEASE)
    keyStates[GLFW_KEY_V] = false;

  if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS && !keyStates[GLFW_KEY_5]) {
    ambientOn = !ambientOn;
    keyStates[GLFW_KEY_5] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_5) == GLFW_RELEASE)
    keyStates[GLFW_KEY_5] = false;

  if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS && !keyStates[GLFW_KEY_6]) {
    diffuseOn = !diffuseOn;
    keyStates[GLFW_KEY_6] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_6) == GLFW_RELEASE)
    keyStates[GLFW_KEY_6] = false;

  if (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS && !keyStates[GLFW_KEY_7]) {
    specularOn = !specularOn;
    keyStates[GLFW_KEY_7] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_7) == GLFW_RELEASE)
    keyStates[GLFW_KEY_7] = false;

  if (!g_astroModeActive && glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS && !keyStates[GLFW_KEY_M]) {
    g_textureBlendMode = 1 - g_textureBlendMode;
    keyStates[GLFW_KEY_M] = true;
    std::cout << "Texture Mode: "
              << (g_textureBlendMode == 0 ? "COLORED OVER TEXTURE"
                                          : "PURE REAL TEXTURE")
              << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_M) == GLFW_RELEASE)
    keyStates[GLFW_KEY_M] = false;

  if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS && !keyStates[GLFW_KEY_Z]) {
    g_polygonMode = !g_polygonMode;
    keyStates[GLFW_KEY_Z] = true;
    glPolygonMode(GL_FRONT_AND_BACK, g_polygonMode ? GL_LINE : GL_FILL);
    std::cout << "Polygon Mode (Wireframe): " << (g_polygonMode ? "ON" : "OFF") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_RELEASE) {
    keyStates[GLFW_KEY_Z] = false;
  }

  if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS && !keyStates[GLFW_KEY_C]) {
    if (candles.size() < MAX_POINT_LIGHTS) {
      candles.push_back({cam.pos+3.0f, 1.2f, {2.0f, 0.6f, 1.3f}, true});
      std::cout << "Candle placed! Total: " << candles.size() << "\n";
    } else {
      std::cout << "Max candles reached (" << MAX_POINT_LIGHTS << ")\n";
    }
    keyStates[GLFW_KEY_C] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_C) == GLFW_RELEASE)
    keyStates[GLFW_KEY_C] = false;

  if (!g_astroModeActive && glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS && !keyStates[GLFW_KEY_O]) {
    doorOpen = !doorOpen;
    keyStates[GLFW_KEY_O] = true;
    std::cout << "Front Door: " << (doorOpen ? "OPENING" : "CLOSING") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_O) == GLFW_RELEASE)
    keyStates[GLFW_KEY_O] = false;

  if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS && !keyStates[GLFW_KEY_B]) {
    backDoorOpen = !backDoorOpen;
    keyStates[GLFW_KEY_B] = true;
    std::cout << "Back Door: " << (backDoorOpen ? "OPENING" : "CLOSING")
              << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_B) == GLFW_RELEASE)
    keyStates[GLFW_KEY_B] = false;

  if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS && !keyStates[GLFW_KEY_U]) {
    windowOpen = !windowOpen;
    keyStates[GLFW_KEY_U] = true;
    std::cout << "Castle Windows: " << (windowOpen ? "OPENING" : "CLOSING") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_U) == GLFW_RELEASE)
    keyStates[GLFW_KEY_U] = false;

  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS &&
      !keyStates[GLFW_KEY_SPACE]) {
    g_roadOpen = !g_roadOpen;
    g_roadAnimating = true;
    keyStates[GLFW_KEY_SPACE] = true;
    std::cout << "[Castle Gate] Road: "
              << (g_roadOpen ? "OPENING — fog lifts on path!" : "CLOSING")
              << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_RELEASE)
    keyStates[GLFW_KEY_SPACE] = false;

  if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS && fov < 90.0f)
    fov += 2.0f * deltaTime;
  if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS && fov > 15.0f)
    fov -= 2.0f * deltaTime;

  if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !keyStates[GLFW_KEY_F]) {
    g_fireplaceActive = !g_fireplaceActive;
    keyStates[GLFW_KEY_F] = true;
    std::cout << "[Headmaster] Fireplace: " << (g_fireplaceActive ? "LIT" : "OUT") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE)
    keyStates[GLFW_KEY_F] = false;

  if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS && !keyStates[GLFW_KEY_I]) {
    g_libBookFloat = !g_libBookFloat;
    keyStates[GLFW_KEY_I] = true;
    std::cout << "[Library] Floating Book: " << (g_libBookFloat ? "SUMMONED" : "RETURNED") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_I) == GLFW_RELEASE)
    keyStates[GLFW_KEY_I] = false;

  if (!g_astroModeActive && glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !keyStates[GLFW_KEY_H]) {
    if (glfwGetKey(window, GLFW_MOD_SHIFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS) {

      g_candlesBobbing = !g_candlesBobbing;
      std::cout << "Candle Bobbing: " << (g_candlesBobbing ? "ON" : "OFF")
                << "\n";
    } else {

      if (!g_sortingActive) {
        startSortingCeremony();
      }
    }
    keyStates[GLFW_KEY_H] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_H) == GLFW_RELEASE)
    keyStates[GLFW_KEY_H] = false;

  if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS && !keyStates[GLFW_KEY_X]) {
    cameras[0] = {
        {330, 60, 420}, {-0.55f, -0.08f, -0.83f}, {0, 1, 0}, -140, -7};
    cameras[1] = {{0, 480, 90}, {0, -1, 0}, {0, 0, -1}, -90, -89.9f};
    cameras[2] = {{0, 60, 420}, {0, 0, -1}, {0, 1, 0}, -90, 0};
    cameras[3] = {{0, HILL_A_Y + 16.0f, 127.5f}, {0, 0, 1}, {0, 1, 0}, 90, -3};
    candles = {{{-21.0f, 24.0f, 81.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
               {{21.0f, 24.0f, 81.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
               {{-21.0f, 24.0f, 105.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
               {{21.0f, 24.0f, 105.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
               {{-21.0f, 24.0f, 135.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
               {{21.0f, 24.0f, 135.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},

               {{-6.0f, 18.0f, 193.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
               {{6.0f, 18.0f, 193.0f}, 1.2f, {1.0f, 0.6f, 0.25f}, true},
               {{246.0f, 15.0f, -67.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true},
               {{254.0f, 15.0f, -67.0f}, 0.8f, {1.0f, 0.6f, 0.25f}, true}};
    doorOpen = false;
    doorAngle = 0.0f;
    backDoorOpen = false;
    backDoorAngle = 0.0f;
    windowOpen = false;
    windowAngle = 0.0f;
    g_clockTowerFloorHighlight = 0;
    g_clockTowerShowSpiral = true;
    g_bellRinging = false;
    g_clockSpeedMult = 1.0f;
    g_gearsActive = true;
    g_houseBannerCycle = 0;
    g_feastActive = false;
    g_candlesBobbing = true;
    g_fireplaceGlow = true;
    g_showTextures = true;
    g_stairMagicRevealed = false;
    g_stairMagicProgress = 0.0f;
    g_stairMagicAnimating = false;
    g_stairMagicRevealed = false;
    g_stairMagicProgress = 0.0f;
    g_stairMagicAnimating = false;
    g_sortingActive = false;
    g_sortingLightDim = 1.0f;
    g_persistentFlags.clear();
    g_isDay = false;
    g_roadOpen = false;
    g_roadProgress = 0.0f;
    g_roadAnimating = false;
    keyStates[GLFW_KEY_X] = true;
    std::cout << "Reset complete\n";
  }
  if (glfwGetKey(window, GLFW_KEY_X) == GLFW_RELEASE)
    keyStates[GLFW_KEY_X] = false;

  if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS && !keyStates[GLFW_KEY_Y]) {
    g_feastActive = !g_feastActive;
    keyStates[GLFW_KEY_Y] = true;
    std::cout << "Great Hall Feast: "
              << (g_feastActive ? "PREPARED" : "CLEARED") << "\n";
  }
  if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_RELEASE)
    keyStates[GLFW_KEY_Y] = false;

  if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !keyStates[GLFW_KEY_G]) {
    cam.pos = glm::vec3(0.0f, HILL_A_Y + 14.0f, 105.0f);
    cam.yaw = 90.0f;
    cam.pitch = -3.0f;
    updateCameraVectors(cam);
    keyStates[GLFW_KEY_G] = true;
    std::cout << ">> Great Hall\n";
  }
  if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE)
    keyStates[GLFW_KEY_G] = false;

  if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !keyStates[GLFW_KEY_R]) {
    if (!g_stairMagicRevealed && !g_stairMagicAnimating) {
      g_stairMagicAnimating = true;
      std::cout << "✨ Magic Incantation: Generating Outdoor Stair! ✨\n";
    }
    keyStates[GLFW_KEY_R] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE)
    keyStates[GLFW_KEY_R] = false;

  if (!g_astroModeActive && glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS && !keyStates[GLFW_KEY_T]) {
    cam.pos = {0.0f, HILL_B_Y + 38.0f, -40.0f};
    cam.yaw = 0.0f;
    cam.pitch = -15.0f;
    updateCameraVectors(cam);
    keyStates[GLFW_KEY_T] = true;
    std::cout << ">> [T] Grand Staircase / Clock Tower\n";
  }
  if (glfwGetKey(window, GLFW_KEY_T) == GLFW_RELEASE)
    keyStates[GLFW_KEY_T] = false;

  if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS && !keyStates[GLFW_KEY_4]) {
    g_clockTowerFloorHighlight = 1;
    printClockTowerFloorGuide(1);
    keyStates[GLFW_KEY_4] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_4) == GLFW_RELEASE)
    keyStates[GLFW_KEY_4] = false;
  if (glfwGetKey(window, GLFW_KEY_8) == GLFW_PRESS && !keyStates[GLFW_KEY_8]) {
    g_clockTowerFloorHighlight = 2;
    printClockTowerFloorGuide(2);
    keyStates[GLFW_KEY_8] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_8) == GLFW_RELEASE)
    keyStates[GLFW_KEY_8] = false;
  if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS && !keyStates[GLFW_KEY_9]) {
    g_clockTowerFloorHighlight = 3;
    printClockTowerFloorGuide(3);
    keyStates[GLFW_KEY_9] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_9) == GLFW_RELEASE)
    keyStates[GLFW_KEY_9] = false;
  if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS && !keyStates[GLFW_KEY_0]) {
    g_clockTowerFloorHighlight = 4;
    printClockTowerFloorGuide(4);
    keyStates[GLFW_KEY_0] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_0) == GLFW_RELEASE)
    keyStates[GLFW_KEY_0] = false;

  if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS && !keyStates[GLFW_KEY_K]) {
    g_clockTowerShowSpiral = !g_clockTowerShowSpiral;
    std::cout << "[Clock tower] Interior spiral stair: "
              << (g_clockTowerShowSpiral ? "ON" : "OFF") << "\n";
    keyStates[GLFW_KEY_K] = true;
  }
  if (glfwGetKey(window, GLFW_KEY_K) == GLFW_RELEASE)
    keyStates[GLFW_KEY_K] = false;

 if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && !keyStates[GLFW_KEY_N]) {
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS) {

        if (g_dayCycleTime > 0.0f && g_dayCycleTime < 0.5f) {
            g_dayCycleTime = 0.75f;
        } else {
            g_dayCycleTime = 0.25f;
        }

        std::cout << "[Environment] Time skipped.\n";
    } else {
        g_dayCycleRunning = !g_dayCycleRunning;
        std::cout << "[Environment] Cycle toggled.\n";
    }

    keyStates[GLFW_KEY_N] = true;
}

if (glfwGetKey(window, GLFW_KEY_N) == GLFW_RELEASE)
    keyStates[GLFW_KEY_N] = false;

  if (glfwGetKey(window, GLFW_KEY_COMMA) == GLFW_PRESS) {
    g_astro_telesElevation =
        std::max(5.0f, g_astro_telesElevation - 20.0f * deltaTime);
  }
  if (glfwGetKey(window, GLFW_KEY_PERIOD) == GLFW_PRESS) {
    g_astro_telesElevation =
        std::min(85.0f, g_astro_telesElevation + 20.0f * deltaTime);
  }

#if 0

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

  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    cam.pos += cam.front * velocity;
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    cam.pos -= cam.front * velocity;
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    cam.pos -= glm::normalize(glm::cross(cam.front, cam.up)) * velocity;
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    cam.pos += glm::normalize(glm::cross(cam.front, cam.up)) * velocity;
  if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
    cam.pos.y += velocity;
  if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
    cam.pos.y -= velocity;
  if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    cam.yaw -= 60.0f * deltaTime;
  if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    cam.yaw += 60.0f * deltaTime;
  if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    cam.pitch += 60.0f * deltaTime;
  if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    cam.pitch -= 60.0f * deltaTime;

  cam.pitch = glm::clamp(cam.pitch, -89.0f, 89.0f);
  updateCameraVectors(cam);
}

static std::string loadShaderFile(const char *path) {
  std::ifstream f(path);
  if (!f.is_open()) {
    std::cerr << "[Shader] Cannot open: " << path << "\n";
    return "";
  }
  std::string src((std::istreambuf_iterator<char>(f)),
                   std::istreambuf_iterator<char>());
  return src;
}

GLuint compileShader(GLenum type, const char *source) {
  GLuint shader = glCreateShader(type);
  glShaderSource(shader, 1, &source, NULL);
  glCompileShader(shader);
  GLint success;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (!success) {
    char infoLog[1024];
    glGetShaderInfoLog(shader, 1024, NULL, infoLog);
    std::cerr << "Shader compile error (" << (type == GL_VERTEX_SHADER ? "vert" : "frag") << "): " << infoLog << "\n";
  }
  return shader;
}

GLuint createShaderProgram() {

  std::string vertSrc = loadShaderFile("vertex.glsl");
  std::string fragSrc = loadShaderFile("fragment.glsl");
  if (vertSrc.empty() || fragSrc.empty()) {
    std::cerr << "[Shader] Failed to load shader files — aborting.\n";
    return 0;
  }
  const char *vSrc = vertSrc.c_str();
  const char *fSrc = fragSrc.c_str();
  GLuint vs = compileShader(GL_VERTEX_SHADER,   vSrc);
  GLuint fs = compileShader(GL_FRAGMENT_SHADER, fSrc);
  GLuint prog = glCreateProgram();
  glAttachShader(prog, vs);
  glAttachShader(prog, fs);
  glLinkProgram(prog);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint ok = 0;
  glGetProgramiv(prog, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[2048];
    glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
    std::cerr << "Program link failed:\n" << log << "\n";
    glDeleteProgram(prog);
    return 0;
  }
  std::cout << "[Shader] Loaded vertex.glsl + fragment.glsl successfully.\n";
  return prog;
}

glm::mat4 customPerspective(float fovDeg, float aspect, float near, float far) {
  float t = tan(glm::radians(fovDeg) * 0.5f);
  glm::mat4 p(0);
  p[0][0] = 1.0f / (aspect * t);
  p[1][1] = 1.0f / t;
  p[2][2] = -(far + near) / (far - near);
  p[2][3] = -1.0f;
  p[3][2] = -2.0f * far * near / (far - near);
  return p;
}

void setupCube() {
  float v[] = {
      -0.5f, -0.5f, -0.5f, 0,  0,     -1,    0,     0,  0.5f,  -0.5f, -0.5f, 0,
      0,     -1,    1,     0,  0.5f,  0.5f,  -0.5f, 0,  0,     -1,    1,     1,
      0.5f,  0.5f,  -0.5f, 0,  0,     -1,    1,     1,  -0.5f, 0.5f,  -0.5f, 0,
      0,     -1,    0,     1,  -0.5f, -0.5f, -0.5f, 0,  0,     -1,    0,     0,
      -0.5f, -0.5f, 0.5f,  0,  0,     1,     0,     0,  0.5f,  -0.5f, 0.5f,  0,
      0,     1,     1,     0,  0.5f,  0.5f,  0.5f,  0,  0,     1,     1,     1,
      0.5f,  0.5f,  0.5f,  0,  0,     1,     1,     1,  -0.5f, 0.5f,  0.5f,  0,
      0,     1,     0,     1,  -0.5f, -0.5f, 0.5f,  0,  0,     1,     0,     0,
      -0.5f, 0.5f,  0.5f,  -1, 0,     0,     1,     1,  -0.5f, 0.5f,  -0.5f, -1,
      0,     0,     0,     1,  -0.5f, -0.5f, -0.5f, -1, 0,     0,     0,     0,
      -0.5f, -0.5f, -0.5f, -1, 0,     0,     0,     0,  -0.5f, -0.5f, 0.5f,  -1,
      0,     0,     1,     0,  -0.5f, 0.5f,  0.5f,  -1, 0,     0,     1,     1,
      0.5f,  0.5f,  0.5f,  1,  0,     0,     0,     1,  0.5f,  0.5f,  -0.5f, 1,
      0,     0,     1,     1,  0.5f,  -0.5f, -0.5f, 1,  0,     0,     1,     0,
      0.5f,  -0.5f, -0.5f, 1,  0,     0,     1,     0,  0.5f,  -0.5f, 0.5f,  1,
      0,     0,     0,     0,  0.5f,  0.5f,  0.5f,  1,  0,     0,     0,     1,
      -0.5f, -0.5f, -0.5f, 0,  -1,    0,     0,     0,  0.5f,  -0.5f, -0.5f, 0,
      -1,    0,     1,     0,  0.5f,  -0.5f, 0.5f,  0,  -1,    0,     1,     1,
      0.5f,  -0.5f, 0.5f,  0,  -1,    0,     1,     1,  -0.5f, -0.5f, 0.5f,  0,
      -1,    0,     0,     1,  -0.5f, -0.5f, -0.5f, 0,  -1,    0,     0,     0,
      -0.5f, 0.5f,  -0.5f, 0,  1,     0,     0,     1,  0.5f,  0.5f,  -0.5f, 0,
      1,     0,     1,     1,  0.5f,  0.5f,  0.5f,  0,  1,     0,     1,     0,
      0.5f,  0.5f,  0.5f,  0,  1,     0,     1,     0,  -0.5f, 0.5f,  0.5f,  0,
      1,     0,     0,     0,  -0.5f, 0.5f,  -0.5f, 0,  1,     0,     0,     1};
  glGenVertexArrays(1, &cubeVAO);
  glGenBuffers(1, &cubeVBO);
  glBindVertexArray(cubeVAO);
  glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupPyramid() {
  float v[] = {
      0,   1,   0,   0, 0.8,  -0.6, 0.5,  1,    -0.5, 0, -0.5, 0,   0.8, -0.6,
      0,   0,   0.5, 0, -0.5, 0,    0.8,  -0.6, 1,    0, 0,    1,   0,   0.6,
      0.8, 0,   0.5, 1, 0.5,  0,    -0.5, 0.6,  0.8,  0, 0,    0,   0.5, 0,
      0.5, 0.6, 0.8, 0, 1,    0,    0,    1,    0,    0, 0.8,  0.6, 0.5, 1,
      0.5, 0,   0.5, 0, 0.8,  0.6,  0,    0,    -0.5, 0, 0.5,  0,   0.8, 0.6,
      1,   0,   0,   1, 0,    -0.6, 0.8,  0,    0.5,  1, -0.5, 0,   0.5, -0.6,
      0.8, 0,   0,   0, -0.5, 0,    -0.5, -0.6, 0.8,  0, 1,    0};
  glGenVertexArrays(1, &pyramidVAO);
  glGenBuffers(1, &pyramidVBO);
  glBindVertexArray(pyramidVAO);
  glBindBuffer(GL_ARRAY_BUFFER, pyramidVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupSphere(int slices = 20, int stacks = 20) {
  std::vector<float> verts;
  for (int i = 0; i < stacks; i++) {
    float V1 = i / (float)stacks, phi1 = V1 * glm::pi<float>();
    float V2 = (i + 1) / (float)stacks, phi2 = V2 * glm::pi<float>();
    for (int j = 0; j <= slices; j++) {
      float U = j / (float)slices, theta = U * 2.0f * glm::pi<float>();
      float X1 = cos(theta) * sin(phi1), Y1 = cos(phi1),
            Z1 = sin(theta) * sin(phi1);
      verts.insert(verts.end(), {X1, Y1, Z1, X1, Y1, Z1, U, V1});
      float X2 = cos(theta) * sin(phi2), Y2 = cos(phi2),
            Z2 = sin(theta) * sin(phi2);
      verts.insert(verts.end(), {X2, Y2, Z2, X2, Y2, Z2, U, V2});
    }
  }
  glGenVertexArrays(1, &sphereVAO);
  glGenBuffers(1, &sphereVBO);
  glBindVertexArray(sphereVAO);
  glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupCandle() {
  float v[] = {
      -0.08f, 0,    -0.08f, -1,   0,      0,    0,      0,    -0.08f, 0.4f,
      -0.08f, -1,   0,      0,    0,      1,    -0.08f, 0.4f, 0.08f,  -1,
      0,      0,    1,      1,    -0.08f, 0.4f, 0.08f,  -1,   0,      0,
      1,      1,    -0.08f, 0,    0.08f,  -1,   0,      0,    1,      0,
      -0.08f, 0,    -0.08f, -1,   0,      0,    0,      0,    0.08f,  0,
      -0.08f, 1,    0,      0,    0,      0,    0.08f,  0.4f, -0.08f, 1,
      0,      0,    0,      1,    0.08f,  0.4f, 0.08f,  1,    0,      0,
      1,      1,    0.08f,  0.4f, 0.08f,  1,    0,      0,    1,      1,
      0.08f,  0,    0.08f,  1,    0,      0,    1,      0,    0.08f,  0,
      -0.08f, 1,    0,      0,    0,      0,    -0.08f, 0,    -0.08f, 0,
      0,      -1,   0,      0,    0.08f,  0,    -0.08f, 0,    0,      -1,
      1,      0,    0.08f,  0.4f, -0.08f, 0,    0,      -1,   1,      1,
      0.08f,  0.4f, -0.08f, 0,    0,      -1,   1,      1,    -0.08f, 0.4f,
      -0.08f, 0,    0,      -1,   0,      1,    -0.08f, 0,    -0.08f, 0,
      0,      -1,   0,      0,    -0.08f, 0,    0.08f,  0,    0,      1,
      0,      0,    0.08f,  0,    0.08f,  0,    0,      1,    1,      0,
      0.08f,  0.4f, 0.08f,  0,    0,      1,    1,      1,    0.08f,  0.4f,
      0.08f,  0,    0,      1,    1,      1,    -0.08f, 0.4f, 0.08f,  0,
      0,      1,    0,      1,    -0.08f, 0,    0.08f,  0,    0,      1,
      0,      0};
  glGenVertexArrays(1, &candleVAO);
  glGenBuffers(1, &candleVBO);
  glBindVertexArray(candleVAO);
  glBindBuffer(GL_ARRAY_BUFFER, candleVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupCylinder(int slices = 360) {
  std::vector<float> verts;
  for (int i = 0; i < slices; i++) {
    float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
    float u2 = (float)(i + 1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
    float x1 = cos(theta1), z1 = sin(theta1);
    float x2 = cos(theta2), z2 = sin(theta2);

    verts.insert(verts.end(), {x1, 0, z1, x1, 0, z1, u1, 0.0f});
    verts.insert(verts.end(), {x2, 0, z2, x2, 0, z2, u2, 0.0f});
    verts.insert(verts.end(), {x2, 1, z2, x2, 0, z2, u2, 1.0f});

    verts.insert(verts.end(), {x1, 0, z1, x1, 0, z1, u1, 0.0f});
    verts.insert(verts.end(), {x2, 1, z2, x2, 0, z2, u2, 1.0f});
    verts.insert(verts.end(), {x1, 1, z1, x1, 0, z1, u1, 1.0f});
  }
  cylinderVerticesCount = verts.size() / 8;
  glGenVertexArrays(1, &cylinderVAO);
  glGenBuffers(1, &cylinderVBO);
  glBindVertexArray(cylinderVAO);
  glBindBuffer(GL_ARRAY_BUFFER, cylinderVBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupDoorCylinder(int slices = 36) {
  std::vector<float> verts;
  for (int i = 0; i < slices; i++) {
    int front = slices / 4;
    if (i == front || i == front - 1)
      continue;

    float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
    float u2 = (float)(i + 1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
    float x1 = cos(theta1), z1 = sin(theta1);
    float x2 = cos(theta2), z2 = sin(theta2);

    verts.insert(verts.end(), {x1, 0, z1, x1, 0, z1, u1, 0.0f});
    verts.insert(verts.end(), {x2, 0, z2, x2, 0, z2, u2, 0.0f});
    verts.insert(verts.end(), {x2, 1, z2, x2, 0, z2, u2, 1.0f});

    verts.insert(verts.end(), {x1, 0, z1, x1, 0, z1, u1, 0.0f});
    verts.insert(verts.end(), {x2, 1, z2, x2, 0, z2, u2, 1.0f});
    verts.insert(verts.end(), {x1, 1, z1, x1, 0, z1, u1, 1.0f});
  }
  doorCylVerticesCount = verts.size() / 8;
  glGenVertexArrays(1, &doorCylVAO);
  glGenBuffers(1, &doorCylVBO);
  glBindVertexArray(doorCylVAO);
  glBindBuffer(GL_ARRAY_BUFFER, doorCylVBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupCone(int slices = 20) {
  std::vector<float> verts;
  for (int i = 0; i < slices; i++) {
    float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
    float u2 = (float)(i + 1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
    float x1 = cos(theta1), z1 = sin(theta1);
    float x2 = cos(theta2), z2 = sin(theta2);

    verts.insert(verts.end(), {x1, 0, z1, x1, 0.5f, z1, u1, 0.0f});
    verts.insert(verts.end(), {x2, 0, z2, x2, 0.5f, z2, u2, 0.0f});
    verts.insert(verts.end(), {0, 1, 0, 0, 1, 0, (u1 + u2) * 0.5f, 1.0f});
  }
  coneVerticesCount = verts.size() / 8;
  glGenVertexArrays(1, &coneVAO);
  glGenBuffers(1, &coneVBO);
  glBindVertexArray(coneVAO);
  glBindBuffer(GL_ARRAY_BUFFER, coneVBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupFrustumCone(int slices = 36) {
  std::vector<float> verts;
  float botRadius = 2.6f;
  for (int i = 0; i < slices; i++) {
    float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
    float u2 = (float)(i + 1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
    float x1 = cos(theta1), z1 = sin(theta1);
    float x2 = cos(theta2), z2 = sin(theta2);

    glm::vec3 n1 = glm::normalize(glm::vec3(x1, (botRadius - 1.0f) / 1.0f, z1));
    glm::vec3 n2 = glm::normalize(glm::vec3(x2, (botRadius - 1.0f) / 1.0f, z2));

    verts.insert(verts.end(), {x1 * botRadius, 0, z1 * botRadius, n1.x, n1.y,
                               n1.z, u1 * botRadius, 0.0f});
    verts.insert(verts.end(), {x2 * botRadius, 0, z2 * botRadius, n2.x, n2.y,
                               n2.z, u2 * botRadius, 0.0f});
    verts.insert(verts.end(),
                 {x2 * 1.0f, 1, z2 * 1.0f, n2.x, n2.y, n2.z, u2 * 1.0f, 1.0f});

    verts.insert(verts.end(), {x1 * botRadius, 0, z1 * botRadius, n1.x, n1.y,
                               n1.z, u1 * botRadius, 0.0f});
    verts.insert(verts.end(),
                 {x2 * 1.0f, 1, z2 * 1.0f, n2.x, n2.y, n2.z, u2 * 1.0f, 1.0f});
    verts.insert(verts.end(),
                 {x1 * 1.0f, 1, z1 * 1.0f, n1.x, n1.y, n1.z, u1 * 1.0f, 1.0f});
  }
  frustumConeVerticesCount = verts.size() / 8;
  glGenVertexArrays(1, &frustumConeVAO);
  glGenBuffers(1, &frustumConeVBO);
  glBindVertexArray(frustumConeVAO);
  glBindBuffer(GL_ARRAY_BUFFER, frustumConeVBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupRectFrustum() {
  std::vector<float> verts;
  float s =
      1.35f; 
  verts.insert(verts.end(), {-1 * s, 0, 1 * s, 0, 0, 1, 0, 0});
  verts.insert(verts.end(), {1 * s, 0, 1 * s, 0, 0, 1, 1, 0});
  verts.insert(verts.end(), {1, 1, 1, 0, 0, 1, 1, 1});
  verts.insert(verts.end(), {-1 * s, 0, 1 * s, 0, 0, 1, 0, 0});
  verts.insert(verts.end(), {1, 1, 1, 0, 0, 1, 1, 1});
  verts.insert(verts.end(), {-1, 1, 1, 0, 0, 1, 0, 1});

  verts.insert(verts.end(), {-1 * s, 0, -1 * s, 0, 0, -1, 0, 0});
  verts.insert(verts.end(), {1, 1, -1, 0, 0, -1, 1, 1});
  verts.insert(verts.end(), {1 * s, 0, -1 * s, 0, 0, -1, 1, 0});
  verts.insert(verts.end(), {-1 * s, 0, -1 * s, 0, 0, -1, 0, 0});
  verts.insert(verts.end(), {-1, 1, -1, 0, 0, -1, 0, 1});
  verts.insert(verts.end(), {1, 1, -1, 0, 0, -1, 1, 1});

  verts.insert(verts.end(), {-1 * s, 0, -1 * s, -1, 0, 0, 0, 0});
  verts.insert(verts.end(), {-1, 1, 1, -1, 0, 0, 1, 1});
  verts.insert(verts.end(), {-1, 1, -1, -1, 0, 0, 1, 0});
  verts.insert(verts.end(), {-1 * s, 0, -1 * s, -1, 0, 0, 0, 0});
  verts.insert(verts.end(), {-1 * s, 0, 1 * s, -1, 0, 0, 0, 1});
  verts.insert(verts.end(), {-1, 1, 1, -1, 0, 0, 1, 1});

  verts.insert(verts.end(), {1 * s, 0, -1 * s, 1, 0, 0, 0, 0});
  verts.insert(verts.end(), {1, 1, -1, 1, 0, 0, 1, 0});
  verts.insert(verts.end(), {1, 1, 1, 1, 0, 0, 1, 1});
  verts.insert(verts.end(), {1 * s, 0, -1 * s, 1, 0, 0, 0, 0});
  verts.insert(verts.end(), {1, 1, 1, 1, 0, 0, 1, 1});
  verts.insert(verts.end(), {1 * s, 0, 1 * s, 1, 0, 0, 0, 1});

  rectFrustumVerticesCount = verts.size() / 8;
  glGenVertexArrays(1, &rectFrustumVAO);
  glGenBuffers(1, &rectFrustumVBO);
  glBindVertexArray(rectFrustumVAO);
  glBindBuffer(GL_ARRAY_BUFFER, rectFrustumVBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupDisk(int slices = 36) {
  std::vector<float> verts;
  for (int i = 0; i < slices; i++) {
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
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

static void setupRingMesh(GLuint *vao, GLuint *vbo, int *vertCount, int slices,
                          float inner) {
  std::vector<float> verts;
  for (int i = 0; i < slices; i++) {
    float u1 = (float)i / slices, theta1 = u1 * 2.0f * glm::pi<float>();
    float u2 = (float)(i + 1) / slices, theta2 = u2 * 2.0f * glm::pi<float>();
    float x1i = cos(theta1) * inner, z1i = sin(theta1) * inner;
    float x2i = cos(theta2) * inner, z2i = sin(theta2) * inner;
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
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupRing(int slices = 36, float inner = 0.35f) {
  setupRingMesh(&ringVAO, &ringVBO, &ringVerticesCount, slices, inner);
}

void setupRingFloor(int slices = 36, float inner = 0.52f) {
  setupRingMesh(&ringFloorVAO, &ringFloorVBO, &ringFloorVerticesCount, slices,
                inner);
}

void setupFlame() {
  std::vector<float> verts;
  for (int i = 0; i < 15; i++) {
    float V1 = i / 15.0f, phi1 = V1 * glm::pi<float>();
    float V2 = (i + 1) / 15.0f, phi2 = V2 * glm::pi<float>();
    for (int j = 0; j <= 12; j++) {
      float U = j / 12.0f, theta = U * 2.0f * glm::pi<float>();
      float scale1 = sin(phi1 * 1.5f) * (1.0f - V1 * 0.3f);
      verts.insert(verts.end(),
                   {cos(theta) * scale1 * 0.15f, cos(phi1) * 0.3f + 0.1f,
                    sin(theta) * scale1 * 0.15f, 0, 1, 0, U, V1});
      float scale2 = sin(phi2 * 1.5f) * (1.0f - V2 * 0.3f);
      verts.insert(verts.end(),
                   {cos(theta) * scale2 * 0.15f, cos(phi2) * 0.3f + 0.1f,
                    sin(theta) * scale2 * 0.15f, 0, 1, 0, U, V2});
    }
  }
  glGenVertexArrays(1, &flameVAO);
  glGenBuffers(1, &flameVBO);
  glBindVertexArray(flameVAO);
  glBindBuffer(GL_ARRAY_BUFFER, flameVBO);
  glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(),
               GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setupQuad() {
  float v[] = {
      -0.5f, -0.5f, 0.0f, 0, 0, 1, 0, 0, 0.5f,  -0.5f, 0.0f, 0, 0, 1, 1, 0,
      0.5f,  0.5f,  0.0f, 0, 0, 1, 1, 1, 0.5f,  0.5f,  0.0f, 0, 0, 1, 1, 1,
      -0.5f, 0.5f,  0.0f, 0, 0, 1, 0, 1, -0.5f, -0.5f, 0.0f, 0, 0, 1, 0, 0,
  };
  glGenVertexArrays(1, &quadVAO);
  glGenBuffers(1, &quadVBO);
  glBindVertexArray(quadVAO);
  glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);
}

void setTexUniforms(GLuint s, GLuint tex, glm::vec2 uvSc,
                    glm::vec2 uvOff = glm::vec2(0.0f), int texAlphaCutout = 0) {
  glUniform1i(glGetUniformLocation(s, "useTexture"),
              (g_showTextures && tex > 0) ? 1 : 0);
  glUniform2fv(glGetUniformLocation(s, "uvScale"), 1, glm::value_ptr(uvSc));
  glUniform2fv(glGetUniformLocation(s, "uvOffset"), 1, glm::value_ptr(uvOff));
  glUniform1i(glGetUniformLocation(s, "texAlphaCutout"), texAlphaCutout);
  if (tex > 0) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(s, "tex0"), 0);
  }
}

void drawCube(GLuint s, glm::vec3 p, glm::vec3 sc, glm::vec3 c, bool em = false,
              GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f),
              glm::vec2 uvOff = glm::vec2(0.0f), int alphaCut = 0) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), sc);
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, alphaCut);
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);
}

void drawPyramid(GLuint s, glm::vec3 p, glm::vec3 sc, glm::vec3 c,
                 GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f),
                 glm::vec2 uvOff = glm::vec2(0.0f), int alphaCut = 0) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), sc);
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, alphaCut);
  glBindVertexArray(pyramidVAO);
  glDrawArrays(GL_TRIANGLES, 0, 12);
}

void drawQuad(GLuint s, glm::vec3 p, glm::vec3 sc, glm::vec3 c, bool em = false,
              GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f),
              glm::vec2 uvOff = glm::vec2(0.0f), int alphaCut = 0) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), sc);
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, alphaCut);
  glBindVertexArray(quadVAO);
  glDrawArrays(GL_TRIANGLES, 0, 6);
}

void drawHouseBanner(GLuint s, glm::vec3 center, float width, float height,
                     float rotYDeg, GLuint tex, glm::vec3 fallbackColor) {
  glm::mat4 m = glm::translate(glm::mat4(1.0f), center);
  m = glm::rotate(m, glm::radians(rotYDeg), glm::vec3(0, 1, 0));
  m = glm::scale(m, glm::vec3(width, height, 1.0f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(tex ? glm::vec3(1.0f) : fallbackColor));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, tex, glm::vec2(1.0f, 1.0f), glm::vec2(0.0f), 0);
  glBindVertexArray(quadVAO);
  glDrawArrays(GL_TRIANGLES, 0, 6);
}

void drawEllipsoid(GLuint s, glm::vec3 p, glm::vec3 sc, glm::vec3 c,
                   bool em = false, GLuint tex = 0,
                   glm::vec2 uvSc = glm::vec2(1.0f),
                   glm::vec2 uvOff = glm::vec2(0.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), sc);
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, 0);
  glBindVertexArray(sphereVAO);
  for (int i = 0; i < 20; i++)
    glDrawArrays(GL_TRIANGLE_STRIP, i * 42, 42);
}

void drawSphere(GLuint s, glm::vec3 p, float r, glm::vec3 c, bool em = false,
                GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f),
                glm::vec2 uvOff = glm::vec2(0.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, 0);
  glBindVertexArray(sphereVAO);
  for (int i = 0; i < 20; i++)
    glDrawArrays(GL_TRIANGLE_STRIP, i * 42, 42);
}

void drawCylinder(GLuint s, glm::vec3 p, float r, float h, glm::vec3 c,
                  bool em = false, GLuint tex = 0,
                  glm::vec2 uvSc = glm::vec2(1.0f),
                  glm::vec2 uvOff = glm::vec2(0.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r, h, r));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, 0);
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
}

static void drawCylinderGapped(GLuint s, glm::vec3 p, float r, float h, glm::vec3 c, bool em,
                               GLuint tex, glm::vec2 uvSc, const std::vector<float>& skipThetas, float skipAngW) {
  glm::mat4 bm = glm::translate(glm::mat4(1), p);
  bm = glm::scale(bm, glm::vec3(r, h, r));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(bm));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, glm::vec2(0), 0);
  glBindVertexArray(cylinderVAO);

  int totalSlices = cylinderVerticesCount / 6;
  if(totalSlices <= 0) return;

  for(int i = 0; i < totalSlices; i++) {
    float thetaMid = ((float)i + 0.5f) / totalSlices * 2.0f * glm::pi<float>();
    bool skip = false;
    for(float winT : skipThetas) {
       float diff = fmodf(thetaMid - winT + 3.0f * glm::pi<float>(), 2.0f * glm::pi<float>()) - glm::pi<float>();
       if(fabsf(diff) < skipAngW * 0.5f) { skip = true; break; }
    }
    if(!skip) {
       glDrawArrays(GL_TRIANGLES, i * 6, 6);
    }
  }
}

static void drawCylinderGappedRoom(GLuint s, glm::vec3 basePos, float R, float H, 
                            glm::vec3 c, GLuint tex, glm::vec2 uvSc,
                            const std::vector<float>& winAngs, float winW, float winBase, float winH) {
    drawCylinder(s, basePos, R, winBase, c, false, tex, uvSc * glm::vec2(1, winBase/H));
    float angW = winW / R; 
    drawCylinderGapped(s, basePos + glm::vec3(0, winBase, 0), R, winH, c, false, tex, 
                       uvSc * glm::vec2(1, winH/H), winAngs, angW);
    float topBase = winBase + winH;
    float topH = H - topBase;
    if (topH > 0.001f) {
        drawCylinder(s, basePos + glm::vec3(0, topBase, 0), R, topH, c, false, tex, uvSc * glm::vec2(1, topH/H));
    }
}

void drawDoorCylinder(GLuint s, glm::vec3 p, float r, float h, glm::vec3 c,
                      bool em = false, GLuint tex = 0,
                      glm::vec2 uvSc = glm::vec2(1.0f),
                      glm::vec2 uvOff = glm::vec2(0.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r, h, r));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, 0);
  glBindVertexArray(doorCylVAO);
  glDrawArrays(GL_TRIANGLES, 0, doorCylVerticesCount);
}

void drawCone(GLuint s, glm::vec3 p, float r, float h, glm::vec3 c,
              bool em = false, GLuint tex = 0, glm::vec2 uvSc = glm::vec2(1.0f),
              glm::vec2 uvOff = glm::vec2(0.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1), p), glm::vec3(r, h, r));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, uvOff, 0);
  glBindVertexArray(coneVAO);
  glDrawArrays(GL_TRIANGLES, 0, coneVerticesCount);
}

void drawDisk(GLuint s, glm::vec3 centerY, float radius, glm::vec3 c,
              bool em = false, GLuint tex = 0,
              glm::vec2 uvSc = glm::vec2(1.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1.0f), centerY),
                           glm::vec3(radius, 1.0f, radius));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, glm::vec2(0.0f), 0);
  glBindVertexArray(diskVAO);
  glDrawArrays(GL_TRIANGLES, 0, diskVerticesCount);
}

void drawRing(GLuint s, glm::vec3 centerY, float radius, glm::vec3 c,
              bool em = false, GLuint tex = 0,
              glm::vec2 uvSc = glm::vec2(1.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1.0f), centerY),
                           glm::vec3(radius, 1.0f, radius));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, glm::vec2(0.0f), 0);
  glBindVertexArray(ringVAO);
  glDrawArrays(GL_TRIANGLES, 0, ringVerticesCount);
}

void drawRingFloor(GLuint s, glm::vec3 centerY, float radius, glm::vec3 c,
                   bool em = false, GLuint tex = 0,
                   glm::vec2 uvSc = glm::vec2(1.0f)) {
  glm::mat4 m = glm::scale(glm::translate(glm::mat4(1.0f), centerY),
                           glm::vec3(radius, 1.0f, radius));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(c));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
  setTexUniforms(s, tex, uvSc, glm::vec2(0.0f), 0);
  glBindVertexArray(ringFloorVAO);
  glDrawArrays(GL_TRIANGLES, 0, ringFloorVerticesCount);
}

void drawCandle(GLuint s, glm::vec3 p, float flicker = 1.0f) {
  glm::mat4 m = glm::translate(glm::mat4(1), p);
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.95f, 0.9f, 0.85f)));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, 0, glm::vec2(1.0f), glm::vec2(0.0f), 0);
  glBindVertexArray(candleVAO);
  glDrawArrays(GL_TRIANGLES, 0, 24);

  glm::vec3 flamePos = p + glm::vec3(0, 0.42f, 0);
  m = glm::translate(glm::mat4(1), flamePos);
  m = glm::scale(m, glm::vec3(0.8f + flicker * 0.2f, 1.2f + flicker * 0.3f,
                              0.8f + flicker * 0.2f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(1.0f, 0.6f, 0.2f) * flicker));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 1.0f);
  setTexUniforms(s, 0, glm::vec2(1.0f), glm::vec2(0.0f), 0);
  glBindVertexArray(flameVAO);
  for (int i = 0; i < 15; i++)
    glDrawArrays(GL_TRIANGLE_STRIP, i * 26, 26);
}

void drawCastleDoor(GLuint s, glm::vec3 hingePos, float angle,
                    glm::vec3 doorSize, bool isRightDoor = false,
                    float baseRotYDeg = 0.0f) {
  float swingDir = isRightDoor ? -1.0f : 1.0f;
  glm::mat4 model = glm::translate(glm::mat4(1.0f), hingePos);
  model = glm::rotate(model, glm::radians(baseRotYDeg), glm::vec3(0, 1, 0));
  model =
      glm::rotate(model, glm::radians(angle * swingDir), glm::vec3(0, 1, 0));
  glm::vec3 doorCenter =
      glm::vec3(swingDir * doorSize.x * 0.5f, doorSize.y * 0.5f, 0.0f);

  glm::mat4 m = glm::translate(model, doorCenter);
  m = glm::scale(m, doorSize);
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(1.0f)));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);

  if (doorPartTex != 0) {
    if (isRightDoor)
      setTexUniforms(s, doorPartTex, glm::vec2(-1.0f, 1.0f),
                     glm::vec2(1.0f, 0.0f), 0);
    else
      setTexUniforms(s, doorPartTex, glm::vec2(1.0f, 1.0f),
                     glm::vec2(0.0f, 0.0f), 0);
  } else
    setTexUniforms(s, doorTex, glm::vec2(0.52f, 0.58f), glm::vec2(0.22f, 0.17f),
                   0);
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);
}

void drawHangingLight(GLuint s, glm::vec3 pos, float dropLength) {
  glm::vec3 ironTint(0.35f, 0.35f, 0.38f);
  GLuint ironTex = wingStoneDarkTex ? wingStoneDarkTex : wallTex;

  drawCylinder(s, pos - glm::vec3(0, dropLength * 0.5f, 0), 0.04f, dropLength,
               ironTint, false, ironTex, glm::vec2(1.f, dropLength));

  drawCone(s, pos - glm::vec3(0, dropLength, 0), 0.35f, 0.45f,
           ironTint, false, ironTex, glm::vec2(1.f));

  glm::vec3 lanternPos = pos - glm::vec3(0, dropLength + 0.45f, 0);

  extern float g_sunElev;
  float nightFactor = glm::clamp(-g_sunElev * 5.0f, 0.0f, 1.0f);

  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 2.0f * nightFactor);
  drawSphere(s, lanternPos, 0.35f, glm::vec3(1.0f, 0.7f, 0.3f));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);

  for (int i = 0; i < 4; i++) {
    float angle = glm::radians(i * 90.0f);
    glm::vec3 barPos = lanternPos + glm::vec3(cosf(angle) * 0.35f, 0, sinf(angle) * 0.35f);
    drawCube(s, barPos, {0.08f, 0.8f, 0.08f}, ironTint, false, ironTex, glm::vec2(1.f));
  }
}

void drawLamppost(GLuint s, glm::vec3 base, float poleH = 18.0f) {
  glm::vec3 ironTint(0.40f, 0.40f, 0.42f);
  glm::vec3 woodTint(0.65f, 0.60f, 0.50f);

  GLuint poleTex = ancientWoodTex ? ancientWoodTex : (wingStoneDarkTex ? wingStoneDarkTex : 0);
  GLuint ironTex = wingStoneDarkTex ? wingStoneDarkTex : wallTex;

  const float anchorH = 14.0f;
  drawCube(s, base + glm::vec3(0.0f, -(anchorH * 0.5f), 0.0f),
           {2.6f, anchorH, 2.6f}, ironTint, false, ironTex, glm::vec2(2.f, 6.f));

  const float pyrH = 1.8f;
  drawPyramid(s, base, {2.2f, pyrH, 2.2f}, ironTint, ironTex, glm::vec2(1.f));

  const float collarBot = pyrH;          
  const float collarH   = 0.8f;
  drawCylinder(s, base + glm::vec3(0.f, collarBot, 0.f),
               0.75f, collarH, ironTint, false, ironTex, glm::vec2(1.f));

  const float poleBot = collarBot + collarH;  
  drawCylinder(s, base + glm::vec3(0.f, poleBot, 0.f),
               0.45f, poleH, woodTint, false, poleTex, glm::vec2(1.f, 4.f));

  for (int i = 1; i <= 3; i++) {
    float bandBot = poleBot + poleH * (i / 4.0f) - 0.15f;
    drawCylinder(s, base + glm::vec3(0.f, bandBot, 0.f),
                 0.50f, 0.30f, ironTint, false, ironTex, glm::vec2(1.f));
  }

  const float poleTop = poleBot + poleH;   

  drawCube(s, base + glm::vec3(0.f, poleTop + 0.5f, 0.f),
           {1.2f, 1.0f, 1.2f}, ironTint, false, ironTex, glm::vec2(1.f));

  drawSphere(s, base + glm::vec3(0.f, poleTop + 1.2f, 0.f),
             0.5f, ironTint, false, ironTex, glm::vec2(1.f));

  const float armLen = 3.8f;
  const float armY   = poleTop + 0.3f;
  drawCube(s, base + glm::vec3(armLen * 0.5f, armY, 0.f),
           {armLen, 0.25f, 0.25f}, ironTint, false, ironTex, glm::vec2(3.f, 0.5f));

  drawSphere(s, base + glm::vec3(armLen, armY, 0.f),
             0.28f, ironTint, false, ironTex, glm::vec2(0.5f));

  glm::vec3 lanternHook = base + glm::vec3(armLen, armY + 0.4f, 0.f);
  drawHangingLight(s, lanternHook, 2.0f);
}

static glm::vec3 evalBezier(float t, const std::vector<glm::vec3>& cp) {
  std::vector<glm::vec3> pts = cp;
  int n = (int)pts.size();
  for (int k = 1; k < n; k++)
    for (int i = 0; i < n - k; i++)
      pts[i] = (1.0f - t) * pts[i] + t * pts[i + 1];
  return pts[0];
}

static glm::vec3 evalCatmullRom(float t, glm::vec3 p0, glm::vec3 p1,
                                 glm::vec3 p2, glm::vec3 p3) {
  float t2 = t * t, t3 = t2 * t;
  return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
                 (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                 (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

static void drawBezierArch(GLuint s, glm::mat4 parentM,
                            const std::vector<glm::vec3>& cps,
                            glm::vec3 color, GLuint tex,
                            float halfD, int segs = 18) {

  for (int i = 0; i < segs; i++) {
    float t0 = (float)i / segs;
    float t1 = (float)(i + 1) / segs;
    glm::vec3 a = evalBezier(t0, cps);
    glm::vec3 b = evalBezier(t1, cps);
    glm::vec3 mid = (a + b) * 0.5f;
    glm::vec3 tangent = glm::normalize(b - a);
    float segLen = glm::length(b - a);
    glm::vec3 nrm(-tangent.y, tangent.x, 0.0f);
    glm::mat4 m = glm::translate(parentM, mid);
    float ang = atan2f(tangent.y, tangent.x);
    m = glm::rotate(m, ang, glm::vec3(0, 0, 1));
    m = glm::scale(m, glm::vec3(segLen * 1.05f, 0.28f, halfD * 2.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(color));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    if (tex)
      setTexUniforms(s, tex, glm::vec2(1.0f));
    else
      setTexUniforms(s, 0, glm::vec2(1.0f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }
}

static void drawRuledVault(GLuint s,
                            const std::vector<glm::vec3>& leftCps,
                            const std::vector<glm::vec3>& rightCps,
                            glm::vec3 color, GLuint tex, int segs = 20) {
  for (int i = 0; i < segs; i++) {
    float t0 = (float)i / segs;
    float t1 = (float)(i + 1) / segs;
    glm::vec3 l0 = evalBezier(t0, leftCps);
    glm::vec3 r0 = evalBezier(t0, rightCps);
    glm::vec3 l1 = evalBezier(t1, leftCps);
    glm::vec3 r1 = evalBezier(t1, rightCps);
    glm::vec3 mid0 = (l0 + r0) * 0.5f;
    glm::vec3 mid1 = (l1 + r1) * 0.5f;
    glm::vec3 midC = (mid0 + mid1) * 0.5f;
    float spanW = glm::length(r0 - l0);      
    float spanL = glm::length(mid1 - mid0);  
    glm::vec3 along = glm::normalize(mid1 - mid0);
    float panelYaw = atan2f(along.z, along.x);
    glm::vec3 across = glm::normalize(r0 - l0);
    glm::vec3 normal = glm::normalize(glm::cross(along, across));
    float pitch = atan2f(-normal.y, sqrtf(normal.x*normal.x + normal.z*normal.z));
    glm::mat4 m = glm::translate(glm::mat4(1.0f), midC);
    m = glm::rotate(m, -panelYaw, glm::vec3(0, 1, 0));
    m = glm::rotate(m, pitch, glm::vec3(0, 0, 1));
    m = glm::scale(m, glm::vec3(spanL * 1.05f, 0.25f, spanW * 1.02f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(color));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    setTexUniforms(s, tex, glm::vec2(spanL * 0.15f, spanW * 0.15f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }
}

static void drawBranch(GLuint s, glm::vec3 pos, glm::vec3 dir, float len,
                       float r0, float r1, GLuint barkTex, glm::vec3 col) {
  glm::vec3 worldUp(0, 1, 0);
  glm::mat4 bm = glm::translate(glm::mat4(1.0f), pos);
  if (glm::abs(glm::dot(glm::normalize(dir), worldUp)) < 0.999f) {
    glm::vec3 axis = glm::normalize(glm::cross(worldUp, glm::normalize(dir)));
    float ang = acosf(glm::clamp(glm::dot(worldUp, glm::normalize(dir)), -1.0f, 1.0f));
    bm = glm::rotate(bm, ang, axis);
  }
  float rm = (r0 + r1) * 0.5f;
  bm = glm::scale(bm, glm::vec3(rm, len, rm));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(bm));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, barkTex, glm::vec2(1.5f, len * 0.5f));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
}

static void drawLeafCluster(GLuint s, glm::vec3 pos, float radius,
                            GLuint leafTex, glm::vec3 col) {
  glm::mat4 lm = glm::translate(glm::mat4(1.0f), pos);
  lm = glm::scale(lm, glm::vec3(radius * 1.4f, radius, radius * 1.4f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(lm));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, leafTex, glm::vec2(2.0f, 2.0f));
  glBindVertexArray(sphereVAO);
  for (int i = 0; i < 20; i++) glDrawArrays(GL_TRIANGLE_STRIP, i * 42, 42);
}

static float treeRand(int seed, int idx) {
  unsigned int v = (unsigned int)(seed * 1664525u + idx * 1013904223u + 12345u);
  v ^= v >> 16; v *= 0x45d9f3bu; v ^= v >> 16;
  return (float)(v & 0xFFFF) / 65535.0f;
}

static void drawFractalBranch(GLuint s, glm::vec3 pos, glm::vec3 dir,
                               float len, int depth, GLuint barkTex,
                               GLuint leafTex, float trunkR, int seed,
                               int species) {
  if (depth <= 0 || len < 0.15f) return;

  int nBranches    = (depth >= 4) ? 2 : (depth >= 2) ? 3 : 2;
  float spreadBase = 22.0f + (float)species * 5.0f;  
  float spreadVar  = 42.0f;                           
  float lengthRatio = 0.68f;
  float branchRatio = 0.62f;

  float maxDepth  = 5.0f;  
  float depthFrac = glm::clamp((float)(depth - 1) / (maxDepth - 1.0f), 0.0f, 1.0f);

  glm::vec3 barkDeep (0.07f, 0.08f, 0.05f);  
  glm::vec3 mossWet  (0.16f, 0.28f, 0.10f); 
  glm::vec3 mossLight(0.22f, 0.34f, 0.14f);  

  glm::vec3 barkBase = glm::mix(mossWet, barkDeep, depthFrac);
  float noise        = treeRand(seed, depth * 7 + species * 3);
  glm::vec3 barkCol  = glm::mix(barkBase, mossLight, noise * 0.40f);
  barkCol           *= (0.75f + treeRand(seed, depth * 11 + 1) * 0.30f);

  float r0 = trunkR * (depthFrac * 0.85f + 0.18f);
  float r1 = trunkR * (glm::max(0.0f, depthFrac - 0.18f) + 0.06f);

  float phase   = (float)seed * 0.031f + (float)depth * 0.97f;
  float sAmp    = 0.55f + treeRand(seed, depth * 5) * 0.45f;
  float sFreq   = 1.3f + (float)species * 0.3f;
  glm::vec3 serpentine(
    sinf(phase * sFreq)             * sAmp,
    treeRand(seed, depth * 13) * 0.12f,   
    cosf(phase * sFreq + 1.047f)    * sAmp  
  );

  float verticalness = glm::abs(dir.y);
  glm::vec3 bendDir = glm::normalize(
    dir + serpentine * (0.9f - verticalness * 0.4f));

  drawBranch(s, pos, bendDir, len, r0, r1, barkTex, barkCol);
  glm::vec3 tip = pos + bendDir * len;

  if (depth <= 2) {
    float leafR   = len * (1.2f + treeRand(seed, depth + 99) * 0.9f);

    glm::vec3 leafCol(
      0.05f + treeRand(seed, depth * 3 + 7) * 0.06f,
      0.13f + treeRand(seed, depth * 3 + 8) * 0.10f,
      0.05f + treeRand(seed, depth * 3 + 9) * 0.04f);
    drawLeafCluster(s, tip, leafR * 0.7f, leafTex, leafCol);
    if (depth == 1) {

      drawLeafCluster(s, tip + bendDir * leafR * 0.3f,
                      leafR * 1.1f, leafTex, leafCol * 0.85f);
    }
  }

  glm::vec3 perp = (glm::abs(bendDir.x) < 0.9f)
                     ? glm::vec3(1,0,0) : glm::vec3(0,1,0);
  perp = glm::normalize(glm::cross(bendDir, perp));
  for (int b = 0; b < nBranches; b++) {
    float spread   = glm::radians(spreadBase + treeRand(seed, depth*23+b) * spreadVar);

    float baseRot  = (float)b * (360.0f / nBranches);
    float rotJitter= treeRand(seed, depth*29+b) * 80.0f - 40.0f;
    float rot      = glm::radians(baseRot + rotJitter);
    glm::mat4 rotM = glm::rotate(glm::mat4(1.0f), rot, bendDir);
    glm::vec3 rotPerp = glm::vec3(rotM * glm::vec4(perp, 0.0f));
    glm::vec3 childDir = glm::normalize(bendDir * cosf(spread) + rotPerp * sinf(spread));
    float childLen = len * (lengthRatio + treeRand(seed, depth*31+b) * 0.18f);

    drawFractalBranch(s, tip, childDir, childLen, depth - 1,
                      barkTex, leafTex, trunkR * branchRatio, seed + b * 137 + depth * 41, species);
  }
}

static void drawFractalTree(GLuint s, glm::vec3 pos, float trunkH, float trunkR,
                             GLuint barkTex, GLuint leafTex, int depth, int seed, int species) {

  int nRoots = 6 + (seed % 4); 
  for (int r = 0; r < nRoots; r++) {
    float rootAng = glm::radians(
      (float)r * (360.0f / nRoots) + treeRand(seed, r * 7) * 30.0f);

    float dip   = -(0.35f + treeRand(seed, r * 13) * 0.25f); 
    glm::vec3 rootDir = glm::normalize(
      glm::vec3(cosf(rootAng) * 2.2f, dip, sinf(rootAng) * 2.2f));

    float rootLen = trunkR * (5.0f + treeRand(seed, r * 17) * 7.5f);

    glm::vec3 rootCol(
      0.10f + treeRand(seed, r * 3 + 1) * 0.05f,
      0.11f + treeRand(seed, r * 3 + 2) * 0.06f,
      0.06f + treeRand(seed, r * 3 + 3) * 0.03f);
    drawBranch(s, pos, rootDir, rootLen,
               trunkR * 1.0f, trunkR * 0.08f, barkTex, rootCol);

    float rootAng2 = rootAng + glm::radians(treeRand(seed, r*19)*35.0f - 17.5f);
    glm::vec3 rootDir2 = glm::normalize(
      glm::vec3(cosf(rootAng2) * 2.0f, dip * 1.3f, sinf(rootAng2) * 2.0f));
    drawBranch(s, pos, rootDir2, rootLen * 0.55f,
               trunkR * 0.05f, trunkR * 0.05f, barkTex, rootCol);
  }

  float leanX = (treeRand(seed, 101) - 0.5f) * 0.18f;
  float leanZ = (treeRand(seed, 103) - 0.5f) * 0.18f;
  glm::vec3 startDir = glm::normalize(glm::vec3(leanX, 1.0f, leanZ));
  drawFractalBranch(s, pos, startDir, trunkH, depth, barkTex, leafTex, trunkR, seed, species);
}

void drawGothicWindow(GLuint s, glm::vec3 pos, float width, float height,
                      float wallThickness, float rotY = 0.0f,
                      float openAngle = 0.0f, bool drawGlass = true) {
  glm::vec3 frameColor(0.20f, 0.18f, 0.15f);
  glm::vec3 stoneCol  (0.42f, 0.38f, 0.34f); 
  glm::vec3 glassColor(1.0f,  1.0f,  1.0f );

  float halfD = wallThickness * 0.5f;
  float fullD = wallThickness;

  float baseH = height * 0.70f;
  float archH = height * 0.30f;
  float fT    = width  * 0.08f;

  glm::mat4 mBase = glm::translate(glm::mat4(1.0f), pos);
  mBase = glm::rotate(mBase, glm::radians(rotY), glm::vec3(0, 1, 0));

  auto drawPart = [&](glm::mat4 parentM, glm::vec3 off, glm::vec3 sz,
                      glm::vec3 col, float em = 0.f, GLuint tex = 0,
                      glm::vec2 uvs = glm::vec2(1.f),
                      glm::vec2 uvo = glm::vec2(0.f), int cut = 0) {
    glm::mat4 m = glm::translate(parentM, off);
    m = glm::scale(m, sz);
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em);
    if (tex) setTexUniforms(s, tex, uvs, uvo, cut);
    else     setTexUniforms(s, 0, glm::vec2(1.f), glm::vec2(0.f), 0);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  };

  float botY = -height * 0.5f;

  float surroundW = width  + fT * 2.2f;
  float surroundH = height + fT * 1.5f;
  float surroundD = halfD  * 0.20f;
  float zOuter = halfD + surroundD * 0.5f;

  drawPart(mBase, {-width*0.5f - fT*0.5f, 0.f, zOuter},
           {fT*1.2f, surroundH, surroundD}, stoneCol, 0.f, wallTex, glm::vec2(1.f, surroundH*0.1f));

  drawPart(mBase, { width*0.5f + fT*0.5f, 0.f, zOuter},
           {fT*1.2f, surroundH, surroundD}, stoneCol, 0.f, wallTex, glm::vec2(1.f, surroundH*0.1f));

  drawPart(mBase, {0.f, botY - fT*0.5f, zOuter},
           {surroundW, fT, surroundD}, stoneCol, 0.f, wallTex, glm::vec2(surroundW*0.1f, 1.f));

  float fillerY = botY + baseH + archH*0.5f;
  drawPart(mBase, {-width*0.35f, fillerY, 0.f},
           {width*0.3f, archH, fullD}, stoneCol, 0.f, wallTex, glm::vec2(width*0.03f, archH*0.1f));
  drawPart(mBase, { width*0.35f, fillerY, 0.f},
           {width*0.3f, archH, fullD}, stoneCol, 0.f, wallTex, glm::vec2(width*0.03f, archH*0.1f));

  drawPart(mBase, {-width*0.5f + fT*0.5f, botY + baseH*0.5f, 0.f},
           {fT, baseH, fullD}, frameColor);

  drawPart(mBase, { width*0.5f - fT*0.5f, botY + baseH*0.5f, 0.f},
           {fT, baseH, fullD}, frameColor);

  drawPart(mBase, {0.f, botY + fT*0.5f, 0.f},
           {width - 2*fT, fT, fullD}, frameColor);

  drawPart(mBase, {0.f, botY + baseH - fT*0.5f, 0.f},
           {width - 2*fT, fT, fullD}, frameColor);

  drawPart(mBase, {0.f, botY + baseH*0.5f, 0.f},
           {fT*0.5f, baseH, fullD}, frameColor);

  {
    float hw   = width  * 0.5f;
    float peak = archH  * 0.95f;
    std::vector<glm::vec3> leftCps  = {{-hw,0,0},{-hw,peak*0.5f,0},{-hw*0.2f,peak*0.85f,0},{0,peak,0}};
    std::vector<glm::vec3> rightCps = {{ hw,0,0},{ hw,peak*0.5f,0},{ hw*0.2f,peak*0.85f,0},{0,peak,0}};

    auto drawArchAt = [&](float zOff) {
      glm::mat4 ab = glm::translate(mBase, glm::vec3(0.f, botY + baseH, zOff));
      drawBezierArch(s, ab, leftCps,  frameColor, 0, fT * 0.65f, 18);
      drawBezierArch(s, ab, rightCps, frameColor, 0, fT * 0.65f, 18);

      glm::mat4 km = glm::translate(ab, glm::vec3(0.f, peak - 0.1f, 0.f));
      km = glm::scale(km, glm::vec3(fT*1.2f, fT*0.8f, fT*1.2f));
      glUniformMatrix4fv(glGetUniformLocation(s,"model"),1,GL_FALSE,glm::value_ptr(km));
      glUniform3fv(glGetUniformLocation(s,"objectColor"),1,glm::value_ptr(frameColor));
      glUniform1f(glGetUniformLocation(s,"emissiveFactor"),0.f);
      setTexUniforms(s, 0, glm::vec2(1.f));
      glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES,0,36);
    };
    drawArchAt(-halfD * 0.88f); 
    drawArchAt( halfD * 0.88f); 
  }

  if (drawGlass) {
    float shutterW = width * 0.5f - fT;
    float innerH   = height - 2.2f * fT;
    float glassD   = std::max(halfD * 0.35f, 0.08f);

    float hingeZ   = -halfD + glassD * 0.5f + 0.01f;

    GLuint wTex  = (windowPartTex != 0) ? windowPartTex : windowTex;
    int glassCut = (windowPartTex != 0 && wTex == windowPartTex) ? 1 : 0;

    const float wallCropU = 0.28f;
    const float uSpan = 1.0f - wallCropU;
    const float vTrimT = 0.08f;
    const float vSpan  = 0.84f;
    glm::vec2 uvL0, uvOffL, uvR0, uvOffR;
    if (wTex == windowPartTex && windowPartTex != 0) {
      uvL0  = glm::vec2( uSpan,  vSpan);  uvOffL = glm::vec2(wallCropU, vTrimT);
      uvR0  = glm::vec2(-uSpan,  vSpan);  uvOffR = glm::vec2(1.0f,      vTrimT);
    } else {
      uvL0  = glm::vec2( 0.92f, 0.88f);  uvOffL = glm::vec2(0.04f, 0.06f);
      uvR0  = glm::vec2(-0.92f, 0.88f);  uvOffR = glm::vec2(0.96f, 0.06f);
    }

    glm::mat4 mHingeL = glm::translate(mBase, glm::vec3(-width*0.5f + fT, 0.f, hingeZ));
    mHingeL = glm::rotate(mHingeL, glm::radians(openAngle), glm::vec3(0,1,0));
    drawPart(mHingeL, {shutterW*0.5f, 0.f, 0.f},
             {shutterW, innerH, glassD}, glassColor, 0.38f, wTex, uvL0, uvOffL, glassCut);

    glm::mat4 mHingeR = glm::translate(mBase, glm::vec3( width*0.5f - fT, 0.f, hingeZ));
    mHingeR = glm::rotate(mHingeR, glm::radians(-openAngle), glm::vec3(0,1,0));
    drawPart(mHingeR, {-shutterW*0.5f, 0.f, 0.f},
             {shutterW, innerH, glassD}, glassColor, 0.38f, wTex, uvR0, uvOffR, glassCut);
  }
}

void drawGrandEntrance(GLuint s, glm::vec3 centerPos, float angle) {

  drawCube(s, centerPos + glm::vec3(-6.0f, 11.0f, 1.0f), {2.0f, 22.0f, 3.0f},
           {0.45f, 0.40f, 0.36f}, false, wallTex, glm::vec2(0.2f, 2.2f));
  drawCube(s, centerPos + glm::vec3(6.0f, 11.0f, 1.0f), {2.0f, 22.0f, 3.0f},
           {0.45f, 0.40f, 0.36f}, false, wallTex, glm::vec2(0.2f, 2.2f));

  drawPyramid(s, centerPos + glm::vec3(0, 22.0f, 1.0f), {14.0f, 10.0f, 3.0f},
              {0.48f, 0.43f, 0.39f}, wallTex, glm::vec2(1.4f, 1.0f));

  drawCastleDoor(s, centerPos + glm::vec3(-5.0f, 0.0f, 1.5f), angle,
                 {5.0f, 22.0f, 1.0f}, false);
  drawCastleDoor(s, centerPos + glm::vec3(5.0f, 0.0f, 1.5f), angle,
                 {5.0f, 22.0f, 1.0f}, true);
}

void drawSpiralStaircase(GLuint s, glm::vec3 center, float radius, float height,
                         int steps, float timeSec = 0.0f, GLuint tex = 0) {
  float moveSpeed = 1.0f;
  float offsetObj = fmod(timeSec * moveSpeed, 1.0f);
  GLuint useTex = (tex != 0) ? tex : stairTex;
  const float treadW = 1.75f;
  const float treadD = 1.05f;
  const float firstLift = 0.20f;

  for (int i = 0; i < steps; i++) {
    float fstep = (float)i + offsetObj;
    float angle = glm::radians(fstep * 360.0f / steps * 2.5f);
    float y =
        center.y + firstLift + (fstep / (float)steps) * (height - firstLift);
    float x = center.x + cos(angle) * radius;
    float z = center.z + sin(angle) * radius;

    drawCube(s, {x, y, z}, {treadW, 0.1f, treadD}, {0.60f, 0.54f, 0.48f}, false,
             useTex, glm::vec2(0.5f, 0.15f));
  }
}

static float yawForRadialElement(glm::vec3 relXZ) {
  return glm::degrees(atan2(relXZ.x, relXZ.z));
}

static void drawGothicWindowCylinder(GLuint s, glm::vec3 towerBase, float R,
                                     float y, float width, float height,
                                     float thetaCenter, int ignored_strips,
                                     float openAngle = 0.0f,
                                     bool drawGlass = true) {
  float halfAng = (width * 0.5f) / R;
  float frameT = 0.35f;
  float frameD = 0.40f;
  float archH = height * 0.35f;
  float baseH = height - archH;
  glm::vec3 frameCol = glm::vec3(0.24f, 0.22f, 0.20f);

  auto drawPolarQuadStrip = [&](int segs, float yB, float yT, float aStart, float aEnd, float rIn, float rOut, glm::vec3 col, GLuint tex) {
      for(int i=0; i<segs; i++) {
          float a0 = aStart + (aEnd - aStart) * ((float)i / segs);
          float a1 = aStart + (aEnd - aStart) * ((float)(i+1) / segs);
          glm::vec3 mid = towerBase + glm::vec3(cosf((a0+a1)*0.5f)*R, (yB+yT)*0.5f, sinf((a0+a1)*0.5f)*R);
          float arcL = fabsf(a1 - a0) * R;
          glm::mat4 m = glm::translate(glm::mat4(1.0f), mid);
          m = glm::rotate(m, -(a0+a1)*0.5f, glm::vec3(0,1,0));
          m = glm::scale(m, glm::vec3((rOut-rIn)*1.02f, yT-yB, arcL*1.02f));
          glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
          glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
          glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
          setTexUniforms(s, tex, glm::vec2(1.0f));
          glBindVertexArray(cubeVAO);
          glDrawArrays(GL_TRIANGLES, 0, 36);
      }
  };

  float aLeft = thetaCenter - halfAng;
  float aRight = thetaCenter + halfAng;
  float tAng = frameT / R; 

  drawPolarQuadStrip(4, y, y + baseH, aLeft, aLeft + tAng, R - frameD*0.5f, R + frameD*0.5f, frameCol, wallTex);
  drawPolarQuadStrip(4, y, y + baseH, aRight - tAng, aRight, R - frameD*0.5f, R + frameD*0.5f, frameCol, wallTex);

  drawPolarQuadStrip(16, y, y + frameT, aLeft, aRight, R - frameD*0.6f, R + frameD*0.6f, frameCol, wallTex);

  drawPolarQuadStrip(16, y + baseH - frameT, y + baseH, aLeft, aRight, R - frameD*0.5f, R + frameD*0.5f, frameCol, wallTex);

  {
      float hw = width * 0.5f;
      float peak = archH * 0.95f;
      std::vector<glm::vec3> lCps = { {-hw,0,0}, {-hw,peak*0.5f,0}, {-hw*0.2f,peak*0.85f,0}, {0,peak,0} };
      std::vector<glm::vec3> rCps = { {hw,0,0}, {hw,peak*0.5f,0}, {hw*0.2f,peak*0.85f,0}, {0,peak,0} };
      auto drawArchPolar = [&](const std::vector<glm::vec3>& p) {
         int segs = 12;
         for(int i=0; i<segs; i++) {
             glm::vec3 p0 = evalBezier((float)i/segs, p);
             glm::vec3 p1 = evalBezier((float)(i+1)/segs, p);
             float a0 = thetaCenter + p0.x / R;
             float a1 = thetaCenter + p1.x / R;
             float y0 = y + baseH + p0.y;
             float y1 = y + baseH + p1.y;
             glm::vec3 wp0 = towerBase + glm::vec3(cosf(a0)*R, y0, sinf(a0)*R);
             glm::vec3 wp1 = towerBase + glm::vec3(cosf(a1)*R, y1, sinf(a1)*R);
             glm::vec3 mid = (wp0 + wp1) * 0.5f;
             glm::vec3 tang = glm::normalize(wp1 - wp0);
             float yaw = atan2f(tang.z, tang.x);
             float pitch = -asinf(tang.y);
             float len = glm::length(wp1 - wp0);
             glm::mat4 m = glm::translate(glm::mat4(1.0f), mid);
             m = glm::rotate(m, -yaw, glm::vec3(0,1,0));
             m = glm::rotate(m, pitch, glm::vec3(0,0,1));
             m = glm::scale(m, glm::vec3(len*1.05f, frameT*1.2f, frameD)); 
             glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
             glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(frameCol));
             glBindVertexArray(cubeVAO);
             glDrawArrays(GL_TRIANGLES, 0, 36);
         }
      };
      drawArchPolar(lCps);
      drawArchPolar(rCps);

      auto drawArchFiller = [&](const std::vector<glm::vec3>& p, bool isLeft) {
         int segs = 12;
         for(int i=0; i<segs; i++) {
             glm::vec3 p0 = evalBezier((float)i/segs, p);
             glm::vec3 p1 = evalBezier((float)(i+1)/segs, p);
             float a0 = thetaCenter + p0.x / R;
             float a1 = thetaCenter + p1.x / R;
             float maxY = y + height + 0.05f; 
             float minY0 = y + baseH + p0.y - 0.15f; 
             float minY1 = y + baseH + p1.y - 0.15f;

             float arcL = fabsf(a1 - a0) * R;
             glm::vec3 mid = towerBase + glm::vec3(cosf((a0+a1)*0.5f)*R, (maxY+(minY0+minY1)*0.5f)*0.5f, sinf((a0+a1)*0.5f)*R);
             glm::mat4 m = glm::translate(glm::mat4(1.0f), mid);
             m = glm::rotate(m, -(a0+a1)*0.5f, glm::vec3(0,1,0));
             m = glm::scale(m, glm::vec3(frameD*1.0f, maxY - (minY0+minY1)*0.5f, arcL*1.02f)); 
             glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
             glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(glm::vec3(0.92f, 0.90f, 0.88f)));
             glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
             setTexUniforms(s, wallTex, glm::vec2(1.0f));
             glBindVertexArray(cubeVAO);
             glDrawArrays(GL_TRIANGLES, 0, 36);
         }
      };
      drawArchFiller(lCps, true);
      drawArchFiller(rCps, false);
  }

  if (drawGlass) {
      glm::vec3 winEmit(0.7f, 0.45f, 0.15f); 
      float gH = baseH - frameT*1.1f;
      float gY = y + frameT*1.05f;
      float gW_ang = (width*0.5f - frameT*1.1f) / R;
      float openSign1 = openAngle; 
      float openSign2 = -openAngle;

      auto drawShutter = [&](float aHinge, float aEdge, float aRot, bool isLeft) {
          int sec = 24; 
          float archPeak = archH * 0.95f;
          float hw = width * 0.5f;
          std::vector<glm::vec3> cps = isLeft ? 
              std::vector<glm::vec3>{{-hw,0,0}, {-hw,archPeak*0.5f,0}, {-hw*0.2f,archPeak*0.85f,0}, {0,archPeak,0}} :
              std::vector<glm::vec3>{{hw,0,0}, {hw,archPeak*0.5f,0}, {hw*0.2f,archPeak*0.85f,0}, {0,archPeak,0}};

          for(int i=0; i<sec; i++) {
              float t0 = (float)i/sec;
              float t1 = (float)(i+1)/sec;
              float localA0 = t0 * (aEdge-aHinge);
              float localA1 = t1 * (aEdge-aHinge);

              glm::vec3 hingeW = towerBase + glm::vec3(cosf(aHinge)*R, gY, sinf(aHinge)*R);
              glm::mat4 hm = glm::translate(glm::mat4(1.0f), hingeW);
              hm = glm::rotate(hm, -aHinge, glm::vec3(0,1,0));
              hm = glm::rotate(hm, glm::radians(aRot), glm::vec3(0,1,0)); 
              hm = glm::rotate(hm, aHinge, glm::vec3(0,1,0));
              hm = glm::translate(hm, -hingeW);

              float absA_mid = aHinge + (localA0 + localA1) * 0.5f;
              float relA = absA_mid - thetaCenter;
              float bezX = relA * R;

              float evalT = isLeft ? (bezX - (-hw)) / hw : (bezX - hw) / (-hw);
              evalT = glm::clamp(evalT, 0.0f, 1.0f);
              glm::vec3 bPt = evalBezier(evalT, cps);
              float segmentTotalH = gH + bPt.y; 

              glm::vec3 mid = towerBase + glm::vec3(cosf(absA_mid)*R, gY + segmentTotalH*0.5f, sinf(absA_mid)*R);
              glm::mat4 pm = hm * glm::translate(glm::mat4(1.0f), mid);
              pm = glm::rotate(pm, -absA_mid, glm::vec3(0,1,0));
              pm = glm::scale(pm, glm::vec3(0.04f, segmentTotalH, fabsf(localA1-localA0)*R*1.12f)); 

              glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(pm));
              glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(glm::vec3(1.0f)));
              glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.22f); 
              setTexUniforms(s, windowPartTex, glm::vec2(1.0f));
              glBindVertexArray(cubeVAO);
              glDrawArrays(GL_TRIANGLES, 0, 36);
          }
      };

      float leftHinge = thetaCenter - gW_ang;
      drawShutter(leftHinge, thetaCenter, openSign1, true);
      float rightHinge = thetaCenter + gW_ang;
      drawShutter(rightHinge, thetaCenter, openSign2, false);
  }
}

void drawClockFace(GLuint s, glm::vec3 towerBase, float yWorld, float towerR,
                   float clockR, float timeSec, float theta0) {
  glm::vec3 brass(0.72f, 0.58f, 0.30f);
  glm::vec3 darkFace(0.10f, 0.11f, 0.13f);
  float spanBrass =
      2.0f * asinf(glm::clamp(clockR * 2.35f / towerR, 0.03f, 0.999f));
  float spanDark =
      2.0f * asinf(glm::clamp(clockR * 2.08f / towerR, 0.03f, 0.999f));
  float spanFace =
      2.0f * asinf(glm::clamp(clockR * 2.02f / towerR, 0.03f, 0.999f));

  auto drawSlabRing = [&](float span, int nSeg, float heightY, float thickZ,
                          glm::vec3 col, GLuint tex, glm::vec2 uv,
                          float zPush) {
    for (int i = 0; i < nSeg; i++) {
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
      glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                         glm::value_ptr(m));
      glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                   glm::value_ptr(col));
      glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
      setTexUniforms(s, tex, uv, glm::vec2(0.0f), 0);
      glBindVertexArray(cubeVAO);
      glDrawArrays(GL_TRIANGLES, 0, 36);
    }
  };
  drawSlabRing(spanBrass, 18, clockR * 2.45f, 0.13f, brass, wallTex,
               glm::vec2(0.6f, 0.6f), 0.0f);
  drawSlabRing(spanDark, 16, clockR * 2.12f, 0.1f, darkFace, 0, glm::vec2(1.0f),
               0.09f);
  drawSlabRing(spanFace, 14, clockR * 2.05f, 0.08f,
               glm::vec3(0.88f, 0.84f, 0.72f), 0, glm::vec2(1.0f), 0.15f);

  float ctrX = cos(theta0) * towerR, ctrZ = sin(theta0) * towerR;
  glm::vec3 ctr = towerBase + glm::vec3(ctrX, yWorld, ctrZ);
  float yaw0 = yawForRadialElement(glm::vec3(ctrX, 0.0f, ctrZ));
  glm::mat4 G0 = glm::translate(glm::mat4(1.0f), ctr);
  G0 = glm::rotate(G0, glm::radians(yaw0), glm::vec3(0, 1, 0));
  auto drawL = [&](glm::vec3 lp, glm::vec3 sc, glm::vec3 col, bool em = false,
                   GLuint tex = 0, glm::vec2 uv = glm::vec2(1.0f)) {
    glm::mat4 m = glm::translate(G0, lp);
    m = glm::scale(m, sc);
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(col));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), em ? 1.0f : 0.0f);
    setTexUniforms(s, tex, uv, glm::vec2(0.0f), 0);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  };
  for (int i = 0; i < 12; i++) {
    float ang = glm::radians(i * 30.0f - 90.0f);
    float mx = cos(ang) * clockR * 0.82f, my = sin(ang) * clockR * 0.82f;
    drawL(glm::vec3(mx, my, 0.52f), {0.34f, 0.42f, 0.22f}, brass, false,
          tableTex, glm::vec2(0.12f, 0.12f));
  }
  auto now = std::chrono::system_clock::now();
  time_t t_now = std::chrono::system_clock::to_time_t(now);
  struct tm *t = localtime(&t_now);
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch())
                .count() %
            1000;

  float seconds = (float)t->tm_sec + (float)ms / 1000.0f;
  float minutes = (float)t->tm_min + seconds / 60.0f;
  float hours = (float)(t->tm_hour % 12) + minutes / 60.0f;

  float secRad = glm::radians(seconds * 6.0f);
  float minRad = glm::radians(minutes * 6.0f);
  float hrRad = glm::radians(hours * 30.0f);

  glm::vec3 hingeLocal(0, 0, 0.65f);
  auto hand = [&](float ang, float len, float thick, glm::vec3 col) {
    glm::mat4 mm = glm::translate(G0, hingeLocal);
    mm = glm::rotate(mm, -ang, glm::vec3(0, 0, 1));
    mm = glm::translate(mm, glm::vec3(0, len * 0.48f, 0));
    mm = glm::scale(mm, glm::vec3(thick, len, thick));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(mm));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(col));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  };
  hand(hrRad, clockR * 0.52f, 0.2f, glm::vec3(0.12f, 0.10f, 0.08f));
  hand(minRad, clockR * 0.78f, 0.14f, glm::vec3(0.14f, 0.12f, 0.10f));
  hand(secRad, clockR * 0.85f, 0.06f, glm::vec3(0.85f, 0.12f, 0.10f));
}

static void drawOutdoorHallToTowerStair(GLuint s, glm::vec3 towerBase) {

  if (!g_stairMagicRevealed && !g_stairMagicAnimating &&
      g_stairMagicProgress <= 0.0f)
    return;

  glm::vec3 p0(0.0f, HILL_A_Y + 0.6f, 74.0f);
  glm::vec3 p1(22.0f, (HILL_A_Y + HILL_B_Y) * 0.5f + 8.0f, 28.0f);
  glm::vec3 p2 = towerBase + glm::vec3(0.0f, 11.0f, 16.0f);
  const int n = 56;
  auto B = [&](float u) {
    float o = 1.0f - u, t = u;
    return o * o * p0 + 2.0f * o * t * p1 + t * t * p2;
  };

  for (int i = 0; i < n; i++) {
    float u0 = (float)i / (float)n;
    if (u0 > g_stairMagicProgress)
      break;

    float u1 = (float)(i + 1) / (float)n;
    glm::vec3 a = B(u0), c = B(u1);
    glm::vec3 mid = (a + c) * 0.5f;
    float len = glm::length(c - a);
    if (len < 0.02f)
      continue;
    float yaw = atan2(c.x - a.x, c.z - a.z);

    glm::mat4 mm = glm::translate(glm::mat4(1.0f), mid);
    mm = glm::rotate(mm, yaw, glm::vec3(0, 1, 0));
    glm::mat4 mBase = glm::scale(mm, glm::vec3(5.2f, 0.34f, len + 0.05f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(mBase));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.55f, 0.50f, 0.46f)));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    setTexUniforms(s, stairTex, glm::vec2(1.8f, 0.2f), glm::vec2(0.0f), 0);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    if (i % 3 == 0) {
      glm::mat4 rm1 = glm::scale(glm::translate(mm, glm::vec3(2.4f, 1.25f, 0)),
                                 glm::vec3(0.4f, 2.5f, len + 0.1f));
      glm::mat4 rm2 = glm::scale(glm::translate(mm, glm::vec3(-2.4f, 1.25f, 0)),
                                 glm::vec3(0.4f, 2.5f, len + 0.1f));
      glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                         glm::value_ptr(rm1));
      glDrawArrays(GL_TRIANGLES, 0, 36);
      glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                         glm::value_ptr(rm2));
      glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    glm::mat4 hm1 = glm::scale(glm::translate(mm, glm::vec3(2.4f, 2.6f, 0)),
                               glm::vec3(0.5f, 0.2f, len + 0.1f));
    glm::mat4 hm2 = glm::scale(glm::translate(mm, glm::vec3(-2.4f, 2.6f, 0)),
                               glm::vec3(0.5f, 0.2f, len + 0.1f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(hm1));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.35f, 0.30f, 0.26f)));
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(hm2));
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  if (g_stairMagicAnimating && g_stairMagicProgress < 1.0f) {
    glm::vec3 tip = B(g_stairMagicProgress);

    drawSphere(s, tip + glm::vec3(0, 0.5f, 0), 0.8f,
               glm::vec3(0.4f, 1.0f, 1.0f), true);

    glm::vec3 wandBase = tip + glm::vec3(-2.5f, 4.0f, -2.5f);
    drawCylinder(s, wandBase, 0.18f, 6.5f, glm::vec3(0.28f, 0.20f, 0.15f));
  }
}

void drawClockTowerHub(GLuint s, glm::vec3 base, float timeSec) {
  glm::vec3 stoneTint(1.0f, 1.0f, 1.0f);
  glm::vec3 floorDark(0.28f, 0.26f, 0.24f);
  GLuint st = (wingStoneMidTex != 0) ? wingStoneMidTex : wallTex;
  const float plinthR = 16.0f;
  const float plinthH = 11.0f;
  drawCylinder(s, base + glm::vec3(0, 0, 0), plinthR, plinthH, stoneTint, false,
               st, glm::vec2(3.2f, 1.2f));
  drawDisk(s, base + glm::vec3(0, 0.08f, 0), plinthR * 0.92f, floorDark, false,
           floorTex, glm::vec2(5.0f, 5.0f));

  const float wallR = plinthR + 0.05f;

  drawCastleDoor(s, base + glm::vec3(-2.8f, 11.0f, 15.8f), doorAngle,
                 {2.8f, 9.8f, 0.4f}, false, 0.0f);
  drawCastleDoor(s, base + glm::vec3(2.8f, 11.0f, 15.8f), doorAngle,
                 {2.8f, 9.8f, 0.4f}, true, 0.0f);

  const float y1 = plinthH;
  const float h1 = 34.0f, r1 = 15.5f;
  const float y2 = y1 + h1;
  const float h2 = 20.0f, r2 = 14.0f;
  const float y3 = y2 + h2;
  const float h3 = 20.0f, r3 = 13.0f;
  const float yRoof = y3 + h3;

  const float wr1 = r1 + 0.15f;
  const float wr3 = r3 + 0.15f;

  std::vector<float> s1DoorAngs = { glm::radians(90.0f) };

  drawCylinderGappedRoom(s, base + glm::vec3(0, y1, 0), r1, h1, stoneTint, wallTex, glm::vec2(2.6f, 3.6f),
                         s1DoorAngs, 5.6f, 0.0f, 9.8f);

  drawCylinder(s, base + glm::vec3(0, y2, 0), r2, h2, stoneTint, false, wallTex, glm::vec2(2.3f, 2.6f));

  std::vector<float> topWinAngs;
  for(int k=0; k<4; k++) topWinAngs.push_back(glm::radians((float)k * 90.0f)); 

  drawCylinderGappedRoom(s, base + glm::vec3(0, y3, 0), r3, h3, stoneTint, wallTex, glm::vec2(2.0f, 2.2f),
                         topWinAngs, 4.0f, 5.0f, 10.0f);

  drawRing(s, base + glm::vec3(0, y2, 0), r1, stoneTint, false, wallTex,
           glm::vec2(2.0f, 2.0f));
  drawRing(s, base + glm::vec3(0, y3, 0), r2, stoneTint, false, wallTex,
           glm::vec2(2.0f, 2.0f));

  if (g_clockTowerShowSpiral)
    drawSpiralStaircase(s, base + glm::vec3(0, y1, 0), 4.85f, yRoof - y1, 200,
                        timeSec, clockTex);

  drawRingFloor(s, base + glm::vec3(0, y1 + 0.06f, 0), r1 - 0.2f, floorDark,
                false, stair2Tex, glm::vec2(4.0f, 4.0f));
  drawRingFloor(s, base + glm::vec3(0, y1 + 16.0f, 0), r1 - 0.2f, floorDark,
                false, stair2Tex, glm::vec2(4.0f, 4.0f));
  drawRingFloor(s, base + glm::vec3(0, y1 + 28.0f, 0), r1 - 0.2f, floorDark,
                false, stair2Tex, glm::vec2(4.0f, 4.0f));
  drawRingFloor(s, base + glm::vec3(0, y2 + 0.06f, 0), r2 - 0.2f, floorDark,
                false, stair2Tex, glm::vec2(3.5f, 3.5f));
  drawRingFloor(s, base + glm::vec3(0, y2 + 0.5f * h2, 0), r2 - 0.2f, floorDark,
                false, stair2Tex, glm::vec2(3.5f, 3.5f));
  drawRingFloor(s, base + glm::vec3(0, y3 + 0.06f, 0), r3 - 0.2f, floorDark,
                false, stair2Tex, glm::vec2(3.2f, 3.2f));
  drawRingFloor(s, base + glm::vec3(0, y3 + 0.5f * h3, 0), r3 - 0.2f, floorDark,
                false, stair2Tex, glm::vec2(3.2f, 3.2f));

  float gearTime = timeSec * g_clockSpeedMult;
  float swingAngle = g_gearsActive ? sin(timeSec * glm::pi<float>()) * 0.45f
                                   : 0.35f; 

  float fAng = glm::radians(90.0f);
  drawClockFace(s, base, y1 + 22.0f, wr1, 5.25f, timeSec, fAng);
  float bcY = y3 + 5.0f;
  for (float angDeg : {0.0f, 90.0f, 180.0f, 270.0f}) {
    float wAng = glm::radians(angDeg);
    drawGothicWindowCylinder(s, base, wr3, bcY, 4.0f, 10.0f, wAng, 3, windowAngle);
  }
  drawSphere(s, base + glm::vec3(0, y3 + 0.62f * h3, 0), 2.6f,
             glm::vec3(0.92f, 0.88f, 0.82f), false, wallTex,
             glm::vec2(2.5f, 2.5f));
  const float roofH = 16.0f;
  const float roofSeal = 0.07f;
  drawCone(s, base + glm::vec3(0, yRoof - roofSeal, 0), 11.5f, roofH + roofSeal,
           glm::vec3(0.42f, 0.45f, 0.52f), false, roofTex,
           glm::vec2(8.5f, 4.5f));
  drawCone(s, base + glm::vec3(0, yRoof + roofH, 0), 1.1f, 3.8f,
           glm::vec3(0.55f, 0.52f, 0.58f), false, roofTex,
           glm::vec2(2.0f, 1.8f));
  drawSphere(s, base + glm::vec3(14.0f, plinthH + 1.2f, 0.0f), 1.7f,
             glm::vec3(1.0f, 1.0f, 1.0f), false, stairTex,
             glm::vec2(1.8f, 1.8f));
  drawCone(s, base + glm::vec3(-14.0f, plinthH + 1.2f, 0.0f), 1.4f, 3.2f,
           glm::vec3(0.45f, 0.48f, 0.55f), false, roofTex,
           glm::vec2(3.5f, 1.8f));

  drawOutdoorHallToTowerStair(s, base);
}

static GLuint g_domeVAO = 0, g_domeVBO = 0;
static int g_domeVCount = 0;

void drawDomeWithSlit(GLuint s, glm::vec3 center, float radius, float slitAngle,
                      bool slitOpen, float slitDeg, const glm::vec3 &col,
                      GLuint tex) {
  const int N = 72; 
  const int M = 20; 

  float slitHalf = slitOpen ? glm::radians(slitDeg * 0.5f) : 0.0f;

  std::vector<float> verts;
  verts.reserve(N * M * 6 * 8);

  for (int i = 0; i < M; i++) {

    float phi1 = (float)i / M * glm::half_pi<float>();
    float phi2 = (float)(i + 1) / M * glm::half_pi<float>();

    for (int j = 0; j < N; j++) {
      float th1 = (float)j / N * glm::two_pi<float>();
      float th2 = (float)(j + 1) / N * glm::two_pi<float>();
      float thMid = (th1 + th2) * 0.5f;

      if (slitOpen) {
        float diff = thMid - slitAngle;

        while (diff > glm::pi<float>())
          diff -= glm::two_pi<float>();
        while (diff < -glm::pi<float>())
          diff += glm::two_pi<float>();
        if (fabsf(diff) < slitHalf)
          continue; 
      }

      auto addV = [&](float phi, float theta, float u, float v) {
        float x = cosf(theta) * sinf(phi);
        float y = cosf(phi);
        float z = sinf(theta) * sinf(phi);
        verts.insert(verts.end(), {x, y, z, x, y, z, u, v});
      };

      float u1 = (float)j / N, u2 = (float)(j + 1) / N;
      float v1 = (float)i / M, v2 = (float)(i + 1) / M;

      addV(phi1, th1, u1, v1);
      addV(phi2, th1, u1, v2);
      addV(phi2, th2, u2, v2);
      addV(phi1, th1, u1, v1);
      addV(phi2, th2, u2, v2);
      addV(phi1, th2, u2, v1);
    }
  }

  if (verts.empty())
    return;
  g_domeVCount = (int)(verts.size() / 8);

  if (g_domeVAO == 0) {
    glGenVertexArrays(1, &g_domeVAO);
    glGenBuffers(1, &g_domeVBO);
  }
  glBindVertexArray(g_domeVAO);
  glBindBuffer(GL_ARRAY_BUFFER, g_domeVBO);
  glBufferData(GL_ARRAY_BUFFER, (GLsizei)(verts.size() * sizeof(float)),
               verts.data(), GL_DYNAMIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);

  glm::mat4 dMat = glm::translate(glm::mat4(1), center);
  dMat = glm::scale(dMat, glm::vec3(radius, radius, radius));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(dMat));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, tex, glm::vec2(5.0f, 3.0f));

  glDrawArrays(GL_TRIANGLES, 0, g_domeVCount);

  glm::mat4 inner = glm::translate(glm::mat4(1), center);
  inner = glm::scale(inner,
                     glm::vec3(radius * 0.98f, radius * 0.98f, radius * 0.98f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(inner));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(col * 0.7f));
  glDrawArrays(GL_TRIANGLES, 0, g_domeVCount);

  glBindVertexArray(0);
}

void drawAstronomyTower(GLuint s, glm::vec3 base) {

  const glm::vec3 stone(0.92f, 0.90f, 0.88f);
  const glm::vec3 oldStone(0.80f, 0.78f, 0.74f);
  const glm::vec3 darkWood(0.28f, 0.20f, 0.14f);
  const glm::vec3 iron(0.18f, 0.18f, 0.18f);
  const glm::vec3 brass(0.72f, 0.58f, 0.30f);
  const glm::vec3 slateBlue(0.22f, 0.28f, 0.38f);
  const glm::vec3 chalkboard(0.12f, 0.18f,
                             0.12f); 
  const glm::vec3 chalkWhite(0.90f, 0.90f, 0.90f);

  const float rGround = 22.0f, hGround = 20.0f;
  const float
      rMid = 17.5f,
      hFloor = 25.0f; 
  const int nFloors = 3;
  const float rDeck = 19.0f, hDeck = 6.0f;
  const float rDome = 18.0f;
  const float stairR =
      6.0f; 

  float yGround = 0.0f;
  float yMid = hGround;
  float yDeck = yMid + nFloors * hFloor;
  float yDomeBase = yDeck + hDeck;
  float domeCen = yDomeBase;

  drawCylinder(s, base + glm::vec3(0, yGround, 0), rGround, hGround, stone,
               false, wallTex, glm::vec2(8.0f, 4.0f));

  drawCube(s, base + glm::vec3(0, yGround + 0.1f, 0),
           {rGround * 2.0f, 0.2f, rGround * 2.0f}, glm::vec3(1.0f), false,
           floorTex, glm::vec2(10.0f));

  drawRing(s, base + glm::vec3(0, yGround + hGround, 0), rGround, stone, false,
           stairTex, glm::vec2(4.0f, 0.5f));

  for (int k = 0; k < 4; k++) {
    float a = glm::radians(k * 90.0f + 45.0f);
    drawGothicWindowCylinder(s, base, rGround + 0.1f, yGround + 7.0f, 3.5f,
                             9.0f, a, 3, windowAngle);
  }

  drawCastleDoor(s, base + glm::vec3(-2.2f, yGround, rGround - 0.5f), doorAngle,
                 {2.2f, 9.0f, 1.0f}, false, 0.0f);
  drawCastleDoor(s, base + glm::vec3(2.2f, yGround, rGround - 0.5f), doorAngle,
                 {2.2f, 9.0f, 1.0f}, true, 0.0f);

  for (int k = 0; k < 4; k++) {
    float ba = glm::radians(k * 90.0f + 45.0f);
    float bx = cos(ba) * rGround;
    float bz = sin(ba) * rGround;
    glm::mat4 bm = glm::translate(
        glm::mat4(1), base + glm::vec3(bx, yGround + hGround * 0.5f, bz));
    bm = glm::rotate(bm, ba, glm::vec3(0, 1, 0));
    bm = glm::scale(bm, glm::vec3(3.0f, hGround, 2.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(bm));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(oldStone));
    setTexUniforms(s, wallTex, glm::vec2(0.5f, 2.0f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    drawCone(s, base + glm::vec3(bx, yGround + hGround, bz), 1.5f, 3.5f,
             oldStone, false, roofTex, glm::vec2(1.5f));
  }

  for (int f = 0; f < nFloors; f++) {
    float fy = yMid + f * hFloor;

    int nWin = 6;
    std::vector<float> winAngles;
    for(int k=0; k<nWin; k++) {
        winAngles.push_back(glm::radians(k * (360.0f / nWin) + f * 30.0f));
    }

    drawCylinderGappedRoom(s, base + glm::vec3(0, fy, 0), rMid, hFloor, stone, 
                           wallTex, glm::vec2(6.0f, 6.0f), winAngles, 2.8f, hFloor * 0.45f, 8.5f);

    drawRingFloor(s, base + glm::vec3(0, fy + 0.1f, 0), rMid - 0.2f,
                  glm::vec3(1.0f), false, floorTex, glm::vec2(6.0f));
    drawRing(s, base + glm::vec3(0, fy + hFloor, 0), rMid, stone, false,
             stairTex, glm::vec2(4.0f, 0.4f));

    for (int k = 0; k < nWin; k++) {
      float wa = glm::radians(k * (360.0f / nWin) + f * 30.0f);
      drawGothicWindowCylinder(s, base, rMid + 0.1f, fy + hFloor * 0.45f, 2.8f,
                               8.5f, wa, 3, windowAngle);

      float cba = wa + glm::radians(30.0f);
      for (int p = -25; p <= 25; p++) {
        float pa = cba + glm::radians(p * 0.7f); 
        float ringDist = rMid - 0.25f; 
        glm::vec3 partPos =
            base + glm::vec3(cos(pa) * ringDist, fy + 6.0f, sin(pa) * ringDist);

        glm::mat4 bm = glm::translate(glm::mat4(1), partPos);
        bm = glm::rotate(bm, -pa + glm::radians(90.0f), glm::vec3(0, 1, 0));

        glm::mat4 sbm = glm::scale(bm, glm::vec3(0.22f, 4.5f, 0.1f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                           glm::value_ptr(sbm));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                     glm::value_ptr(chalkboard));
        setTexUniforms(s, 0, glm::vec2(1.0f));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        if (abs(p) < 15 && f < 2) {
          float chalkXOffset = (p / 25.0f); 
          float chalkY = fy + 5.0f + abs(p) * 0.1f;
          drawCube(s, partPos + glm::vec3(0, chalkY - (fy + 6.0f), 0.08f),
                   {0.05f, 0.05f, 0.02f}, {0.9f, 0.9f, 0.9f}, true);
        }

        glm::mat4 fbm = glm::scale(bm, glm::vec3(0.25f, 5.0f, 0.08f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                           glm::value_ptr(fbm));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                     glm::value_ptr(darkWood));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
      }
    }

    for (int l = 0; l < 2; l++) {
      float la = glm::radians(l * 180.0f - 45.0f);
      glm::vec3 lPos = base + glm::vec3(cos(la) * (rMid - 3.0f), fy + 0.15f,
                                        sin(la) * (rMid - 3.0f));
      drawCylinder(s, lPos + glm::vec3(0, 1.0f, 0), 0.15f, 2.0f, iron); 
      drawSphere(s, lPos + glm::vec3(0, 2.2f, 0), 0.4f, brass);         
      if (g_astro_lanterns) {
        drawSphere(s, lPos + glm::vec3(0, 2.2f, 0), 0.35f, {1.0f, 0.9f, 0.2f},
                   true); 
      }
    }

    float dskY = fy + 0.1f;
    glm::vec3 dsk = base + glm::vec3(14.5f, dskY + 0.75f, -2.0f);
    drawCube(s, dsk, {2.2f, 1.5f, 1.2f}, darkWood, false, tableTex,
             glm::vec2(1.0f));
    drawCube(s, dsk + glm::vec3(0, 0.75f, 0), {2.6f, 0.15f, 1.6f}, darkWood,
             false, tableTex, glm::vec2(1.0f));
  }

  drawRingFloor(s, base + glm::vec3(0, yGround + 0.35f, 0), 4.5f, brass, false,
                floorTex, glm::vec2(1.0f));
  for (int c = 0; c < 12; c++) {
    float cA = glm::radians(c * 30.0f);
    glm::mat4 cm = glm::translate(
        glm::mat4(1),
        base + glm::vec3(cos(cA) * 2.0f, yGround + 0.38f, sin(cA) * 2.0f));
    cm = glm::rotate(cm, -cA, glm::vec3(0, 1, 0));
    cm = glm::scale(cm, glm::vec3(4.0f, 0.05f, 0.12f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(cm));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(iron));
    setTexUniforms(s, roofTex, glm::vec2(1.0f, 1.0f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  float pivotY = yDomeBase + rDome * 0.92f; 
  float penLen = pivotY - (yDeck + 2.0f);   
  if (penLen < 5.0f) penLen = 5.0f;          
  float penOmega = sqrt(9.8f / penLen);
  float penTheta = glm::radians(3.0f) * cos(penOmega * g_astro_pendulumTime);
  float penPrec = g_astro_pendulumTime * 0.05f;

  glm::vec3 pivot = base + glm::vec3(0, pivotY, 0);

  float anchorH = (yDomeBase + rDome) - pivotY; 
  drawCylinder(s, pivot + glm::vec3(0, anchorH * 0.5f, 0), 0.25f, anchorH, iron, false,
               roofTex, glm::vec2(1.0f)); 
  drawCylinder(s, pivot, 0.9f, 0.5f, brass, false, roofTex, glm::vec2(1.0f)); 

  glm::mat4 pWire = glm::translate(glm::mat4(1), pivot);
  pWire = glm::rotate(pWire, penPrec, glm::vec3(0, 1, 0));
  pWire = glm::rotate(pWire, penTheta, glm::vec3(0, 0, 1));
  pWire = glm::translate(pWire, glm::vec3(0, -penLen * 0.5f, 0));
  pWire = glm::scale(pWire, glm::vec3(0.04f, penLen, 0.04f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(pWire));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.6f)));
  setTexUniforms(s, roofTex, glm::vec2(1.0f));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 pBob = glm::translate(glm::mat4(1), pivot);
  pBob = glm::rotate(pBob, penPrec, glm::vec3(0, 1, 0));
  pBob = glm::rotate(pBob, penTheta, glm::vec3(0, 0, 1));
  pBob = glm::translate(pBob, glm::vec3(0, -penLen, 0));
  glm::vec3 bPos(pBob[3]);
  drawSphere(s, bPos, 1.0f, brass, false, doorTex, glm::vec2(2.0f));
  drawCone(s, bPos - glm::vec3(0, 1.0f, 0), 0.3f, 0.8f, iron, false, roofTex,
           glm::vec2(1.0f));

  float telY = yMid + hFloor + 0.1f + 1.25f;
  glm::vec3 telDesk =
      base +
      glm::vec3(0, telY, -7.5f); 

  drawCube(s, telDesk + glm::vec3(0, 1.25f, 0), {4.0f, 0.2f, 3.0f}, darkWood,
           false, tableTex, glm::vec2(1.5f, 1.0f));

  drawCube(s, telDesk - glm::vec3(1.6f, 0.0f, 1.1f), {0.25f, 2.5f, 0.25f},
           darkWood, false, tableTex, glm::vec2(0.5f, 1.5f));
  drawCube(s, telDesk - glm::vec3(-1.6f, 0.0f, 1.1f), {0.25f, 2.5f, 0.25f},
           darkWood, false, tableTex, glm::vec2(0.5f, 1.5f));
  drawCube(s, telDesk - glm::vec3(1.6f, 0.0f, -1.1f), {0.25f, 2.5f, 0.25f},
           darkWood, false, tableTex, glm::vec2(0.5f, 1.5f));
  drawCube(s, telDesk - glm::vec3(-1.6f, 0.0f, -1.1f), {0.25f, 2.5f, 0.25f},
           darkWood, false, tableTex, glm::vec2(0.5f, 1.5f));

  glm::vec3 telBase = telDesk + glm::vec3(0, 1.35f, 0);
  drawCylinder(s, telBase, 1.2f, 0.3f, brass, false, roofTex, glm::vec2(1.0f));
  glm::mat4 gb = glm::translate(glm::mat4(1), telBase + glm::vec3(0, 0.4f, 0));
  gb = glm::rotate(gb, g_astro_tellurionTime * 0.2f, glm::vec3(0, 1, 0));
  gb = glm::scale(gb, glm::vec3(1.8f, 0.1f, 1.8f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(gb));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(iron));
  setTexUniforms(s, roofTex, glm::vec2(1.0f));
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);

  glm::vec3 sunPos = telBase + glm::vec3(0, 2.0f, 0);
  drawSphere(s, sunPos, 0.6f, glm::vec3(1.0f, 0.8f, 0.1f), true);

  float earthDist = 1.6f;
  float eAng = g_astro_tellurionTime * 0.7f;
  glm::vec3 earthPos =
      sunPos + glm::vec3(cos(eAng) * earthDist, 0, sin(eAng) * earthDist);
  drawSphere(s, earthPos, 0.35f, glm::vec3(0.2f, 0.4f, 0.8f), false, floorTex,
             glm::vec2(1.0f));

  float moonDist = 0.6f;
  float mAng = g_astro_tellurionTime * 9.0f;
  glm::vec3 moonPos =
      earthPos + glm::vec3(cos(mAng) * moonDist, 0, sin(mAng) * moonDist);
  drawSphere(s, moonPos, 0.1f, glm::vec3(0.7f), false, roofTex,
             glm::vec2(0.5f));

  drawCylinder(s, telBase + glm::vec3(0, 0.5f, 0), 0.3f, 1.5f, brass, false,
               roofTex, glm::vec2(1.0f));

  drawSpiralStaircase(s, base, stairR, yDomeBase - 5.0f, 250,
                      glfwGetTime() * 0.5f, stairTex);

  drawCylinder(s, base + glm::vec3(0, yDeck, 0), rDeck, hDeck, stone, false,
               wallTex, glm::vec2(7.0f, 2.0f));
  drawRingFloor(s, base + glm::vec3(0, yDeck + 0.1f, 0), rDeck - 0.2f,
                glm::vec3(1.0f), false, floorTex, glm::vec2(6.0f));

  drawCylinder(s, base + glm::vec3(0, yDomeBase, 0), rDeck + 0.2f, 2.5f, stone,
               false, wallTex, glm::vec2(6.0f, 0.5f));

  float elev = glm::radians(g_astro_telesElevation);

  for (int i = 0; i < 2; i++) {
    float fa = glm::radians(i * 180.0f + 90.0f);

    glm::vec3 tbl = base + glm::vec3(cos(fa) * 12.0f, yDeck + 0.1f + 0.75f,
                                     sin(fa) * 12.0f);
    drawCube(s, tbl, {2.0f, 1.5f, 1.5f}, darkWood, false, tableTex,
             glm::vec2(1.0f));
    drawCube(s, tbl + glm::vec3(0, 0.75f, 0), {2.4f, 0.15f, 1.8f}, darkWood,
             false, tableTex, glm::vec2(1.0f));

    float ta = fa + glm::radians(20.0f);
    glm::vec3 piv =
        base + glm::vec3(cos(ta) * 11.5f, yDeck + 2.5f, sin(ta) * 11.5f);

    for (int leg = 0; leg < 3; leg++) {
      float la = ta + glm::radians(leg * 120.0f);
      glm::vec3 legBot = piv + glm::vec3(cos(la) * 1.1f, -2.0f, sin(la) * 1.1f);
      glm::vec3 legMid = (piv + legBot) * 0.5f;
      glm::mat4 lm = glm::translate(glm::mat4(1), legMid);
      lm = glm::scale(lm, glm::vec3(0.12f, 2.2f, 0.12f));
      glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                         glm::value_ptr(lm));
      glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                   glm::value_ptr(iron));
      setTexUniforms(s, roofTex, glm::vec2(0.5f, 1.0f));
      glBindVertexArray(cubeVAO);
      glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    drawSphere(s, piv, 0.42f, brass, false, roofTex, glm::vec2(1.0f));

    glm::vec3 smKnob = piv + glm::vec3(0, -0.55f, 0.42f);
    drawCylinder(s, smKnob, 0.1f, 0.3f, brass);

    glm::mat4 sm = glm::translate(glm::mat4(1), piv);
    sm = glm::rotate(sm, -(ta), glm::vec3(0, 1, 0));
    sm = glm::rotate(sm, elev, glm::vec3(0, 0, 1));

    glm::mat4 st1 = glm::scale(glm::translate(sm, glm::vec3(1.6f, 0, 0)),
                               glm::vec3(4.0f, 0.55f, 0.55f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(st1));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.08f, 0.08f, 0.10f)));
    setTexUniforms(s, roofTex, glm::vec2(1.5f, 0.5f));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

    glm::mat4 sDew = glm::scale(glm::translate(sm, glm::vec3(3.8f, 0, 0)),
                                glm::vec3(0.8f, 0.60f, 0.60f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(sDew));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.06f, 0.06f, 0.08f)));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

    glm::mat4 sObj = glm::scale(glm::translate(sm, glm::vec3(4.4f, 0, 0)),
                                glm::vec3(0.18f, 0.62f, 0.62f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(sObj));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(brass));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

    glm::mat4 sFoc = glm::scale(glm::translate(sm, glm::vec3(-0.8f, -0.62f, 0)),
                                glm::vec3(0.55f, 0.38f, 0.32f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(sFoc));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(iron));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

    glm::mat4 seye = glm::scale(glm::translate(sm, glm::vec3(-0.8f, -1.05f, 0)),
                                glm::vec3(0.55f, 0.28f, 0.28f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(seye));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(brass));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
  }

  glm::vec3 tBasePos = base + glm::vec3(0, yDeck + 0.1f, 0);

  drawCylinder(s, tBasePos, 2.2f, 0.35f, iron, false, wallTex,
               glm::vec2(2.0f, 0.5f));

  for (int fi = 0; fi < 3; fi++) {
    float fa = glm::radians(fi * 120.0f + 30.0f);
    drawCylinder(s,
                 tBasePos + glm::vec3(cos(fa) * 1.8f, -0.15f, sin(fa) * 1.8f),
                 0.22f, 0.22f, oldStone);
    drawSphere(s, tBasePos + glm::vec3(cos(fa) * 1.8f, -0.05f, sin(fa) * 1.8f),
               0.18f, brass);
  }

  drawCylinder(s, tBasePos + glm::vec3(0, 0.35f, 0), 0.65f, 3.8f, iron, false,
               wallTex, glm::vec2(1.0f, 2.0f));

  for (int wt = 0; wt < 18; wt++) {
    float wa = glm::radians(wt * 20.0f);
    glm::mat4 wm =
        glm::translate(glm::mat4(1), tBasePos + glm::vec3(cos(wa) * 0.72f, 0.6f,
                                                          sin(wa) * 0.72f));
    wm = glm::scale(wm, glm::vec3(0.12f, 0.28f, 0.12f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(wm));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(brass));
    setTexUniforms(s, roofTex, glm::vec2(1.0f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  drawSphere(s, tBasePos + glm::vec3(0, 4.4f, 0), 0.85f, brass, false, roofTex,
             glm::vec2(2.0f));

  float scanYaw = glm::radians(180.0f);
  if (g_astro_autoScan)
    scanYaw += sin(g_astro_scanAngle) * 0.4f;

  glm::mat4 azMat =
      glm::translate(glm::mat4(1), tBasePos + glm::vec3(0, 4.4f, 0));
  azMat = glm::rotate(azMat, -scanYaw, glm::vec3(0, 1, 0));

  for (int fa = -1; fa <= 1; fa += 2) {
    glm::mat4 fkM = glm::translate(azMat, glm::vec3(0, 0, fa * 2.2f));
    glm::mat4 fkS = glm::scale(fkM, glm::vec3(0.55f, 4.0f, 0.55f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(fkS));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(iron));
    setTexUniforms(s, wallTex, glm::vec2(0.5f, 2.0f));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

    glm::mat4 fkCap = glm::translate(azMat, glm::vec3(0, 4.0f, fa * 2.2f));
    glm::mat4 fkCS = glm::scale(fkCap, glm::vec3(0.75f, 0.45f, 0.75f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(fkCS));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(brass));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
  }

  glm::vec3 gPiv = glm::vec3(azMat * glm::vec4(0, 4.2f, 0, 1));
  glm::mat4 gm = glm::translate(azMat, glm::vec3(0, 4.2f, 0));
  gm = glm::rotate(gm, elev, glm::vec3(0, 0, 1));

  glm::mat4 gt1 = glm::translate(gm, glm::vec3(3.5f, 0, 0));
  gt1 = glm::scale(gt1, glm::vec3(9.0f, 1.55f, 1.55f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(gt1));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.92f, 0.92f, 0.90f)));
  setTexUniforms(s, roofTex, glm::vec2(3.5f, 1.0f));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 dewSh = glm::translate(gm, glm::vec3(8.5f, 0, 0));
  dewSh = glm::scale(dewSh, glm::vec3(2.5f, 1.72f, 1.72f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(dewSh));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.08f, 0.08f, 0.08f)));
  setTexUniforms(s, roofTex, glm::vec2(1.0f));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 objCell = glm::translate(gm, glm::vec3(9.85f, 0, 0));
  objCell = glm::scale(objCell, glm::vec3(0.25f, 1.78f, 1.78f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(objCell));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(brass));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 lensDisc = glm::translate(gm, glm::vec3(9.9f, 0, 0));
  lensDisc = glm::scale(lensDisc, glm::vec3(0.08f, 1.5f, 1.5f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(lensDisc));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.15f, 0.22f, 0.45f)));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  for (float rx : {2.2f, 5.8f}) {
    glm::mat4 ring = glm::translate(gm, glm::vec3(rx, 0, 0));
    ring = glm::scale(ring, glm::vec3(0.35f, 1.85f, 1.85f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(ring));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(brass));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

    glm::mat4 bolt = glm::translate(ring, glm::vec3(0, 0.85f, 0));
    bolt = glm::scale(bolt, glm::vec3(1.0f, 0.35f, 0.35f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(bolt));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(iron));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  glm::mat4 focHouse = glm::translate(gm, glm::vec3(-1.6f, 0, 0));
  focHouse = glm::scale(focHouse, glm::vec3(1.4f, 0.72f, 0.72f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(focHouse));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(iron));
  setTexUniforms(s, wallTex, glm::vec2(1.0f));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 drawTube = glm::translate(gm, glm::vec3(-2.5f, -0.12f, 0));
  drawTube = glm::scale(drawTube, glm::vec3(0.9f, 0.42f, 0.42f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(drawTube));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(oldStone));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 fKnob = glm::translate(gm, glm::vec3(-2.0f, -0.82f, 0));
  fKnob = glm::scale(fKnob, glm::vec3(0.28f, 0.28f, 0.55f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(fKnob));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(brass));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 eyeBarrel = glm::translate(gm, glm::vec3(-3.1f, -0.12f, 0));
  eyeBarrel = glm::scale(eyeBarrel, glm::vec3(0.5f, 0.28f, 0.28f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(eyeBarrel));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(brass));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 eyeLens = glm::translate(gm, glm::vec3(-3.4f, -0.12f, 0));
  eyeLens = glm::scale(eyeLens, glm::vec3(0.08f, 0.22f, 0.22f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(eyeLens));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.05f, 0.08f, 0.15f)));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 fsMat = glm::translate(gm, glm::vec3(4.5f, 1.7f, 0));

  glm::mat4 fsBody = glm::scale(fsMat, glm::vec3(4.0f, 0.38f, 0.38f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(fsBody));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.15f, 0.15f, 0.15f)));
  setTexUniforms(s, roofTex, glm::vec2(1.5f, 0.5f));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 fsObj = glm::scale(glm::translate(fsMat, glm::vec3(2.2f, 0, 0)),
                               glm::vec3(0.22f, 0.46f, 0.46f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(fsObj));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(brass));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  for (float bx : {3.5f, 5.5f}) {
    glm::mat4 fb = glm::translate(gm, glm::vec3(bx, 0.85f, 0));
    fb = glm::scale(fb, glm::vec3(0.12f, 1.8f, 0.12f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(fb));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(iron));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  glm::mat4 cwShaft = glm::translate(gm, glm::vec3(-3.8f, 0, 0));
  cwShaft = glm::scale(cwShaft, glm::vec3(4.5f, 0.35f, 0.35f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(cwShaft));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(iron));
  setTexUniforms(s, wallTex, glm::vec2(2.0f, 0.5f));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 cwDisk = glm::translate(gm, glm::vec3(-6.8f, 0, 0));
  cwDisk = glm::scale(cwDisk, glm::vec3(0.85f, 1.5f, 1.5f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(cwDisk));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.22f, 0.22f, 0.22f)));
  glBindVertexArray(cylinderVAO);
  glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);

  glm::mat4 cwScrew = glm::translate(gm, glm::vec3(-6.8f, -1.55f, 0));
  cwScrew = glm::scale(cwScrew, glm::vec3(0.15f, 0.35f, 0.15f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(cwScrew));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(brass));
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);

  for (float cpx : {0.0f}) {
    glm::mat4 sc1 = glm::translate(azMat, glm::vec3(cpx, 1.5f, 2.2f));
    sc1 = glm::scale(sc1, glm::vec3(0.12f, 1.4f, 1.4f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(sc1));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(brass));
    setTexUniforms(s, clockTex, glm::vec2(1.0f));
    glBindVertexArray(cylinderVAO);
    glDrawArrays(GL_TRIANGLES, 0, cylinderVerticesCount);
  }

  float slitFaceAngle = g_astro_domeAngle + glm::radians(90.0f);
  drawDomeWithSlit(s, base + glm::vec3(0, yDomeBase, 0), rDome, slitFaceAngle,
                   g_astro_slitOpen,
                   180.0f, 
                   slateBlue, roofTex);

  float shutterBase = g_astro_slitOpen ? 92.0f : 3.0f;
  for (int side = -1; side <= 1; side += 2) {
    float shutAng = slitFaceAngle + glm::radians((float)side * shutterBase);
    glm::mat4 sm =
        glm::translate(glm::mat4(1), base + glm::vec3(0, yDomeBase, 0));
    sm = glm::rotate(sm, shutAng, glm::vec3(0, 1, 0));
    sm = glm::scale(sm, glm::vec3(3.0f, rDome * 0.96f, 2.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(sm));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(iron));
    setTexUniforms(s, roofTex, glm::vec2(1.0f));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  for (int side = -1; side <= 1; side += 2) {
    float railAng = slitFaceAngle + glm::radians((float)side * 44.5f);
    glm::mat4 rm =
        glm::translate(glm::mat4(1), base + glm::vec3(0, yDomeBase, 0));
    rm = glm::rotate(rm, railAng, glm::vec3(0, 1, 0));
    rm = glm::scale(rm, glm::vec3(0.55f, rDome * 1.02f, 0.55f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(rm));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.40f, 0.36f, 0.28f)));
    setTexUniforms(s, roofTex, glm::vec2(1.0f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  {
    const int nCtrl = 24;        
    const float railR = rDeck + 0.35f;
    const float railY = yDomeBase + 2.7f; 
    std::vector<glm::vec3> railCtrl(nCtrl + 4); 
    for (int i = 0; i < nCtrl; i++) {
      float a = glm::radians(i * 360.0f / nCtrl);
      railCtrl[i + 2] = base + glm::vec3(cosf(a) * railR, railY, sinf(a) * railR);
    }

    railCtrl[0]         = railCtrl[nCtrl];
    railCtrl[1]         = railCtrl[nCtrl + 1];
    railCtrl[nCtrl + 2] = railCtrl[2];
    railCtrl[nCtrl + 3] = railCtrl[3];

    const int sPerSeg = 8;
    const glm::vec3 brassCol(0.72f, 0.58f, 0.30f);
    for (int i = 1; i <= nCtrl; i++) {
      glm::vec3 p0 = railCtrl[i - 1];
      glm::vec3 p1 = railCtrl[i];
      glm::vec3 p2 = railCtrl[i + 1];
      glm::vec3 p3 = railCtrl[i + 2];
      for (int j = 0; j < sPerSeg; j++) {
        float t0 = (float)j / sPerSeg;
        float t1 = (float)(j + 1) / sPerSeg;
        glm::vec3 a = evalCatmullRom(t0, p0, p1, p2, p3);
        glm::vec3 b = evalCatmullRom(t1, p0, p1, p2, p3);
        glm::vec3 mid = (a + b) * 0.5f;
        float segLen = glm::length(b - a);
        glm::vec3 tang = glm::normalize(b - a);
        float yaw = atan2f(tang.z, tang.x);

        glm::mat4 rm = glm::translate(glm::mat4(1.0f), mid);
        rm = glm::rotate(rm, -yaw, glm::vec3(0, 1, 0));
        rm = glm::scale(rm, glm::vec3(segLen * 1.05f, 0.22f, 0.22f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                           glm::value_ptr(rm));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                     glm::value_ptr(brassCol));
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
        setTexUniforms(s, roofTex, glm::vec2(1.0f));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
      }
    }

    for (int i = 0; i < nCtrl; i++) {
      float a = glm::radians(i * 360.0f / nCtrl);
      glm::vec3 bPos = base + glm::vec3(cosf(a) * railR, yDomeBase + 0.5f,
                                        sinf(a) * railR);
      drawCylinder(s, bPos, 0.12f, 2.25f, brassCol, false, roofTex,
                   glm::vec2(0.5f, 1.0f));
    }
  }

  float finTopY = yDomeBase + rDome - 2.5f;
  drawCone(s, base + glm::vec3(0, finTopY + 1.5f, 0), 0.8f, 3.0f, oldStone);
  drawSphere(s, base + glm::vec3(0, finTopY + 3.0f, 0), 0.6f, brass);

  glm::vec3 amBase = base + glm::vec3(0, finTopY + 3.0f, 0);
  drawCylinder(s, amBase, 0.15f, 1.5f, iron);

  glm::mat4 wRot = glm::translate(glm::mat4(1), amBase + glm::vec3(0, 1.5f, 0));
  wRot = glm::rotate(wRot, -g_astro_windAngle, glm::vec3(0, 1, 0));
  for (int i = 0; i < 2; i++) {
    glm::mat4 am =
        glm::rotate(wRot, glm::radians((float)i * 90.0f), glm::vec3(0, 1, 0));
    am = glm::scale(am, glm::vec3(3.5f, 0.15f, 0.15f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(am));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(iron));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }
  for (int c = 0; c < 4; c++) {
    float ca = glm::radians(c * 90.0f) - g_astro_windAngle;
    glm::vec3 cp = amBase + glm::vec3(0, 2.0f, 0) +
                   glm::vec3(cos(ca) * 1.7f, 0, sin(ca) * 1.7f);
    drawSphere(s, cp, 0.35f, brass);
  }
}

struct Cutout { float x, w, bottom, top; };
static void drawWallWithCutouts(GLuint s, glm::vec3 centerPos, float wWall, float hWall, float dWall, bool rot90, std::vector<Cutout> cutouts, glm::vec3 col, GLuint tex, GLuint inTex) {
    std::sort(cutouts.begin(), cutouts.end(), [](const Cutout& a, const Cutout& b) { return a.x < b.x; });
    float startX = -wWall * 0.5f;

    auto drawSplitPart = [&](glm::vec3 off, glm::vec3 dims, glm::vec2 uv) {
        float halfD = dims.z * 0.5f;
        glm::vec3 outSgn = rot90 ? glm::vec3(-1, 0, 0) : glm::vec3(0, 0, 1);
        glm::vec3 inSgn  = rot90 ? glm::vec3(1, 0, 0) : glm::vec3(0, 0, -1);

        glm::vec3 szOut = rot90 ? glm::vec3(halfD, dims.y, dims.x) : glm::vec3(dims.x, dims.y, halfD);
        glm::vec3 szIn  = rot90 ? glm::vec3(halfD, dims.y, dims.x) : glm::vec3(dims.x, dims.y, halfD);

        drawCube(s, centerPos + off + outSgn * (halfD * 0.5f), szOut, col, false, tex, uv);
        drawCube(s, centerPos + off + inSgn  * (halfD * 0.5f), szIn,  col, false, inTex, uv);
    };

    for (auto& c : cutouts) {
        float leftEdge = c.x - c.w * 0.5f;
        float pW = leftEdge - startX;
        if (pW > 0.05f) { 
            glm::vec3 off = rot90 ? glm::vec3(0, hWall*0.5f, startX + pW*0.5f) : glm::vec3(startX + pW*0.5f, hWall*0.5f, 0);
            drawSplitPart(off, {pW, hWall, dWall}, glm::vec2(pW*0.07f, hWall*0.16f));
        }
        if (c.bottom > 0.05f) { 
            glm::vec3 off = rot90 ? glm::vec3(0, c.bottom*0.5f, c.x) : glm::vec3(c.x, c.bottom*0.5f, 0);
            drawSplitPart(off, {c.w, c.bottom, dWall}, glm::vec2(c.w*0.07f, c.bottom*0.16f));
        }
        if (hWall - c.top > 0.05f) { 
            float dH = hWall - c.top;
            glm::vec3 off = rot90 ? glm::vec3(0, c.top + dH*0.5f, c.x) : glm::vec3(c.x, c.top + dH*0.5f, 0);
            drawSplitPart(off, {c.w, dH, dWall}, glm::vec2(c.w*0.07f, dH*0.16f));
        }
        startX = c.x + c.w * 0.5f;
    }
    float pW = wWall * 0.5f - startX;
    if (pW > 0.05f) { 
        glm::vec3 off = rot90 ? glm::vec3(0, hWall*0.5f, startX + pW*0.5f) : glm::vec3(startX + pW*0.5f, hWall*0.5f, 0);
        drawSplitPart(off, {pW, hWall, dWall}, glm::vec2(pW*0.07f, hWall*0.16f));
    }
}

void drawLibraryInterior(GLuint s, glm::vec3 basePos, float width, float height,
                         float length) {
  glm::vec3 wt(0.92f, 0.88f, 0.82f);
  glm::vec3 woodOnTex(1.0f, 1.0f, 1.0f);

  float wallT = 1.0f;

  drawCube(s, basePos + glm::vec3(-width*0.5f + wallT*0.5f, height*0.5f, 0),
           {wallT, height, length}, wt, false, wallTex, glm::vec2(length*0.07f, height*0.16f));
  drawCube(s, basePos + glm::vec3(width*0.5f - wallT*0.5f, height*0.5f, 0),
           {wallT, height, length}, wt, false, wallTex, glm::vec2(length*0.07f, height*0.16f));
  drawCube(s, basePos + glm::vec3(0, height + 0.55f, 0),
           {width + 1.2f, 1.1f, length + 1.2f}, woodOnTex, false, tableTex,
           glm::vec2(5.0f, 0.45f));
  float roofH = height * 0.34f;
  drawPyramid(s, basePos + glm::vec3(0, height + 1.10f, 0),
              {width + 2.5f, roofH, length + 2.5f},
              glm::vec3(0.88f, 0.86f, 0.9f), roofTex,
              glm::vec2((width + length) * 0.07f, roofH * 0.22f));

  drawCube(s, basePos + glm::vec3(0, 0.55f, 0),
           {width * 0.97f, 1.1f, length * 0.97f}, glm::vec3(1.0f), false,
           floorTex, glm::vec2(width * 0.12f, length * 0.12f));
  drawCube(s, basePos + glm::vec3(0, height - 0.55f, 0),
           {width * 0.94f, 1.05f, length * 0.94f}, wt, false, insideTex,
           glm::vec2(length * 0.1f, width * 0.1f));

  float wyWin = height * 0.38f;
  float winH = 11.0f;
  float winW = 6.0f;
  float winBot = wyWin * 0.95f - winH * 0.5f;
  float winTop = wyWin * 0.95f + winH * 0.5f;

  std::vector<Cutout> frontCutouts;
  for (float wx = -width * 0.5f + 8.0f; wx < width * 0.5f - 6.0f; wx += 10.0f) {
    frontCutouts.push_back({wx, winW, winBot, winTop});
    drawGothicWindow(s, basePos + glm::vec3(wx, wyWin * 0.95f, -length * 0.5f), winW,
                     winH, 2.8f, 180.0f, windowAngle);
  }

  drawWallWithCutouts(s, basePos + glm::vec3(0, 0, -length*0.5f + wallT*0.5f), width - 2.0f*wallT, height, wallT, false, frontCutouts, wt, wallTex, insideTex);

  float doorHalfW = 3.2f;
  float doorH = 14.0f;
  float zDoor = length * 0.5f;

  std::vector<Cutout> backCutouts;
  backCutouts.push_back({0.0f, doorHalfW * 2.0f, 0.0f, doorH}); 

  for (float wx : {-10.0f, 10.0f}) {
    backCutouts.push_back({wx, winW, winBot, winTop});
    drawGothicWindow(s, basePos + glm::vec3(wx, wyWin * 0.95f, length * 0.5f), winW,
                     winH, 2.8f, 0.0f, windowAngle);
  }

  drawWallWithCutouts(s, basePos + glm::vec3(0, 0, length*0.5f - wallT*0.5f), width - 2.0f*wallT, height, wallT, false, backCutouts, wt, wallTex, insideTex);

  drawCastleDoor(s, basePos + glm::vec3(-doorHalfW, 0.0f, zDoor), backDoorAngle,
                 {doorHalfW * 2.0f, doorH, 1.2f}, false, 0.0f);
  drawCastleDoor(s, basePos + glm::vec3(doorHalfW, 0.0f, zDoor), backDoorAngle,
                 {doorHalfW * 2.0f, doorH, 1.2f}, true, 0.0f);

  float shelfH = height - 6.0f;
  float r = width * 0.5f;

  const float shelfInset = 0.68f;
  const float shelfHalfW = 1.72f;
  const float shelfCxL = -r + shelfInset + shelfHalfW;
  const float shelfCxR = r - shelfInset - shelfHalfW;

  auto leatherPalette = [](float u) -> glm::vec3 {
    static const glm::vec3 pal[6] = {
        {0.38f, 0.12f, 0.10f}, {0.12f, 0.22f, 0.14f}, {0.14f, 0.16f, 0.38f},
        {0.42f, 0.30f, 0.14f}, {0.22f, 0.18f, 0.18f}, {0.35f, 0.14f, 0.12f}};
    int k = (int)floor(fmod((double)fabs(u) * 13.7 + 100.0, 6.0));
    if (k < 0)
      k += 6;
    if (k > 5)
      k = 5;
    return pal[k];
  };
  auto drawBookLeft = [&](float z, float yShelf, glm::vec3 cov, glm::vec3 pg) {
    float h = 0.72f + fmod(z * 1.17f + yShelf * 2.3f, 0.38f);
    float dep = 0.26f + fmod(z * 2.1f, 0.14f);
    float zW = 0.34f + fmod(yShelf * 1.9f, 0.12f);
    float xSp = -r + 0.62f;
    float yc = yShelf + 0.11f + h * 0.5f;
    drawCube(s, basePos + glm::vec3(xSp + 0.055f, yc, z),
             {0.10f, h * 0.98f, zW * 0.96f},
             cov * glm::vec3(0.48f, 1.0f, 0.95f));
    drawCube(s, basePos + glm::vec3(xSp + 0.11f + dep * 0.48f, yc, z),
             {dep * 0.92f, h * 0.97f, zW}, cov);
    drawCube(s,
             basePos + glm::vec3(xSp + 0.11f + dep * 0.62f, yc + h * 0.28f, z),
             {dep * 0.42f, h * 0.14f, zW * 0.86f}, pg);
  };
  auto drawBookRight = [&](float z, float yShelf, glm::vec3 cov, glm::vec3 pg) {
    float h = 0.72f + fmod(z * 1.23f + yShelf * 2.1f, 0.38f);
    float dep = 0.26f + fmod(z * 2.0f, 0.14f);
    float zW = 0.34f + fmod(yShelf * 1.85f, 0.12f);
    float xSp = r - 0.62f;
    float yc = yShelf + 0.11f + h * 0.5f;
    drawCube(s, basePos + glm::vec3(xSp - 0.055f, yc, z),
             {0.10f, h * 0.98f, zW * 0.96f},
             cov * glm::vec3(0.48f, 1.0f, 0.95f));
    drawCube(s, basePos + glm::vec3(xSp - 0.11f - dep * 0.48f, yc, z),
             {dep * 0.92f, h * 0.97f, zW}, cov);
    drawCube(s,
             basePos + glm::vec3(xSp - 0.11f - dep * 0.62f, yc + h * 0.28f, z),
             {dep * 0.42f, h * 0.14f, zW * 0.86f}, pg);
  };
  const glm::vec3 pageC(0.93f, 0.90f, 0.82f);

  for (float zz = -length * 0.5f + 4.0f; zz < length * 0.5f - 3.0f;
       zz += 5.0f) {
    drawCube(s,
             basePos + glm::vec3(-r + shelfInset * 0.5f + 0.22f,
                                 shelfH * 0.5f + 1.0f, zz),
             {0.55f, shelfH, 5.05f}, woodOnTex, false, tableTex,
             glm::vec2(1.2f, 2.8f));
    drawCube(s,
             basePos + glm::vec3(r - shelfInset * 0.5f - 0.22f,
                                 shelfH * 0.5f + 1.0f, zz),
             {0.55f, shelfH, 5.05f}, woodOnTex, false, tableTex,
             glm::vec2(1.2f, 2.8f));
    drawCube(s, basePos + glm::vec3(shelfCxL, shelfH * 0.5f + 1.0f, zz - 2.5f),
             {shelfHalfW * 2.0f - 0.15f, shelfH, 0.4f}, woodOnTex, false,
             tableTex, glm::vec2(1.2f, 2.8f));
    drawCube(s, basePos + glm::vec3(shelfCxR, shelfH * 0.5f + 1.0f, zz - 2.5f),
             {shelfHalfW * 2.0f - 0.15f, shelfH, 0.4f}, woodOnTex, false,
             tableTex, glm::vec2(1.2f, 2.8f));
    for (float sy = 2.0f; sy < shelfH; sy += 2.05f) {
      drawCube(s, basePos + glm::vec3(shelfCxL, sy, zz),
               {shelfHalfW * 2.0f, 0.2f, 5.15f}, glm::vec3(0.45f, 0.28f, 0.18f),
               false, tableTex, glm::vec2(2.0f, 0.15f));
      drawCube(s, basePos + glm::vec3(shelfCxR, sy, zz),
               {shelfHalfW * 2.0f, 0.2f, 5.15f}, glm::vec3(0.42f, 0.26f, 0.17f),
               false, tableTex, glm::vec2(2.0f, 0.15f));
      for (int bi = 0; bi < 13; bi++) {
        float bz = zz - 2.42f + bi * 0.38f;
        float u = zz * 0.09f + sy * 0.13f + bi * 0.27f;
        glm::vec3 cov = leatherPalette(u);
        drawBookLeft(bz, sy, cov, pageC);
        cov = leatherPalette(u + 1.7f);
        drawBookRight(bz, sy, cov, pageC);
      }
    }
  }

  auto chairFaceX = [&](glm::vec3 seatCenter, float faceSign) {
    glm::vec3 ch = chairTex ? glm::vec3(1.0f) : glm::vec3(0.55f, 0.45f, 0.38f);
    float syc = seatCenter.y;

    drawCube(s, seatCenter, {1.1f, 0.38f, 1.1f}, ch, false, chairTex,
             glm::vec2(0.85f, 0.85f));

    drawCube(s, seatCenter + glm::vec3(faceSign * 0.52f, 0.5f, 0.0f),
             {0.15f, 1.3f, 1.1f}, ch, false, chairTex, glm::vec2(1.0f, 0.9f));

    float floorY = 1.1f;
    float seatBottomY = 2.05f - 0.19f;
    float legH = seatBottomY - floorY;
    float legCY = (floorY + seatBottomY) * 0.5f;

    drawCube(s, glm::vec3(seatCenter.x - 0.42f, basePos.y + legCY, seatCenter.z - 0.42f), {0.11f, legH, 0.11f},
             ch, false, chairTex, glm::vec2(0.12f, 0.6f));
    drawCube(s, glm::vec3(seatCenter.x + 0.42f, basePos.y + legCY, seatCenter.z - 0.42f), {0.11f, legH, 0.11f},
             ch, false, chairTex, glm::vec2(0.12f, 0.6f));
    drawCube(s, glm::vec3(seatCenter.x - 0.42f, basePos.y + legCY, seatCenter.z + 0.42f), {0.11f, legH, 0.11f},
             ch, false, chairTex, glm::vec2(0.12f, 0.6f));
    drawCube(s, glm::vec3(seatCenter.x + 0.42f, basePos.y + legCY, seatCenter.z + 0.42f), {0.11f, legH, 0.11f},
             ch, false, chairTex, glm::vec2(0.12f, 0.6f));
  };

  glm::vec3 tblTint = tableTex ? glm::vec3(1.0f) : glm::vec3(0.45f, 0.3f, 0.2f);

  for (float tz = -length * 0.5f + 9.0f; tz < length * 0.5f - 16.0f;
       tz += 18.0f) {
    for (float tx : {-6.0f, 6.0f}) {
      drawCube(s, basePos + glm::vec3(tx, 3.6f, tz), {5.0f, 0.45f, 9.0f},
               tblTint, false, tableTex, glm::vec2(1.0f, 2.0f));
      drawCube(s, basePos + glm::vec3(tx - 1.8f, 1.85f, tz - 3.5f),
               {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex,
               glm::vec2(0.15f, 1.8f));
      drawCube(s, basePos + glm::vec3(tx + 1.8f, 1.85f, tz - 3.5f),
               {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex,
               glm::vec2(0.15f, 1.8f));
      drawCube(s, basePos + glm::vec3(tx - 1.8f, 1.85f, tz + 3.5f),
               {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex,
               glm::vec2(0.15f, 1.8f));
      drawCube(s, basePos + glm::vec3(tx + 1.8f, 1.85f, tz + 3.5f),
               {0.7f, 3.6f, 0.7f}, tblTint, false, tableTex,
               glm::vec2(0.15f, 1.8f));

      {
        glm::vec3 covO(0.32f, 0.14f, 0.12f), pg(0.93f, 0.90f, 0.82f);
        drawCube(s, basePos + glm::vec3(tx - 1.1f, 3.90f, tz + 0.4f),
                 {0.09f, 0.28f, 1.85f}, covO * glm::vec3(0.5f, 1.0f, 1.0f));
        drawCube(s, basePos + glm::vec3(tx - 0.85f, 3.90f, tz + 0.4f),
                 {0.38f, 0.26f, 1.9f}, covO);
        drawCube(s, basePos + glm::vec3(tx - 0.78f, 3.96f, tz + 0.4f),
                 {0.22f, 0.08f, 1.75f}, pg);
        drawCube(s, basePos + glm::vec3(tx + 0.55f, 3.91f, tz - 0.5f),
                 {0.08f, 0.26f, 1.4f}, covO * glm::vec3(0.5f, 1.0f, 1.0f));
        drawCube(s, basePos + glm::vec3(tx + 0.72f, 3.91f, tz - 0.5f),
                 {0.32f, 0.24f, 1.45f}, covO);
        drawCube(s, basePos + glm::vec3(tx + 0.78f, 3.97f, tz - 0.5f),
                 {0.18f, 0.07f, 1.32f}, pg);
      }

      drawCandle(s, basePos + glm::vec3(tx, 4.3f, tz), 0.8f);

      chairFaceX(basePos + glm::vec3(tx - 3.2f, 2.05f, tz - 2.0f), -1.0f);
      chairFaceX(basePos + glm::vec3(tx - 3.2f, 2.05f, tz + 0.0f), -1.0f);
      chairFaceX(basePos + glm::vec3(tx - 3.2f, 2.05f, tz + 2.0f), -1.0f);
      chairFaceX(basePos + glm::vec3(tx + 3.2f, 2.05f, tz - 2.0f), 1.0f);
      chairFaceX(basePos + glm::vec3(tx + 3.2f, 2.05f, tz + 0.0f), 1.0f);
      chairFaceX(basePos + glm::vec3(tx + 3.2f, 2.05f, tz + 2.0f), 1.0f);
    }
  }

  if (g_libBookFloat) {
    float t_book = (float)glfwGetTime();

    float bobY  = 2.5f * sinf(t_book * 1.4f);
    glm::vec3 bookWorld = basePos + glm::vec3(0, height * 0.35f + bobY, 0);

    drawSphere(s, bookWorld, 2.2f, glm::vec3(0.35f, 0.45f, 1.0f), true);

    glm::mat4 bRot = glm::translate(glm::mat4(1.0f), bookWorld);
    bRot = glm::rotate(bRot, g_libBookAngle, glm::vec3(0, 1, 0));       
    bRot = glm::rotate(bRot, glm::radians(20.0f), glm::vec3(1, 0, 0)); 

    auto drawBookPart = [&](glm::mat4 parent, glm::vec3 offset, glm::vec3 sc, glm::vec3 col) {
      glm::mat4 m = glm::translate(parent, offset);
      m = glm::scale(m, sc);
      glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(m));
      glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(col));
      glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
      setTexUniforms(s, wallTex, glm::vec2(1.0f));
      glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
    };

    drawBookPart(bRot, {-0.7f, 0, 0}, {0.14f, 1.5f, 1.1f}, glm::vec3(0.52f, 0.07f, 0.07f));

    drawBookPart(bRot, { 0.7f, 0, 0}, {0.14f, 1.5f, 1.1f}, glm::vec3(0.52f, 0.07f, 0.07f));

    drawBookPart(bRot, {0, 0, 0}, {1.1f, 1.42f, 1.02f}, glm::vec3(0.94f, 0.91f, 0.84f));

    drawBookPart(bRot, {-0.62f, 0, 0}, {0.04f, 1.45f, 1.0f}, glm::vec3(0.9f, 0.75f, 0.2f));

    glm::mat4 fanL = glm::translate(bRot, glm::vec3(-0.5f, 0.75f, 0));
    fanL = glm::rotate(fanL, glm::radians(-25.0f), glm::vec3(1, 0, 0));
    fanL = glm::scale(fanL, glm::vec3(0.6f, 0.04f, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(fanL));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(glm::vec3(0.97f, 0.95f, 0.88f)));
    setTexUniforms(s, windowTex, glm::vec2(1.5f, 1.0f));
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);

    glm::mat4 fanR = glm::translate(bRot, glm::vec3(0.5f, 0.75f, 0));
    fanR = glm::rotate(fanR, glm::radians(25.0f), glm::vec3(1, 0, 0));
    fanR = glm::scale(fanR, glm::vec3(0.6f, 0.04f, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE, glm::value_ptr(fanR));
    glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36);
  }
}

void drawClassroomWingInterior(GLuint s, glm::vec3 basePos, float width,
                               float height, float length) {
  float ax = width * 0.5f;
  float az = length * 0.5f;
  glm::vec3 wt(0.80f, 0.75f, 0.70f);
  glm::vec3 woodOn(1.0f, 1.0f, 1.0f);

  glm::vec3 inTint(0.58f, 0.50f, 0.45f);
  GLuint wTex = (wingStoneMidTex != 0) ? wingStoneMidTex : wallTex;

  float wallT = 1.0f;
  float wyWin = height * 0.55f;
  float winW = 3.8f;
  float winH = 7.5f;
  float winBot = wyWin - winH * 0.5f;
  float winTop = wyWin + winH * 0.5f;

  std::vector<Cutout> sideCutouts;
  for (float zz = -az + 7.0f; zz < az - 5.0f; zz += 11.0f) {
    sideCutouts.push_back({zz, winW, winBot, winTop});
  }

  drawWallWithCutouts(s, basePos + glm::vec3(-ax + wallT*0.5f, 0, 0), length, height, wallT, true, sideCutouts, wt, wTex, insideTex);

  drawWallWithCutouts(s, basePos + glm::vec3(ax - wallT*0.5f, 0, 0), length, height, wallT, true, sideCutouts, wt, wTex, insideTex);

  drawCube(s, basePos + glm::vec3(0, height*0.5f, -az + wallT*0.5f), {width - 2.0f*wallT, height, wallT}, wt, false, wTex, glm::vec2((width - 2.0f*wallT)*0.07f, height*0.16f));

  float doorW = 3.2f;
  float doorH = 9.5f; 
  float exitDoorH = 12.0f;

  std::vector<Cutout> backCutouts;
  backCutouts.push_back({0.0f, doorW * 2.0f, 0.0f, exitDoorH}); 

  drawWallWithCutouts(s, basePos + glm::vec3(0, 0, az - wallT*0.5f), width - 2.0f*wallT, height, wallT, false, backCutouts, wt, wTex, insideTex);
  drawCube(s, basePos + glm::vec3(0, height + 0.55f, 0),
           {width + 1.0f, 1.05f, length + 1.0f}, woodOn, false, tableTex,
           glm::vec2(4.0f, 0.4f));
  float roofH = height * 0.32f;
  drawPyramid(s, basePos + glm::vec3(0, height + 1.12f, 0),
              {width + 2.2f, roofH, length + 2.2f},
              glm::vec3(0.82f, 0.80f, 0.84f), roofTex,
              glm::vec2((width + length) * 0.07f, roofH * 0.22f));

  drawCube(s, basePos + glm::vec3(0, 0.55f, 0),
           {width * 0.97f, 1.1f, length * 0.97f},
           glm::vec3(0.82f, 0.72f, 0.58f), false, floorTex,
           glm::vec2(width * 0.11f, length * 0.11f));
  drawCube(s, basePos + glm::vec3(0, height - 0.55f, 0),
           {width * 0.94f, 1.05f, length * 0.94f},
           glm::vec3(0.40f, 0.35f, 0.30f), false, insideTex,
           glm::vec2(length * 0.1f, width * 0.1f));

  float corridorHW = 2.2f;
  float corrWallH = height - 1.5f;
  float corrWallY = 1.0f + corrWallH * 0.5f;

  float doorStep = (length > 30.0f) ? length / floor(length / 12.0f) : 12.0f;
  float lastWallEnd = -az + 1.0f; 

  for (float dz = -az + doorStep * 0.5f; dz < az - 1.0f; dz += doorStep) {

    float doorStart = dz - doorW * 0.5f;
    float solidLen = doorStart - lastWallEnd;

    if (solidLen > 0.05f) {
      float segC = lastWallEnd + solidLen * 0.5f;
      drawCube(s, basePos + glm::vec3(-corridorHW, corrWallY, segC),
               {0.45f, corrWallH, solidLen}, inTint, false, insideTex,
               glm::vec2(solidLen * 0.08f, corrWallH * 0.08f));
      drawCube(s, basePos + glm::vec3(corridorHW, corrWallY, segC),
               {0.45f, corrWallH, solidLen}, inTint, false, insideTex,
               glm::vec2(solidLen * 0.08f, corrWallH * 0.08f));
    }

    lastWallEnd = dz + doorW * 0.5f; 

    float wallTop = 1.0f + corrWallH;
    float lintelH = wallTop - doorH;
    float lintelY = doorH + lintelH * 0.5f;

    drawCube(s, basePos + glm::vec3(-corridorHW, lintelY, dz),
             {0.46f, lintelH, doorW + 0.6f}, inTint, false, insideTex,
             glm::vec2(0.4f, 0.6f));
    drawCube(s, basePos + glm::vec3(corridorHW, lintelY, dz),
             {0.46f, lintelH, doorW + 0.6f}, inTint, false, insideTex,
             glm::vec2(0.4f, 0.6f));

    {
      float leafW = doorW * 0.5f;
      float dt = 0.55f;

      drawCastleDoor(s, basePos + glm::vec3(-corridorHW, 0.0f, dz - leafW),
                     backDoorAngle, {leafW, doorH, dt}, false, -90.0f);
      drawCastleDoor(s, basePos + glm::vec3(-corridorHW, 0.0f, dz + leafW),
                     backDoorAngle, {leafW, doorH, dt}, true, -90.0f);

      drawCastleDoor(s, basePos + glm::vec3(corridorHW, 0.0f, dz - leafW),
                     backDoorAngle, {leafW, doorH, dt}, false, 90.0f);
      drawCastleDoor(s, basePos + glm::vec3(corridorHW, 0.0f, dz + leafW),
                     backDoorAngle, {leafW, doorH, dt}, true, 90.0f);
    }

    drawCube(s,
             basePos + glm::vec3(-corridorHW, doorH + 0.65f, dz - doorW * 0.5f),
             {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f, 0.50f, 0.46f));
    drawCube(s,
             basePos + glm::vec3(-corridorHW, doorH + 0.65f, dz + doorW * 0.5f),
             {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f, 0.50f, 0.46f));
    drawCube(s,
             basePos + glm::vec3(corridorHW, doorH + 0.65f, dz - doorW * 0.5f),
             {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f, 0.50f, 0.46f));
    drawCube(s,
             basePos + glm::vec3(corridorHW, doorH + 0.65f, dz + doorW * 0.5f),
             {0.52f, 1.3f, 0.55f}, glm::vec3(0.55f, 0.50f, 0.46f));
  }

  {
    float remLen = (az - 1.0f) - lastWallEnd;
    if (remLen > 0.3f) {
      float segC = lastWallEnd + remLen * 0.5f;
      drawCube(s, basePos + glm::vec3(-corridorHW, corrWallY, segC),
               {0.45f, corrWallH, remLen}, inTint, false, insideTex,
               glm::vec2(remLen * 0.08f, corrWallH * 0.08f));
      drawCube(s, basePos + glm::vec3(corridorHW, corrWallY, segC),
               {0.45f, corrWallH, remLen}, inTint, false, insideTex,
               glm::vec2(remLen * 0.08f, corrWallH * 0.08f));
    }
  }

  for (float zz = -az + 7.0f; zz < az - 5.0f; zz += 11.0f) {
    drawGothicWindow(s, basePos + glm::vec3( ax, wyWin, zz), winW, winH,
                     2.2f, 90.0f, windowAngle);
    drawGothicWindow(s, basePos + glm::vec3(-ax, wyWin, zz), winW, winH,
                     2.2f, -90.0f, windowAngle);

    drawHangingLight(s, basePos + glm::vec3( ax + 1.2f, height * 0.9f, zz), 2.5f);
    drawHangingLight(s, basePos + glm::vec3(-ax - 1.2f, height * 0.9f, zz), 2.5f);
  }

  glm::vec3 tblTint =
      tableTex ? glm::vec3(1.0f) : glm::vec3(0.48f, 0.32f, 0.22f);
  glm::vec3 chCol = chairTex ? glm::vec3(1.0f) : glm::vec3(0.50f, 0.38f, 0.28f);

  auto studentDesk = [&](glm::vec3 pos, float faceSign) {
    drawCube(s, pos + glm::vec3(0, 3.55f, 0), {3.5f, 0.32f, 1.8f}, tblTint,
             false, tableTex, glm::vec2(0.9f, 0.45f));
    float legH = 3.35f;
    drawCube(s, pos + glm::vec3(-1.4f, legH * 0.5f, -0.7f),
             {0.22f, legH, 0.22f}, tblTint, false, tableTex,
             glm::vec2(0.1f, 0.8f));
    drawCube(s, pos + glm::vec3(1.4f, legH * 0.5f, -0.7f), {0.22f, legH, 0.22f},
             tblTint, false, tableTex, glm::vec2(0.1f, 0.8f));
    drawCube(s, pos + glm::vec3(-1.4f, legH * 0.5f, 0.7f), {0.22f, legH, 0.22f},
             tblTint, false, tableTex, glm::vec2(0.1f, 0.8f));
    drawCube(s, pos + glm::vec3(1.4f, legH * 0.5f, 0.7f), {0.22f, legH, 0.22f},
             tblTint, false, tableTex, glm::vec2(0.1f, 0.8f));

    float t = pos.x * 0.17f + pos.z * 0.11f;
    glm::vec3 bc1(0.18f + 0.14f * sinf(t), 0.08f + 0.1f * cosf(t),
                  0.55f + 0.12f * sinf(t * 1.3f));
    glm::vec3 bc2(0.60f + 0.1f * cosf(t * 0.7f), 0.12f, 0.12f + 0.1f * sinf(t));
    drawCube(s, pos + glm::vec3(-0.5f, 3.72f, 0.1f), {1.0f, 0.14f, 1.35f}, bc1);
    drawCube(s, pos + glm::vec3(0.5f, 3.74f, -0.2f), {0.9f, 0.20f, 1.15f}, bc2);
    drawCylinder(s, pos + glm::vec3(1.1f, 3.73f, 0.0f), 0.10f, 0.28f,
                 glm::vec3(0.1f, 0.08f, 0.22f));

    glm::vec3 cp = pos + glm::vec3(0, 0, faceSign * 1.45f);
    float seatY = 2.08f;  

    drawCube(s, cp + glm::vec3(0, seatY, 0), {1.05f, 0.35f, 1.05f}, chCol, false, chairTex,
             glm::vec2(0.8f, 0.8f));

    drawCube(s, cp + glm::vec3(0, seatY + 0.63f, faceSign * 0.45f),
             {1.0f, 1.25f, 0.14f}, chCol, false, chairTex,
             glm::vec2(0.9f, 1.0f));

    float legTop = seatY;
    float legLen = legTop; 
    drawCube(s, cp + glm::vec3(-0.4f, legTop * 0.5f, -0.4f), {0.1f, legTop, 0.1f}, chCol);
    drawCube(s, cp + glm::vec3( 0.4f, legTop * 0.5f, -0.4f), {0.1f, legTop, 0.1f}, chCol);
    drawCube(s, cp + glm::vec3(-0.4f, legTop * 0.5f,  0.4f), {0.1f, legTop, 0.1f}, chCol);
    drawCube(s, cp + glm::vec3( 0.4f, legTop * 0.5f,  0.4f), {0.1f, legTop, 0.1f}, chCol);
  };

  float roomACx = -(ax + corridorHW) * 0.5f;
  float roomBCx = (ax + corridorHW) * 0.5f;
  float roomW = ax - corridorHW;

  float deskW = 3.8f;
  float deskSep = 0.6f;
  int nCols = (roomW >= 12.0f) ? 3 : 2;
  int nRows = (az >= 15.0f) ? 4 : 3;

  float colStep = deskW + deskSep;

  auto deskXs = [&](float rcx) -> std::vector<float> {
    std::vector<float> xs;
    for (int c = 0; c < nCols; c++) {
      float off = (c - (nCols - 1) * 0.5f) * colStep;
      float dx = rcx + off;

      float limit = roomW * 0.5f - deskW * 0.5f - 0.8f;
      if (fabsf(dx - rcx) > limit)
        dx = rcx + (dx > rcx ? limit : -limit);
      xs.push_back(dx);
    }
    return xs;
  };

  for (int room = 0; room < 2; room++) {
    float rcx = (room == 0) ? roomACx : roomBCx;

    float outerX = (room == 0) ? -ax : ax;
    float corrX = (room == 0) ? -corridorHW : corridorHW;

    auto xs = deskXs(rcx);

    float rowStart = az - 7.5f;
    float rowStep = 4.2f;
    for (int row = 0; row < nRows; row++) {
      float dz = rowStart - row * rowStep;
      if (dz < -az + 10.0f)
        break;
      for (float dx : xs) {

        drawCube(s, basePos + glm::vec3(dx, 3.55f, dz), {deskW, 0.30f, 2.2f},
                 tblTint, false, tableTex, glm::vec2(1.0f, 0.55f));

        float legH = 3.37f;
        for (float lx : {dx - deskW * 0.5f + 0.2f, dx + deskW * 0.5f - 0.2f}) {
          for (float lz2 : {dz - 0.95f, dz + 0.95f}) {
            drawCube(s, basePos + glm::vec3(lx, legH * 0.5f, lz2),
                     {0.22f, legH, 0.22f}, tblTint, false, tableTex,
                     glm::vec2(0.1f, 0.8f));
          }
        }

        int seats = (int)(deskW / 1.3f);
        for (int si = 0; si < seats; si++) {
          float sx = dx - deskW * 0.5f + 0.65f + si * (deskW / seats);

          float chairSeatY = 1.1f;  
          glm::vec3 cpS = basePos + glm::vec3(sx, 0, dz + 1.55f);

          drawCube(s, cpS + glm::vec3(0, chairSeatY + 0.18f, 0), {1.0f, 0.35f, 1.0f}, chCol, false, chairTex,
                   glm::vec2(0.8f, 0.8f));

          drawCube(s, cpS + glm::vec3(0, chairSeatY + 0.85f, 0.5f), {0.95f, 1.2f, 0.13f},
                   chCol, false, chairTex, glm::vec2(0.9f, 1.0f));

          float legH = chairSeatY + 0.18f;
          for (float cx2 : {-0.38f, 0.38f})
            for (float cz2 : {-0.38f, 0.38f})
              drawCube(s, cpS + glm::vec3(cx2, legH * 0.5f, cz2), {0.10f, legH, 0.10f},
                       chCol);
        }

        float t = dx * 0.17f + dz * 0.11f;
        drawCube(s, basePos + glm::vec3(dx - 0.4f, 3.72f, dz + 0.1f),
                 {0.9f, 0.13f, 1.3f},
                 glm::vec3(0.18f + 0.14f * sinf(t), 0.08f + 0.1f * cosf(t),
                           0.55f + 0.12f * sinf(t * 1.3f)));
      }
    }

    float stageZ = -az + 3.5f;

    float stageW = roomW - 1.2f;
    drawCube(s, basePos + glm::vec3(rcx, 0.58f, stageZ), {stageW, 1.15f, 5.5f},
             glm::vec3(0.55f, 0.50f, 0.44f), false, stairTex,
             glm::vec2(1.5f, 0.3f));

    float tdW = stageW * 0.60f;
    float tdZ = stageZ + 1.0f;
    drawCube(s, basePos + glm::vec3(rcx, 4.70f, tdZ), {tdW, 0.40f, 3.0f},
             tblTint, false, tableTex, glm::vec2(1.5f, 0.6f));

    float dlhW = tdW * 0.45f;
    for (float lx : {rcx - dlhW, rcx + dlhW})
      for (float lz2 : {tdZ - 1.3f, tdZ + 1.3f})
        drawCube(s, basePos + glm::vec3(lx, 2.75f, lz2), {0.28f, 3.5f, 0.28f},
                 tblTint, false, tableTex, glm::vec2(0.1f, 0.9f));

    drawCube(s, basePos + glm::vec3(rcx - 0.8f, 5.02f, tdZ),
             {1.4f, 0.22f, 2.0f}, glm::vec3(0.32f, 0.18f, 0.12f));
    drawCylinder(s, basePos + glm::vec3(rcx + tdW * 0.4f, 5.12f, tdZ - 0.5f),
                 0.06f, 0.9f, glm::vec3(0.90f, 0.85f, 0.72f));

    float bbH = 8.0f;
    float bbW2 = stageW * 0.85f;
    float bbZ = -az + 1.10f;
    float bbY = 1.5f + bbH * 0.5f + 2.5f;

    drawCube(s, basePos + glm::vec3(rcx, bbY, bbZ),
             {bbW2 + 1.2f, bbH + 1.4f, 0.45f}, glm::vec3(0.30f, 0.20f, 0.12f),
             false, tableTex, glm::vec2(3.0f, 1.5f));

    drawCube(s, basePos + glm::vec3(rcx, bbY, bbZ + 0.26f), {bbW2, bbH, 0.24f},
             glm::vec3(0.11f, 0.19f, 0.12f));

    drawCube(s, basePos + glm::vec3(rcx, bbY - bbH * 0.5f + 0.22f, bbZ + 0.42f),
             {bbW2 * 0.9f, 0.28f, 0.18f}, glm::vec3(0.38f, 0.28f, 0.18f));

    drawCube(
        s, basePos + glm::vec3(rcx - bbW2 * 0.28f, bbY + 1.2f, bbZ + 0.42f),
        {bbW2 * 0.36f, 0.22f, 0.06f}, glm::vec3(0.94f, 0.94f, 0.90f), true);
    drawCube(
        s, basePos + glm::vec3(rcx + bbW2 * 0.10f, bbY - 0.4f, bbZ + 0.42f),
        {bbW2 * 0.28f, 0.18f, 0.06f}, glm::vec3(0.94f, 0.94f, 0.90f), true);
    drawCube(s, basePos + glm::vec3(rcx, bbY + 2.5f, bbZ + 0.42f),
             {bbW2 * 0.20f, 0.15f, 0.06f}, glm::vec3(0.94f, 0.94f, 0.90f),
             true);

    float shelfZ = az - 0.70f;

    float shX0 = (room == 0) ? (-ax + 0.9f) : (corridorHW + 0.9f);
    float shX1 = (room == 0) ? (-corridorHW - 0.9f) : (ax - 0.9f);
    for (float sx = shX0 + 2.75f; sx < shX1 - 2.0f; sx += 6.0f) {
      float sw = 5.2f;
      drawCube(s, basePos + glm::vec3(sx, height * 0.36f, shelfZ),
               {sw, height * 0.68f, 0.55f}, woodOn, false, tableTex,
               glm::vec2(1.8f, 1.8f));
      for (int si = 0; si < 4; si++) {
        float sy = 2.5f + si * 2.6f;
        drawCube(s, basePos + glm::vec3(sx, sy, shelfZ - 0.30f),
                 {sw, 0.18f, 0.58f}, glm::vec3(0.40f, 0.26f, 0.16f), false,
                 tableTex, glm::vec2(2.0f, 0.12f));
        for (int bi = 0; bi < 7; bi++) {
          float t = sx * 0.13f + si * 0.41f + bi * 0.37f;
          float bx = sx - sw * 0.42f + bi * (sw * 0.14f);
          float bh = 0.8f + 0.5f * sinf(t * 1.8f);
          float bw = 0.28f + 0.08f * cosf(t);
          glm::vec3 bc(0.18f + 0.14f * sinf(t), 0.10f + 0.10f * sinf(t * 1.5f),
                       0.08f + 0.12f * cosf(t * 0.9f));
          drawCube(
              s, basePos + glm::vec3(bx, sy + 0.1f + bh * 0.5f, shelfZ - 0.30f),
              {bw, bh, 0.55f}, bc);
        }
        drawCylinder(
            s, basePos + glm::vec3(sx - sw * 0.4f, sy + 0.55f, shelfZ - 0.62f),
            0.13f, 0.55f, glm::vec3(0.78f, 0.68f, 0.52f));
        drawCylinder(
            s, basePos + glm::vec3(sx + sw * 0.4f, sy + 0.55f, shelfZ - 0.62f),
            0.13f, 0.55f, glm::vec3(0.72f, 0.62f, 0.46f));
      }
    }

    float bannerX = (room == 0) ? (-ax + 0.38f) : (ax - 0.38f);
    float bannerRot = (room == 0) ? -90.0f : 90.0f;
    float bannerStp = (az > 12.0f) ? (length / 3.8f) : 8.0f;
    for (int b = 0; b < 4; b++) {
      float bz = -az + 6.0f + b * bannerStp;
      if (bz > az - 5.0f)
        break;
      drawHouseBanner(s, basePos + glm::vec3(bannerX, height * 0.52f, bz), 2.8f,
                      5.5f, bannerRot, houseTex[b % 4],
                      glm::vec3(0.45f, 0.38f, 0.32f));
    }

    for (float lz = -az + 7.0f; lz < az - 5.0f; lz += 9.5f) {
      drawCylinder(s, basePos + glm::vec3(rcx, height - 0.55f, lz), 0.06f, 2.0f,
                   glm::vec3(0.42f, 0.38f, 0.34f));
      drawCube(s, basePos + glm::vec3(rcx, height - 2.75f, lz),
               {0.9f, 0.9f, 0.9f}, glm::vec3(0.42f, 0.38f, 0.34f));
      drawCube(s, basePos + glm::vec3(rcx, height - 2.75f, lz),
               {0.6f, 0.6f, 0.6f}, glm::vec3(1.0f, 0.85f, 0.50f), true);
    }
  }

  drawCube(s, basePos + glm::vec3(0, 0.60f, 0),
           {corridorHW * 2.0f, 1.0f, length * 0.97f},
           glm::vec3(0.78f, 0.68f, 0.55f), false, floorTex,
           glm::vec2(1.5f, length * 0.12f));
  for (float lz = -az + 6.0f; lz < az - 4.0f; lz += 8.0f) {
    drawCylinder(s, basePos + glm::vec3(0, height - 0.55f, lz), 0.06f, 2.2f,
                 glm::vec3(0.38f, 0.34f, 0.30f));
    drawCube(s, basePos + glm::vec3(0, height - 2.95f, lz),
             {0.85f, 0.85f, 0.85f}, glm::vec3(0.45f, 0.40f, 0.35f));
    drawCube(s, basePos + glm::vec3(0, height - 2.95f, lz),
             {0.55f, 0.55f, 0.55f}, glm::vec3(1.0f, 0.88f, 0.55f), true);
  }

  float exitZ = az;
  drawCastleDoor(s, basePos + glm::vec3(-doorW, 0.0f, exitZ), 0.0f,
                 {doorW, exitDoorH, 1.2f}, false, 0.0f);
  drawCastleDoor(s, basePos + glm::vec3(doorW, 0.0f, exitZ), 0.0f,
                 {doorW, exitDoorH, 1.2f}, true, 0.0f);
}
std::vector<Cutout> sideCutouts;
void drawHospitalWingInterior(GLuint s, glm::vec3 basePos, float width,
                              float height, float length) {
  float ax = width * 0.5f;
  float az = length * 0.5f;
  glm::vec3 shellTint(0.94f, 0.93f, 0.91f);
  glm::vec3 fabricW(0.98f, 0.99f, 1.0f);
  glm::vec3 inTint(0.90f, 0.92f, 0.94f);
  GLuint wTex = (wingStoneLightTex != 0) ? wingStoneLightTex : wallTex;

  float wallT = 1.0f;
  float wy = height * 0.42f;
  float winH = 10.0f;
  float winW = 5.0f;
  float winBot = wy - winH * 0.5f;
  float winTop = wy + winH * 0.5f;

  std::vector<Cutout> sideCutouts;
  for (float zz = -az + 7.0f; zz < az - 6.0f; zz += 11.0f) {
    sideCutouts.push_back({zz, winW, winBot, winTop});
  }

  drawWallWithCutouts(s, basePos + glm::vec3(-ax + wallT*0.5f, 0, 0), length, height, wallT, true, sideCutouts, shellTint, wTex, insideTex);

  drawWallWithCutouts(s, basePos + glm::vec3(ax - wallT*0.5f, 0, 0), length, height, wallT, true, sideCutouts, shellTint, wTex, insideTex);

  float fWy = wy * 0.94f;
  float fWinW = 5.5f;
  float fWinH = 9.0f;
  float fWinBot = fWy - fWinH * 0.5f;
  float fWinTop = fWy + fWinH * 0.5f;

  std::vector<Cutout> frontCutouts;
  for (float wx = -ax + 9.0f; wx < ax - 7.0f; wx += 14.0f) {
    frontCutouts.push_back({wx, fWinW, fWinBot, fWinTop});
  }

  drawWallWithCutouts(s, basePos + glm::vec3(0, 0, -az + wallT*0.5f), width - 2.0f*wallT, height, wallT, false, frontCutouts, shellTint, wTex, insideTex);

  float doorW = 3.2f;
  float doorH = 12.0f;
  std::vector<Cutout> backCutouts;
  backCutouts.push_back({0.0f, doorW * 2.0f, 0.0f, doorH}); 
  for (float wx = -ax + 9.0f; wx < ax - 7.0f; wx += 14.0f) {
    if (fabs(wx) < 6.0f) continue; 
    backCutouts.push_back({wx, fWinW, fWinBot, fWinTop});
  }

  drawWallWithCutouts(s, basePos + glm::vec3(0, 0, az - wallT*0.5f), width - 2.0f*wallT, height, wallT, false, backCutouts, shellTint, wTex, insideTex);
  drawCube(s, basePos + glm::vec3(0, height + 0.52f, 0),
           {width + 1.0f, 0.95f, length + 1.0f}, glm::vec3(0.93f, 0.92f, 0.95f),
           false, tableTex, glm::vec2(3.5f, 0.35f));
  float roofH = height * 0.20f;
  drawPyramid(s, basePos + glm::vec3(0, height + 1.0f, 0),
              {width + 2.0f, roofH, length + 2.0f},
              glm::vec3(0.91f, 0.92f, 0.95f), roofTex,
              glm::vec2((width + length) * 0.055f, roofH * 0.18f));

  drawCube(s, basePos + glm::vec3(0, 0.55f, 0),
           {width * 0.97f, 1.05f, length * 0.97f},
           glm::vec3(0.93f, 0.94f, 0.95f), false, floorTex,
           glm::vec2(width * 0.16f, length * 0.16f));
  drawCube(s, basePos + glm::vec3(0, height - 0.52f, 0),
           {width * 0.96f, 1.02f, length * 0.96f},
           glm::vec3(0.86f, 0.89f, 0.93f), false, insideTex,
           glm::vec2(length * 0.07f, width * 0.07f));

  for (float zz = -az + 7.0f; zz < az - 6.0f; zz += 11.0f) {
    drawGothicWindow(s, basePos + glm::vec3( ax, wy, zz), 5.0f, 10.0f,
                     2.5f, 90.0f, windowAngle);
    drawGothicWindow(s, basePos + glm::vec3(-ax, wy, zz), 5.0f, 10.0f,
                     2.5f, -90.0f, windowAngle);

    drawHangingLight(s, basePos + glm::vec3( ax + 1.2f, height * 0.9f, zz), 2.5f);
    drawHangingLight(s, basePos + glm::vec3(-ax - 1.2f, height * 0.9f, zz), 2.5f);
  }

  for (float wx = -ax + 9.0f; wx < ax - 7.0f; wx += 14.0f) {
    drawGothicWindow(s, basePos + glm::vec3(wx, wy * 0.94f, -az), 5.5f,
                     9.0f, 2.5f, 180.0f, windowAngle);
    if (fabs(wx) >= 6.0f) {
      drawGothicWindow(s, basePos + glm::vec3(wx, wy * 0.94f,  az), 5.5f,
                       9.0f, 2.5f, 0.0f, windowAngle);
    }
  }

  for (float lz = -az + 8.0f; lz < az - 6.0f; lz += 12.0f) {
    drawCube(s, basePos + glm::vec3(0, height - 1.15f, lz),
             {width * 0.55f, 0.35f, 1.8f}, glm::vec3(0.96f, 0.97f, 1.0f), false,
             insideTex, glm::vec2(1.2f, 0.2f));
  }

  const float bedW = 3.4f;
  const float bedL = 6.8f;
  float rowX = ax * 0.58f;
  float bedStep = 9.5f;
  for (float bz = -az + 11.0f; bz < az - 12.0f; bz += bedStep) {
    for (int side = -1; side <= 1; side += 2) {
      float rx = (float)side * rowX;

      drawCube(s, basePos + glm::vec3(rx, 1.05f, bz), {bedW, 0.42f, bedL},
               glm::vec3(0.78f, 0.72f, 0.68f), false, tableTex,
               glm::vec2(1.0f, 1.4f));

      drawCube(s, basePos + glm::vec3(rx, 2.05f, bz),
               {bedW - 0.12f, 0.32f, bedL - 0.2f}, fabricW);
      drawCube(s, basePos + glm::vec3(rx, 2.38f, bz),
               {bedW - 0.02f, 0.1f, bedL - 0.08f},
               glm::vec3(0.995f, 0.995f, 1.0f));
      drawCube(s, basePos + glm::vec3(rx, 2.48f, bz - bedL * 0.32f),
               {bedW * 0.55f, 0.22f, 0.6f}, fabricW);

      float curX = rx - (float)side * (bedW * 0.5f + 0.35f);
      float curH = height * 0.72f;
      drawCube(s, basePos + glm::vec3(curX, 1.0f + curH * 0.5f, bz),
               {0.12f, curH, bedL + 0.4f}, glm::vec3(0.96f, 0.97f, 0.99f));

      float tx = rx - (float)side * 2.15f;
      drawCube(s, basePos + glm::vec3(tx, 2.0f, bz + bedL * 0.25f),
               {1.0f, 1.05f, 1.0f}, inTint, false, tableTex,
               glm::vec2(0.45f, 0.45f));
      drawCube(s, basePos + glm::vec3(tx, 2.68f, bz + bedL * 0.25f),
               {0.35f, 0.22f, 0.35f}, glm::vec3(0.85f, 0.88f, 0.95f));
    }

    if (bz + bedStep * 0.5f < az - 10.0f) {
      float cz = bz + bedStep * 0.5f;
      float ch = height * 0.68f;
      drawCube(s, basePos + glm::vec3(0, 1.0f + ch * 0.5f, cz),
               {width * 0.42f, ch, 0.14f}, glm::vec3(0.94f, 0.96f, 0.99f));
    }
  }

  float exitZ = az;
  drawCastleDoor(s, basePos + glm::vec3(-doorW, 0.0f, exitZ), 0.0f,
                 {doorW, doorH, 1.05f}, false, 0.0f);
  drawCastleDoor(s, basePos + glm::vec3(doorW, 0.0f, exitZ), 0.0f,
                 {doorW, doorH, 1.05f}, true, 0.0f);
}

void drawGreatHallInterior(GLuint s, float yOff = 0.0f) {
  float hallCenterZ = 135.0f;
  float hallCenterX = 0.0f;
  float hallWidth = 90.0f;
  float hallHeight = 28.0f;
  float hallLength = 120.0f;
  float wallThickness = 1.5f;

  drawCube(s, {0, yOff + 0.2f, hallCenterZ}, {hallWidth, 0.4f, hallLength},
           {0.85f, 0.75f, 0.60f}, false, floorTex, glm::vec2(6.0f, 10.0f));

  drawCube(s, {0, yOff + hallHeight - 0.5f, hallCenterZ},
           {hallWidth, 1.0f, hallLength}, {0.40f, 0.35f, 0.30f}, false,
           insideTex, glm::vec2(6.0f, 4.0f));

  GLuint hallWallTex = (wingStoneMidTex != 0) ? wingStoneMidTex : wallTex;

  auto drawFrontBackWall = [&](glm::vec3 p, glm::vec3 d, bool isFront) {
    float sgn = isFront ? 1.0f : -1.0f;
    drawCube(s, p + glm::vec3(0, 0, sgn * d.z / 4.0f), {d.x, d.y, d.z / 2.0f},
             {0.58f, 0.5f, 0.45f}, false, wallTex,
             glm::vec2(d.x * 0.1f, d.y * 0.1f));
    drawCube(s, p + glm::vec3(0, 0, -sgn * d.z / 4.0f), {d.x, d.y, d.z / 2.0f},
             {0.58f, 0.5f, 0.45f}, false, insideTex,
             glm::vec2(d.x * 0.1f, d.y * 0.1f));
  };

  float bZ = hallCenterZ - hallLength / 2.0f + wallThickness / 2.0f;
  float sideWallWidth = (hallWidth - 8.0f) / 2.0f;
  float leftCenter = -4.0f - sideWallWidth / 2.0f;
  float rightCenter = 4.0f + sideWallWidth / 2.0f;
  drawFrontBackWall({leftCenter, yOff + hallHeight / 2.0f, bZ},
                    {sideWallWidth, hallHeight, wallThickness}, false);
  drawFrontBackWall({rightCenter, yOff + hallHeight / 2.0f, bZ},
                    {sideWallWidth, hallHeight, wallThickness}, false);
  drawFrontBackWall({0.0f, yOff + 22.0f, bZ}, {8.0f, 6.0f, wallThickness},
                    false);

  drawCube(s, {-4.5f, yOff + 9.0f, bZ - 0.5f}, {1.0f, 18.0f, 1.5f},
           {0.48f, 0.42f, 0.38f});
  drawCube(s, {4.5f, yOff + 9.0f, bZ - 0.5f}, {1.0f, 18.0f, 1.5f},
           {0.48f, 0.42f, 0.38f});

  drawCastleDoor(s, {-4.0f, yOff, bZ - 0.5f}, backDoorAngle,
                 {4.0f, 18.0f, 0.6f}, false);
  drawCastleDoor(s, {4.0f, yOff, bZ - 0.5f}, backDoorAngle, {4.0f, 18.0f, 0.6f},
                 true);

  float fZ = hallCenterZ + hallLength / 2.0f - wallThickness / 2.0f;
  float fSideWidth = (hallWidth - 12.0f) / 2.0f;
  float fLeftC = -6.0f - fSideWidth / 2.0f;
  float fRightC = 6.0f + fSideWidth / 2.0f;
  drawFrontBackWall({fLeftC, yOff + hallHeight / 2.0f, fZ},
                    {fSideWidth, hallHeight, wallThickness}, true);
  drawFrontBackWall({fRightC, yOff + hallHeight / 2.0f, fZ},
                    {fSideWidth, hallHeight, wallThickness}, true);
  drawFrontBackWall({0.0f, yOff + 25.0f, fZ}, {12.0f, 6.0f, wallThickness},
                    true);

  float lX = -hallWidth / 2.0f + wallThickness / 2.0f;
  float rX = hallWidth / 2.0f - wallThickness / 2.0f;

  auto drawSplitWall = [&](glm::vec3 p, glm::vec3 d, glm::vec2 uv, bool isR) {
    float sgn = isR ? -1.0f : 1.0f;
    drawCube(s, p + glm::vec3(-sgn * d.x / 4.0f, 0, 0), {d.x / 2.0f, d.y, d.z},
             {0.58f, 0.5f, 0.45f}, false, wallTex, uv);
    drawCube(s, p + glm::vec3(sgn * d.x / 4.0f, 0, 0), {d.x / 2.0f, d.y, d.z},
             {0.58f, 0.5f, 0.45f}, false, insideTex, uv);
  };

  auto drawWallSection = [&](float x, bool isRight) {
    drawSplitWall({x, yOff + 4.5f, hallCenterZ},
                  {wallThickness, 9.0f, hallLength}, glm::vec2(8.0f, 0.9f),
                  isRight);
    drawSplitWall({x, yOff + 27.0f, hallCenterZ},
                  {wallThickness, 2.0f, hallLength}, glm::vec2(8.0f, 0.4f),
                  isRight);

    drawSplitWall({x, yOff + 17.5f, bZ + 3.5f}, {wallThickness, 17.0f, 7.0f},
                  glm::vec2(0.7f, 1.8f), isRight);
    drawSplitWall({x, yOff + 17.5f, bZ + 114.5f}, {wallThickness, 17.0f, 7.0f},
                  glm::vec2(0.7f, 1.8f), isRight);

    for (int p = 0; p < 6; p++) {
      float pc = bZ + 19.0f + p * 16.0f;
      drawSplitWall({x, yOff + 17.5f, pc}, {wallThickness, 17.0f, 8.0f},
                    glm::vec2(0.8f, 1.8f), isRight);

      drawHangingLight(s, {x + (isRight ? 1.5f : -1.5f), yOff + 25.0f, pc}, 3.0f);
    }
  };
  drawWallSection(lX, false);
  drawWallSection(rX, true);

  for (int c = 0; c < 7; c++) {
    float wz = bZ + 11.0f + c * 16.0f;

    drawGothicWindow(s, {lX, yOff + 17.5f, wz}, 7.5f, 17.0f,
                     wallThickness + 0.1f, -90.0f, windowAngle);
    drawGothicWindow(s, {rX, yOff + 17.5f, wz}, 7.5f, 17.0f,
                     wallThickness + 0.1f, 90.0f, windowAngle);
  }

  float pillarX = hallWidth / 2.0f - 5.5f;
  for (float pz = hallCenterZ - 40.0f; pz <= hallCenterZ + 50.0f; pz += 16.0f) {
    drawCube(s, {-pillarX, yOff + hallHeight * 0.5f, pz},
             {2.0f, hallHeight, 2.0f}, {0.55f, 0.48f, 0.42f}, false, outsideTex,
             glm::vec2(0.2f, 2.8f));
    drawCube(s, {pillarX, yOff + hallHeight * 0.5f, pz},
             {2.0f, hallHeight, 2.0f}, {0.55f, 0.48f, 0.42f}, false, outsideTex,
             glm::vec2(0.2f, 2.8f));

    drawCube(s, {-pillarX + 1.1f, yOff + 14.0f, pz}, {0.35f, 0.35f, 0.35f},
             {1.0f, 0.82f, 0.3f}, true);
    drawCube(s, {pillarX - 1.1f, yOff + 14.0f, pz}, {0.35f, 0.35f, 0.35f},
             {1.0f, 0.82f, 0.3f}, true);
  }

  const glm::vec3 houseCol[4] = {{0.55f, 0.12f, 0.12f},
                                 {0.12f, 0.42f, 0.18f},
                                 {0.18f, 0.22f, 0.55f},
                                 {0.55f, 0.48f, 0.12f}};
  float innerLeftX = -hallWidth * 0.5f + wallThickness;
  float innerRightX = hallWidth * 0.5f - wallThickness;
  const float bannerHallInset = 2.8f;
  for (int i = 0; i < 6; i++) {
    float bz = hallCenterZ - 28.0f + i * 15.0f;
    int hL = (g_houseBannerCycle == 0) ? (i % 4) : (g_houseBannerCycle - 1);
    int hR =
        (g_houseBannerCycle == 0) ? ((i + 2) % 4) : (g_houseBannerCycle - 1);
    drawHouseBanner(
        s, {hallCenterX + innerLeftX + bannerHallInset, yOff + 19.5f, bz}, 5.2f,
        8.2f, 90.0f, houseTex[hL], houseCol[hL]);
    drawHouseBanner(
        s, {hallCenterX + innerRightX - bannerHallInset, yOff + 19.5f, bz},
        5.2f, 8.2f, -90.0f, houseTex[hR], houseCol[hR]);
  }

  glm::vec3 tableColor(0.42f, 0.28f, 0.15f);
  glm::vec3 chairColor(0.30f, 0.20f, 0.11f);
  const float tableW = 18.0f, tableD = 2.5f;
  const float floorY = yOff + 0.42f;
  const float tableTopH = 0.3f;
  const float legH = 1.3f;
  const float tableTopY = floorY + legH + tableTopH * 0.5f;
  const float legW = 0.4f;
  const float lxOff = tableW * 0.5f - 0.6f;
  const float lzOff = tableD * 0.5f - 0.3f;

  for (int i = 0; i < 8; i++) {
    float tz = hallCenterZ - 45.0f + i * 12.0f;
    for (int side = -1; side <= 1; side += 2) {
      float tx = hallCenterX + side * hallWidth / 4.0f;

      glm::vec3 tblTint = tableTex ? glm::vec3(1.0f) : tableColor;
      drawCube(s, {tx, tableTopY, tz}, {tableW, tableTopH, tableD}, tblTint,
               false, tableTex, glm::vec2(3.0f, 0.5f));

      float legCY = floorY + legH * 0.5f + 0.1f;
      drawCube(s, {tx - lxOff, legCY, tz - lzOff}, {legW, legH, legW}, tblTint,
               false, tableTex, glm::vec2(0.2f, 1.0f));
      drawCube(s, {tx + lxOff, legCY, tz - lzOff}, {legW, legH, legW}, tblTint,
               false, tableTex, glm::vec2(0.2f, 1.0f));
      drawCube(s, {tx - lxOff, legCY, tz + lzOff}, {legW, legH, legW}, tblTint,
               false, tableTex, glm::vec2(0.2f, 1.0f));
      drawCube(s, {tx + lxOff, legCY, tz + lzOff}, {legW, legH, legW}, tblTint,
               false, tableTex, glm::vec2(0.2f, 1.0f));

      for (int p = 0; p < 8; p++) {
        float px = tx - 7.0f + p * 1.8f;
        drawSphere(s, {px, tableTopY + tableTopH * 0.5f + 0.12f, tz}, 0.22f,
                   {0.85f, 0.72f, 0.2f}, true);

        if (g_feastActive) {
          float fy = tableTopY + tableTopH * 0.5f + 0.35f;
          if (p % 3 == 0)
            drawSphere(s, {px, fy, tz}, 0.25f, {0.8f, 0.1f, 0.05f});
          else if (p % 3 == 1)
            drawCube(s, {px, fy, tz}, {0.4f, 0.2f, 0.3f}, {0.6f, 0.4f, 0.2f});
          else
            drawSphere(s, {px, fy, tz}, 0.2f, {0.4f, 0.8f, 0.1f});
        }
      }

      const float seatY = floorY + 0.8f;
      const float seatH = 0.10f;
      const float backH = 0.65f;
      const float clegH = seatY - floorY - seatH * 0.5f;
      const float clegCY = floorY + clegH * 0.5f + 0.1f;
      for (int frontBack = -1; frontBack <= 1; frontBack += 2) {
        float cz = tz + frontBack * (tableD * 0.5f + 0.6f);
        for (int ci = 0; ci < 8; ci++) {
          float cx = tx - 6.3f + ci * 1.8f;
          glm::vec3 chTint = chairTex ? glm::vec3(1.0f) : chairColor;
          drawCube(s, {cx, seatY, cz}, {1.1f, seatH, 1.1f}, chTint, false,
                   chairTex, glm::vec2(1.0f));
          drawCube(s, {cx, seatY + backH * 0.5f, cz + frontBack * 0.5f},
                   {1.1f, backH, 0.15f}, chTint, false, chairTex,
                   glm::vec2(1.0f));
          drawCube(s, {cx - 0.4f, clegCY, cz - 0.4f}, {0.12f, clegH, 0.12f},
                   chTint, false, chairTex, glm::vec2(0.2f, 0.8f));
          drawCube(s, {cx + 0.4f, clegCY, cz - 0.4f}, {0.12f, clegH, 0.12f},
                   chTint, false, chairTex, glm::vec2(0.2f, 0.8f));
          drawCube(s, {cx - 0.4f, clegCY, cz + 0.4f}, {0.12f, clegH, 0.12f},
                   chTint, false, chairTex, glm::vec2(0.2f, 0.8f));
          drawCube(s, {cx + 0.4f, clegCY, cz + 0.4f}, {0.12f, clegH, 0.12f},
                   chTint, false, chairTex, glm::vec2(0.2f, 0.8f));
        }
      }
    }
  }

  float stageZ = 81.0f;
  float stageW = 60.0f;
  float stageD = 10.0f;
  float stageH = 1.0f;
  float stageTopY = floorY + stageH;
  float stageCY = floorY + stageH * 0.5f;
  glm::vec3 stCol = stageTex ? glm::vec3(1.0f) : glm::vec3(0.32f, 0.22f, 0.14f);
  drawCube(s, {hallCenterX, stageCY, stageZ}, {stageW, stageH, stageD}, stCol,
           false, stageTex, glm::vec2(4.0f, 0.75f));

  for (int i = 0; i < 3; i++) {
    float stepH = 0.33f;
    float stepZ = stageZ + 5.0f + 0.4f + (2 - i) * 0.8f;
    drawCube(s, {hallCenterX, floorY + stepH * 0.5f + i * stepH, stepZ},
             {16.0f, stepH, 0.8f}, stCol, false, stageTex,
             glm::vec2(2.5f, 0.35f));
  }

  float htY = stageTopY + legH + tableTopH * 0.5f;
  drawCube(s, {hallCenterX, htY, stageZ + 2.0f},
           {stageW * 0.85f, tableTopH, tableD * 0.35f},
           tableTex ? glm::vec3(1.0f) : tableColor, false, tableTex,
           glm::vec2(2.8f, 0.35f));

  float htSeatY = stageTopY + 0.6f;
  for (int i = -6; i <= 6; i++) {
    if (i == 0)
      continue;
    float cx = hallCenterX + i * 3.8f;
    glm::vec3 stCh = chairTex ? glm::vec3(1.0f) : chairColor;
    drawCube(s, {cx, htSeatY, stageZ - 0.5f}, {1.2f, 0.1f, 1.2f}, stCh, false,
             chairTex, glm::vec2(0.9f, 0.75f));
    drawCube(s, {cx, htSeatY + 0.45f, stageZ - 1.0f}, {1.2f, 0.9f, 0.15f}, stCh,
             false, chairTex, glm::vec2(0.95f, 1.0f));
    float clY = stageTopY + 0.25f;
    drawCube(s, {cx - 0.45f, clY, stageZ - 0.9f}, {0.1f, 0.5f, 0.1f}, stCh,
             false, chairTex, glm::vec2(0.12f, 0.6f));
    drawCube(s, {cx + 0.45f, clY, stageZ - 0.9f}, {0.1f, 0.5f, 0.1f}, stCh,
             false, chairTex, glm::vec2(0.12f, 0.6f));
    drawCube(s, {cx - 0.45f, clY, stageZ - 0.1f}, {0.1f, 0.5f, 0.1f}, stCh,
             false, chairTex, glm::vec2(0.12f, 0.6f));
    drawCube(s, {cx + 0.45f, clY, stageZ - 0.1f}, {0.1f, 0.5f, 0.1f}, stCh,
             false, chairTex, glm::vec2(0.12f, 0.6f));
  }

  glm::vec3 goldDark(0.7f, 0.55f, 0.15f);
  glm::vec3 velvetRed(0.4f, 0.05f, 0.08f);
  drawCube(s, {hallCenterX, htSeatY + 0.1f, stageZ - 0.5f}, {1.6f, 0.2f, 1.4f},
           velvetRed);
  drawCube(s, {hallCenterX, htSeatY + 1.25f, stageZ - 1.1f},
           {1.4f, 2.5f, 0.25f}, velvetRed);
  drawPyramid(s, {hallCenterX, htSeatY + 2.5f, stageZ - 1.1f},
              {1.5f, 0.8f, 0.3f}, goldDark);
  drawCube(s, {hallCenterX - 0.75f, htSeatY + 0.4f, stageZ - 0.5f},
           {0.2f, 0.15f, 1.3f}, goldDark);
  drawCube(s, {hallCenterX + 0.75f, htSeatY + 0.4f, stageZ - 0.5f},
           {0.2f, 0.15f, 1.3f}, goldDark);

  float podiumH = 1.3f;
  float podiumCY = stageTopY + 0.1f + podiumH * 0.5f;
  drawCube(s, {hallCenterX, podiumCY, stageZ + 4.5f}, {0.3f, podiumH, 0.3f},
           goldDark);
  drawCube(s, {hallCenterX, stageTopY + 0.05f, stageZ + 4.5f},
           {1.2f, 0.1f, 1.2f}, goldDark);
  drawPyramid(s,
              {hallCenterX, stageTopY + 0.1f + podiumH + 0.15f, stageZ + 4.5f},
              {1.4f, 0.3f, 0.8f}, goldDark);

  float cTime = (float)glfwGetTime();
  for (int ci = 0; ci < 7; ci++) {
    float cx = hallCenterX + (ci - 3) * 2.8f;
    for (int cj = 0; cj < 7; cj++) {
      float cz2 = hallCenterZ - 36.0f + cj * 12.0f;
      float wobble = g_candlesBobbing
                         ? sin(cTime * 1.8f + ci * 0.6f + cj * 0.4f) * 0.4f
                         : 0.0f;
      drawCandle(s, {cx, yOff + hallHeight - 4.5f + wobble, cz2},
                 0.85f + sin(cTime * 4.0f + ci) * 0.12f);
    }
  }
}

void drawSpiralStair(GLuint s, glm::vec3 towerPos, float innerR, float baseY,
                     float topY, glm::vec3 stoneColor = {0.45f, 0.40f, 0.35f}) {
  float y = baseY;
  float angle = 0.0f;
  while (y < topY - 0.5f) {
    float r = innerR * 0.8f;
    float sx = towerPos.x + cos(glm::radians(angle)) * r;
    float sz = towerPos.z + sin(glm::radians(angle)) * r;
    glm::mat4 m = glm::translate(glm::mat4(1.0f),
                                 {sx, y + sin(g_sceneTime * 2.0f) * 0.1f, sz});
    m = glm::rotate(m, glm::radians(angle), {0, 1, 0});
    m = glm::scale(m, {innerR * 0.6f, 0.15f, innerR * 0.4f});
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(m));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(stoneColor));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    setTexUniforms(s, stairTex, glm::vec2(0.5f, 0.15f), glm::vec2(0.0f), 0);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    y += 0.55f;
    angle += 18.0f;
  }
}

void drawStoneBridge(GLuint s, glm::vec3 a, glm::vec3 b, float deckY,
                     glm::vec3 stoneColor = {0.48f, 0.42f, 0.37f}) {
  glm::vec3 mid = (a + b) * 0.5f;
  mid.y = deckY;
  float len = glm::length(b - a);
  float yaw = glm::degrees(atan2(b.z - a.z, b.x - a.x));
  glm::mat4 m = glm::translate(glm::mat4(1.0f), mid);
  m = glm::rotate(m, glm::radians(yaw), {0, 1, 0});
  m = glm::scale(m, {len, 1.8f, 4.5f});
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(stoneColor));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);

  for (int side : {-1, 1}) {
    glm::mat4 rm =
        glm::translate(glm::mat4(1.0f), mid + glm::vec3(0, 1.5f, side * 2.0f));
    rm = glm::rotate(rm, glm::radians(yaw), {0, 1, 0});
    rm = glm::scale(rm, {len, 0.7f, 0.3f});
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(rm));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }
}

void drawSecretThreshold(GLuint s, glm::vec3 pos,
                         glm::vec3 color = {0.85f, 0.70f, 0.25f}) {

  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.45f, 0.38f, 0.30f)));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  glm::mat4 lp =
      glm::translate(glm::mat4(1.0f), pos + glm::vec3(-1.2f, 3.0f, 0));
  lp = glm::scale(lp, {0.4f, 6.0f, 0.4f});
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(lp));
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);
  glm::mat4 rp =
      glm::translate(glm::mat4(1.0f), pos + glm::vec3(1.2f, 3.0f, 0));
  rp = glm::scale(rp, {0.4f, 6.0f, 0.4f});
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(rp));
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);

  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(color));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 1.0f);
  glm::mat4 li = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0, 6.3f, 0));
  li = glm::scale(li, {2.8f, 0.5f, 0.4f});
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(li));
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
}

void drawTeleportPortal(GLuint s, glm::vec3 pos,
                        glm::vec3 color = {0.4f, 0.8f, 1.0f}) {
  float t = (float)glfwGetTime();
  glm::vec3 glow = color * (0.9f + 0.1f * sin(t * 3.0f));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1, glm::value_ptr(glow));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 1.0f);

  for (int i = 0; i < 12; i++) {
    float ang = glm::radians(i * 30.0f + t * 40.0f);
    float rx = cos(ang) * 2.2f, ry = sin(ang) * 2.2f;
    glm::mat4 m = glm::translate(glm::mat4(1.0f), pos + glm::vec3(rx, ry, 0));
    m = glm::scale(m, {0.45f, 0.45f, 0.45f});
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(m));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
}

void drawTowerFloorLayer(GLuint s, glm::vec3 center, float radius, int type) {
  glm::vec3 stoneFloor(0.48f, 0.42f, 0.37f);

  drawCylinder(s, center + glm::vec3(0, -0.25f, 0), radius * 0.92f, 0.3f,
               stoneFloor);

  drawCube(s, center + glm::vec3(radius * 0.85f, 0.6f, 0),
           {0.35f, 0.35f, 0.25f}, {0.9f, 0.65f, 0.2f}, true);
  drawCube(s, center + glm::vec3(-radius * 0.85f, 0.6f, 0),
           {0.35f, 0.35f, 0.25f}, {0.9f, 0.65f, 0.2f}, true);

  switch (type % 8) {
  case 0: {
    drawCylinder(s, center + glm::vec3(radius * 0.45f, 0.3f, 0), 0.3f, 3.0f,
                 {0.35f, 0.30f, 0.25f});
    drawCone(s, center + glm::vec3(radius * 0.45f, 3.3f, 0), 0.45f, 1.8f,
             {0.28f, 0.25f, 0.22f});
    drawSphere(s, center + glm::vec3(-radius * 0.4f, 0.8f, 0), 0.7f,
               {0.15f, 0.25f, 0.55f}, true);
    drawCube(s, center + glm::vec3(0, 0.25f, radius * 0.4f),
             {radius * 0.6f, 0.5f, radius * 0.5f}, {0.38f, 0.28f, 0.18f});
    break;
  }
  case 1: {
    drawCube(s, center + glm::vec3(radius * 0.55f, 0.9f, 0),
             {0.4f, 1.8f, radius * 0.75f}, {0.28f, 0.20f, 0.14f});
    for (int b = 0; b < 5; b++) {
      glm::vec3 bc(0.3f + b * 0.12f, 0.1f + b * 0.05f, 0.05f);
      drawCube(s,
               center + glm::vec3(radius * 0.5f, 0.3f + b * 0.28f,
                                  -radius * 0.3f + b * 0.12f),
               {0.35f, 0.25f, 0.3f}, bc);
    }
    drawCube(s, center + glm::vec3(-radius * 0.4f, 0.25f, 0),
             {radius * 0.5f, 0.5f, radius * 0.4f}, {0.40f, 0.28f, 0.16f});
    drawSphere(s, center + glm::vec3(-radius * 0.4f, 0.8f, 0), 0.3f,
               {0.9f, 0.85f, 0.5f}, true);
    break;
  }
  case 2: {
    drawSphere(s, center + glm::vec3(0, 0.45f, 0), 0.75f,
               {0.12f, 0.12f, 0.12f});
    drawSphere(s, center + glm::vec3(0, 0.95f, 0), 0.5f, {0.15f, 0.75f, 0.25f},
               true);
    drawCylinder(s, center + glm::vec3(0, -0.05f, 0), 0.25f, 0.55f,
                 {0.18f, 0.15f, 0.12f});
    drawCube(s, center + glm::vec3(radius * 0.45f, 0.3f, 0),
             {radius * 0.6f, 0.6f, radius * 0.5f}, {0.38f, 0.26f, 0.16f});

    for (int p = 0; p < 3; p++)
      drawSphere(s, center + glm::vec3(radius * 0.35f + p * 0.35f, 0.7f, 0),
                 0.18f, {0.4f + p * 0.25f, 0.8f - p * 0.2f, 0.3f}, true);
    break;
  }
  case 3: {
    drawCylinder(s, center + glm::vec3(0, 0.25f, 0), 0.35f, 0.4f,
                 {0.45f, 0.35f, 0.25f});
    drawSphere(s, center + glm::vec3(0, 0.85f, 0), 0.55f, {0.7f, 0.85f, 1.0f},
               true);

    for (int c = 0; c < 4; c++) {
      float ca = glm::radians(c * 90.0f);
      drawCube(s,
               center + glm::vec3(cos(ca) * radius * 0.55f, 0.2f,
                                  sin(ca) * radius * 0.55f),
               {radius * 0.35f, 0.28f, radius * 0.35f},
               {0.55f + c * 0.05f, 0.15f, 0.15f});
    }
    break;
  }
  case 4: {
    drawCube(s, center + glm::vec3(0, 1.5f, 0), {0.12f, 3.2f, 0.12f},
             {0.75f, 0.70f, 0.55f});
    drawCube(s, center + glm::vec3(0, 0.9f, 0), {1.4f, 0.18f, 0.18f},
             {0.55f, 0.45f, 0.30f});
    drawSphere(s, center + glm::vec3(0, 0.55f, 0), 0.22f,
               {0.75f, 0.65f, 0.30f});

    for (int t = 0; t < 3; t++) {
      float ta = glm::radians(t * 120.0f);
      drawCube(s,
               center + glm::vec3(cos(ta) * radius * 0.55f, 0.5f,
                                  sin(ta) * radius * 0.55f),
               {0.6f, 1.0f, 0.4f}, {0.25f, 0.20f, 0.15f});
      drawSphere(s,
                 center + glm::vec3(cos(ta) * radius * 0.55f, 1.2f,
                                    sin(ta) * radius * 0.55f),
                 0.3f, {0.85f, 0.72f, 0.25f}, true);
    }
    break;
  }
  case 5: {
    drawCube(s, center + glm::vec3(0, 1.0f, 0), {0.22f, 2.2f, 0.22f},
             {0.28f, 0.28f, 0.28f});
    for (int c = 0; c < 4; c++) {
      float ca = glm::radians(c * 90.0f);
      drawCube(s, center + glm::vec3(cos(ca) * 0.85f, 0.5f, sin(ca) * 0.85f),
               {0.85f, 0.15f, 0.15f}, {0.32f, 0.30f, 0.28f});
    }
    drawCube(s, center + glm::vec3(radius * 0.7f, 1.2f, 0),
             {0.25f, 0.8f, 0.35f}, {0.6f, 0.45f, 0.15f}, true);
    break;
  }
  case 6: {
    drawCube(s, center + glm::vec3(0, 0.35f, -radius * 0.3f),
             {radius * 0.85f, 0.7f, radius * 0.45f}, {0.35f, 0.22f, 0.12f});
    drawCube(s, center + glm::vec3(0, 0.85f, -radius * 0.3f),
             {radius * 0.4f, 0.4f, 0.1f}, {0.5f, 0.45f, 0.38f});

    for (int p = 0; p < 3; p++) {
      float pa = glm::radians(-30.0f + p * 30.0f);
      drawCube(s,
               center + glm::vec3(cos(pa) * radius * 0.82f, 1.0f,
                                  sin(pa) * radius * 0.82f),
               {1.2f, 1.6f, 0.15f}, {0.35f, 0.28f, 0.18f});
      drawCube(s,
               center + glm::vec3(cos(pa) * radius * 0.82f, 1.0f,
                                  sin(pa) * radius * 0.82f),
               {0.9f, 1.2f, 0.18f}, {0.55f + p * 0.1f, 0.45f, 0.35f});
    }
    break;
  }
  case 7: {
    for (int o = 0; o < 5; o++) {
      float oa = glm::radians(o * 72.0f);
      drawCylinder(s,
                   center + glm::vec3(cos(oa) * radius * 0.65f, 0.25f,
                                      sin(oa) * radius * 0.65f),
                   0.12f, 1.4f, {0.42f, 0.32f, 0.22f});
      drawCube(s,
               center + glm::vec3(cos(oa) * radius * 0.65f, 1.55f,
                                  sin(oa) * radius * 0.65f),
               {0.55f, 0.12f, 0.4f}, {0.40f, 0.30f, 0.20f});
      drawSphere(s,
                 center + glm::vec3(cos(oa) * radius * 0.65f, 1.85f,
                                    sin(oa) * radius * 0.65f),
                 0.28f, {0.88f, 0.85f, 0.82f});
      drawSphere(s,
                 center + glm::vec3(cos(oa) * radius * 0.65f, 2.18f,
                                    sin(oa) * radius * 0.65f),
                 0.18f, {0.80f, 0.76f, 0.72f});
    }
    break;
  }
  }
}

void drawStarsLayer(GLuint s) {
  srand(42);
  for (int i = 0; i < 500; i++) {
    float x = (rand() % 4000) - 2000.0f;
    float y = (rand() % 1000) + 300.0f;
    float z = (rand() % 4000) - 2000.0f;
    if (x * x + z * z < 300000)
      continue;
    float scale = (rand() % 10) * 0.3f + 0.8f;
    drawSphere(s, {x, y, z}, scale, {0.9f, 0.95f, 1.0f}, true);
  }
}

void drawSkySphere(GLuint s) {
  glUniform1i(glGetUniformLocation(s, "isSky"), 1);
  drawEllipsoid(s, {0, 0, 0}, {3000.0f, 3000.0f, 3000.0f}, {0.0f, 0.0f, 0.0f});
  glUniform1i(glGetUniformLocation(s, "isSky"), 0);
}

void drawMountainTerrain(GLuint s) {

}

void drawMagicalForest(GLuint s) {
  GLuint bark   = forestBarkTex   ? forestBarkTex   : wingStoneDarkTex;
  GLuint leaves = forestLeavesTex ? forestLeavesTex : wallTex;

  const float FENCE_GAP   = 85.0f;   
  const float DIST_NEAR   = FENCE_RADIUS + FENCE_GAP;
  const float DIST_FAR    = 2800.0f;

  const float TREE_SEP_BASE = 28.0f; 

  const int MAX_TREES     = 320; 
  const int MAX_ATTEMPTS  = 520; 

  struct TreePos { float x, z, excl; };
  static std::vector<TreePos> placed; 
  placed.clear();
  placed.reserve(MAX_TREES);

  int accepted = 0;
  for (int i = 0; i < MAX_ATTEMPTS && accepted < MAX_TREES; i++) {

    float angle = treeRand(i, 1) * glm::two_pi<float>();

    float t     = powf(treeRand(i, 3), 0.75f);
    float dist  = DIST_NEAR + t * (DIST_FAR - DIST_NEAR);
    float x = cosf(angle) * dist;
    float z = sinf(angle) * dist;

    if (fabsf(x) < 50.0f && z > 160.0f && z < DIST_FAR)
      continue;

    if (sqrtf(x*x + z*z) < DIST_NEAR)
      continue;

    int specIdx = (int)(treeRand(i, 5) * 3.99f);

    float h      = 17.0f + treeRand(i, 11) * 9.0f;
    float trunkR = 3.8f  + treeRand(i, 13) * 3.0f; 

    float excl = trunkR * 4.5f + TREE_SEP_BASE;

    bool collision = false;
    for (const auto& p : placed) {
      float dx = x - p.x, dz = z - p.z;
      float minSep = (excl + p.excl) * 0.5f;
      if (dx*dx + dz*dz < minSep * minSep) {
        collision = true;
        break;
      }
    }
    if (collision) continue;

    placed.push_back({x, z, excl});
    accepted++;

    int depth = (dist < 900.0f) ? 5 : 4; 
    int seed  = i * 137 + specIdx * 31;

    drawFractalTree(s, {x, -40.0f, z}, h, trunkR, bark, leaves, depth, seed, specIdx);

    {
      float patchR = trunkR * (4.0f + treeRand(i, 23) * 3.0f);

      glm::vec3 mossCol(
        0.05f + treeRand(i, 31) * 0.06f,
        0.16f + treeRand(i, 33) * 0.12f,
        0.04f + treeRand(i, 35) * 0.05f);
      drawDisk(s, {x, -39.5f, z}, patchR, mossCol, false, forestLeavesTex,
               glm::vec2(patchR * 0.12f));
    }

    if (accepted % 4 == 0) {
      float bx = x + (treeRand(i, 17) - 0.5f) * (excl * 0.6f);
      float bz = z + (treeRand(i, 19) - 0.5f) * (excl * 0.6f);

      int colIdx = accepted % 3;
      glm::vec3 glowCol = (colIdx == 0) ? glm::vec3(0.10f, 0.90f, 0.45f)
                        : (colIdx == 1) ? glm::vec3(0.60f, 0.12f, 0.90f)
                                        : glm::vec3(0.95f, 0.65f, 0.10f);
      float orbR = 0.45f + treeRand(i, 21) * 0.70f;

      drawSphere(s, {bx, -37.5f, bz}, orbR, glowCol, true);
    }
  }
}

void drawMassiveBaseRock(GLuint s) {

  glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -48.0f, 0.0f));
  m = glm::scale(m, glm::vec3(6000.0f, 15.0f, 6000.0f)); 
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(
      glGetUniformLocation(s, "objectColor"), 1,
      glm::value_ptr(glm::vec3(0.18f, 0.17f, 0.16f))); 
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, cliffRockTex,
                 glm::vec2(80.0f, 80.0f)); 
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);
}

void drawHillFrustum(GLuint s, glm::vec3 topCenter, float topW, float topD,
                     float depth) {
  GLuint grass = grassyHillTex ? grassyHillTex : wallTex;
  GLuint rock = cliffRockTex ? cliffRockTex : wallTex;

  glm::mat4 m =
      glm::translate(glm::mat4(1.0f),
                     glm::vec3(topCenter.x, topCenter.y - depth, topCenter.z));
  m = glm::scale(m, glm::vec3(topW * 0.5f, depth, topD * 0.5f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.24f, 0.28f, 0.22f)));
  glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  setTexUniforms(s, rock, glm::vec2(topW * 0.1f, depth * 0.1f));
  glBindVertexArray(rectFrustumVAO);
  glDrawArrays(GL_TRIANGLES, 0, rectFrustumVerticesCount);

  drawCube(s, {topCenter.x, topCenter.y, topCenter.z}, {topW, 0.6f, topD},
           {0.35f, 0.45f, 0.35f}, false, outsideTex,
           glm::vec2(topW * 0.1f, topD * 0.1f));

  m = glm::translate(glm::mat4(1.0f), topCenter);
  m = glm::scale(m, glm::vec3(topW, 0.2f, topD));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(m));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.28f, 0.40f, 0.24f)));
  setTexUniforms(s, grass, glm::vec2(topW * 0.1f, topD * 0.1f));
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);
}

void startSortingCeremony() {
  srand((unsigned int)time(NULL));
  g_sortingActive = true;
  g_sortingStartTime = glfwGetTime();
  g_sortingHouse = rand() % 4;

  float hallCenterZ = 135.0f;
  float hallWidth = 90.0f;
  float tableD = 2.5f;

  int tableSide = (rand() % 2 == 0) ? -1 : 1;
  int tableIdx = rand() % 8;
  int frontBack = (rand() % 2 == 0) ? -1 : 1;
  int chairIdx = rand() % 8;

  float tx = tableSide * hallWidth / 4.0f;
  float tz = hallCenterZ - 45.0f + tableIdx * 12.0f;
  float cz = tz + frontBack * (tableD * 0.5f + 0.6f);
  float cx = tx - 6.3f + chairIdx * 1.8f;

  g_sortingChairPos = glm::vec3(cx, HILL_A_Y + 1.05f + 0.6f, cz);
}

void drawHouseFlag(GLuint s, glm::vec3 seatPos, int houseID) {
  const glm::vec3 hCol[4] = {{0.55f, 0.12f, 0.12f},
                             {0.12f, 0.42f, 0.18f},
                             {0.18f, 0.22f, 0.55f},
                             {0.55f, 0.48f, 0.12f}};
  glm::vec3 darkPole(0.15f, 0.15f, 0.15f);
  drawCube(s, seatPos + glm::vec3(0.55f, 1.8f, 0.55f), {0.06f, 3.8f, 0.06f},
           darkPole);
  drawCube(s, seatPos + glm::vec3(1.15f, 3.4f, 0.55f), {1.2f, 0.8f, 0.04f},
           hCol[houseID]);
}

void drawSortingHat(GLuint s, glm::vec3 pos) {
  glm::vec3 darkBrown(0.22f, 0.14f, 0.08f);
  drawCylinder(s, pos, 0.9f, 0.08f, darkBrown);
  drawCone(s, pos + glm::vec3(0, 0.05f, 0), 0.5f, 1.4f, darkBrown);
}

bool isInsideCastle(glm::vec3 pos) {
  if (pos.x >= -30.0f && pos.x <= 30.0f && pos.y >= HILL_A_Y &&
      pos.y <= HILL_A_Y + 36.0f && pos.z >= 50.0f && pos.z <= 130.0f)
    return true;
  if (pos.x >= -200.0f && pos.x <= -140.0f && pos.y >= HILL_D_Y &&
      pos.y <= HILL_D_Y + 44.0f && pos.z >= -150.0f && pos.z <= -90.0f)
    return true;

  if (pos.x >= 220.0f && pos.x <= 260.0f && pos.y >= HILL_C_Y &&
      pos.y <= HILL_C_Y + 45.0f && pos.z >= -60.0f && pos.z <= -20.0f)
    return true;

  if (pos.x >= -260.0f && pos.x <= -200.0f && pos.y >= HILL_D_Y &&
      pos.y <= HILL_D_Y + 45.0f && pos.z >= 40.0f && pos.z <= 100.0f)
    return true;

  if (pos.x >= 190.0f && pos.x <= 230.0f && pos.y >= HILL_D_Y &&
      pos.y <= HILL_D_Y + 45.0f && pos.z >= 120.0f && pos.z <= 180.0f)
    return true;
  float dx = pos.x - 0.0f, dz = pos.z - (-22.5f);
  if (dx * dx + dz * dz <= 18.0f * 18.0f && pos.y >= HILL_B_Y &&
      pos.y <= HILL_B_Y + 150.0f)
    return true;
  float ax = pos.x - (125.0f), az = pos.z - (-155.0f);
  if (ax * ax + az * az <= 20.0f * 20.0f && pos.y >= HILL_E_Y &&
      pos.y <= HILL_E_Y + 240.0f)
    return true;
  return false;
}

void drawHeadmasterHouse(GLuint s, glm::vec3 base) {
  glm::vec3 wCol(0.5f, 0.45f, 0.4f);
  GLuint inTex = insideTex;

  const float winCentreZ = 0.0f;   
  const float winCentreY = 30.0f;  
  const float winW = 9.0f;
  const float winH = 14.0f;

  std::vector<Cutout> leftCutouts  = {{ winCentreZ, winW, winCentreY - winH*0.5f, winCentreY + winH*0.5f }};
  std::vector<Cutout> rightCutouts = {{ winCentreZ, winW, winCentreY - winH*0.5f, winCentreY + winH*0.5f }};

  float doorWidth  = 10.0f;
  float doorHeight = 22.0f;
  std::vector<Cutout> frontCutouts = {{ 0.0f, doorWidth, 0.0f, doorHeight }};
  std::vector<Cutout> backCutouts;  

  drawWallWithCutouts(s, base + glm::vec3(-19.5f, 0, 0), 35.0f, 60.0f, 1.0f, true,  leftCutouts,  wCol, wallTex, inTex);
  drawWallWithCutouts(s, base + glm::vec3( 19.5f, 0, 0), 35.0f, 60.0f, 1.0f, true,  rightCutouts, wCol, wallTex, inTex);
  drawWallWithCutouts(s, base + glm::vec3(0, 0, 17.5f),  38.0f, 60.0f, 1.0f, false, frontCutouts, wCol, wallTex, inTex);

  float backGateMove = 45.0f * g_secretRoomProgress;
  drawCube(s, base + glm::vec3(0.0f, 19.0f - backGateMove, -17.5f),
           glm::vec3(38.0f, 38.0f, 1.0f), glm::vec3(0.42f, 0.38f, 0.35f), false, wallTex, glm::vec2(6.0f, 5.0f));
  float doorMove = 35.0f * g_secretRoomProgress;
  drawCube(s, base + glm::vec3(0.0f, 49.0f + doorMove, -17.5f),
           glm::vec3(38.0f, 22.0f, 1.0f), glm::vec3(0.42f, 0.38f, 0.35f), false, wallTex, glm::vec2(6.0f, 3.0f));

  drawCube(s, base + glm::vec3(0.0f,  0.5f, 0.0f), glm::vec3(38.0f, 1.0f, 35.0f), wCol, false, wallTex, glm::vec2(6.0f, 6.0f));
  drawCube(s, base + glm::vec3(0.0f, 59.5f, 0.0f), glm::vec3(38.0f, 1.0f, 35.0f), wCol, false, wallTex, glm::vec2(6.0f, 6.0f));

  drawCastleDoor(s, base + glm::vec3(-doorWidth*0.5f, 0.0f, 17.5f), doorAngle, {doorWidth*0.5f, doorHeight, 1.2f}, false, 0.0f);
  drawCastleDoor(s, base + glm::vec3( doorWidth*0.5f, 0.0f, 17.5f), doorAngle, {doorWidth*0.5f, doorHeight, 1.2f}, true,  0.0f);

  drawPyramid(s, base + glm::vec3(0, 60.0f, 0), glm::vec3(44.0f, 35.0f, 40.0f),
              glm::vec3(0.3f, 0.25f, 0.25f), roofTex, glm::vec2(6.0f, 5.0f));
  drawCube(s, base + glm::vec3(-12.0f, 75.0f, -8.0f), glm::vec3(4.0f, 25.0f, 4.0f), glm::vec3(0.4f, 0.35f, 0.3f), false, wallTex, glm::vec2(1.0f, 4.0f));
  drawCube(s, base + glm::vec3( 12.0f, 75.0f,  8.0f), glm::vec3(4.0f, 25.0f, 4.0f), glm::vec3(0.4f, 0.35f, 0.3f), false, wallTex, glm::vec2(1.0f, 4.0f));

  drawHangingLight(s, base + glm::vec3(-7.5f, 25.0f, 18.0f), 3.0f);
  drawHangingLight(s, base + glm::vec3( 7.5f, 25.0f, 18.0f), 3.0f);
  drawHangingLight(s, base + glm::vec3(-21.0f, 62.0f, 19.0f), 4.0f);
  drawHangingLight(s, base + glm::vec3( 21.0f, 62.0f, 19.0f), 4.0f);
  drawHangingLight(s, base + glm::vec3(-21.0f, 62.0f,-19.0f), 4.0f);
  drawHangingLight(s, base + glm::vec3( 21.0f, 62.0f,-19.0f), 4.0f);

  drawGothicWindow(s, base + glm::vec3(-19.5f, winCentreY, winCentreZ),
                   winW, winH, 1.5f, -90.0f, windowAngle);

  drawGothicWindow(s, base + glm::vec3( 19.5f, winCentreY, winCentreZ),
                   winW, winH, 1.5f, 90.0f, windowAngle);
}

void drawHeadmasterHouseInterior(GLuint s, glm::vec3 base) {
  float firstFloorY = 5.0f;
  float secondFloorY = 38.0f;
  glm::vec3 roomCenter = base + glm::vec3(0, firstFloorY, 0);

  drawCube(s, roomCenter, glm::vec3(38.0f, 1.0f, 34.0f),
           glm::vec3(0.5f, 0.35f, 0.2f), false, floorTex,
           glm::vec2(6.0f, 5.0f));

  glm::vec3 stairBase = base + glm::vec3(-12.0f, firstFloorY, -10.0f);
  float t = (float)glfwGetTime() * 0.4f;
  int numSteps = 32;
  float stairHeight = secondFloorY - firstFloorY;
  for (int i = 0; i < numSteps; i++) {
    float h = (i / (float)numSteps) * stairHeight;
    float ang = (i / (float)numSteps) * glm::two_pi<float>() * 1.5f + t;
    glm::vec3 stepPos =
        stairBase + glm::vec3(cosf(ang) * 4.5f, h, sinf(ang) * 4.5f);
    glm::mat4 sm = glm::translate(glm::mat4(1), stepPos);
    sm = glm::rotate(sm, -ang, glm::vec3(0, 1, 0));
    sm = glm::scale(sm, glm::vec3(5.0f, 0.6f, 2.5f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(sm));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.40f, 0.41f, 0.45f)));
    setTexUniforms(s, stairTex, glm::vec2(1.0f, 0.5f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  float sx = -12.0f; 
  float sz = -10.0f;
  float sr = 5.2f; 

  float z1 = -17.0f, z2 = sz - sr; 
  if(z2 > z1) drawCube(s, base + glm::vec3(0.0f, secondFloorY, (z1+z2)*0.5f), 
           glm::vec3(38.0f, 1.2f, z2-z1), glm::vec3(0.5f, 0.35f, 0.2f), false, floorTex, glm::vec2(6.0f, 2.0f));

  float z3 = sz + sr, z4 = 17.0f;  
  if(z4 > z3) drawCube(s, base + glm::vec3(0.0f, secondFloorY, (z3+z4)*0.5f), 
           glm::vec3(38.0f, 1.2f, z4-z3), glm::vec3(0.5f, 0.35f, 0.2f), false, floorTex, glm::vec2(6.0f, 2.0f));

  float x1 = sx + sr, x2 = 19.0f;  
  if(x2 > x1) drawCube(s, base + glm::vec3((x1+x2)*0.5f, secondFloorY, sz), 
           glm::vec3(x2-x1, 1.2f, z3-z2), glm::vec3(0.5f, 0.35f, 0.2f), false, floorTex, glm::vec2(4.0f, 1.5f));

  float x3 = -19.0f, x4 = sx - sr; 
  if(x4 > x3 + 0.1f) drawCube(s, base + glm::vec3((x3+x4)*0.5f, secondFloorY, sz), 
           glm::vec3(x4-x3, 1.2f, z3-z2), glm::vec3(0.5f, 0.35f, 0.2f), false, floorTex, glm::vec2(1.0f, 1.5f));

  glm::vec3 firePos = base + glm::vec3(16.0f, firstFloorY + 6.0f, 0.0f);
  drawCube(s, firePos, glm::vec3(4.0f, 12.0f, 10.0f),
           glm::vec3(0.45f, 0.45f, 0.48f), false, wallTex,
           glm::vec2(1.0f, 2.0f));

  glm::vec3 fireboxCenter = base + glm::vec3(15.5f, firstFloorY + 3.0f, 0.0f);
  drawCube(s, fireboxCenter, glm::vec3(3.2f, 6.0f, 7.0f), glm::vec3(0.05f));

  if (g_fireplaceActive) {
    float t_fire = (float)glfwGetTime();
    glm::vec3 fireFloor = base + glm::vec3(15.5f, firstFloorY + 0.8f, 0.0f);

    drawCube(s, fireFloor, glm::vec3(2.0f, 0.4f, 3.0f), glm::vec3(0.22f, 0.12f, 0.06f));

    float flicker = 0.9f + 0.15f * sinf(t_fire * 7.3f);
    drawSphere(s, fireFloor + glm::vec3(0, 1.2f, 0), 1.2f * flicker, glm::vec3(1.0f, 0.45f, 0.05f), true);
    float flicker2 = 0.85f + 0.2f * sinf(t_fire * 11.1f + 1.5f);
    drawSphere(s, fireFloor + glm::vec3(0.2f, 1.9f, 0.1f), 0.7f * flicker2, glm::vec3(1.0f, 0.80f, 0.15f), true);

    drawSphere(s, fireFloor + glm::vec3(0, 0.5f, 0), 0.45f, glm::vec3(1.0f, 0.25f, 0.02f), true);
  }

  glm::vec3 bookPos = base + glm::vec3(0, firstFloorY + 10.0f, -16.5f);
  drawCube(s, bookPos, glm::vec3(20.0f, 20.0f, 1.5f),
           glm::vec3(0.3f, 0.2f, 0.15f), false, floorTex,
           glm::vec2(3.0f, 3.0f));
  for (int r = 0; r < 4; r++)
    drawCube(s, bookPos + glm::vec3(0, -8.0f + r * 5.0f, 0.8f),
             glm::vec3(19.0f, 0.4f, 1.2f), glm::vec3(0.2f, 0.1f, 0.05f));

  glm::vec3 chairPos = base + glm::vec3(8.0f, firstFloorY + 3.0f, 8.0f);
  drawCube(s, chairPos, glm::vec3(5.0f, 4.0f, 5.0f),
           glm::vec3(0.5f, 0.1f, 0.1f), false, chairTex, glm::vec2(1.0f));
  drawCube(s, chairPos + glm::vec3(0, 4.5f, 2.0f), glm::vec3(5.0f, 5.0f, 1.0f),
           glm::vec3(0.5f, 0.1f, 0.1f), false, chairTex, glm::vec2(1.0f));

  glm::vec3 sBase = base + glm::vec3(0, secondFloorY, 0);

  drawCube(s, sBase + glm::vec3(0, 3.0f, -8.0f), glm::vec3(12.0f, 0.8f, 6.0f),
           glm::vec3(0.25f, 0.15f, 0.1f), false, tableTex,
           glm::vec2(2.0f, 1.0f));

  glm::vec3 pPos = sBase + glm::vec3(-12.0f, 4.0f, -2.0f);
  drawCube(s, pPos - glm::vec3(0, 2.0f, 0), glm::vec3(3.5f, 4.0f, 3.5f),
           glm::vec3(0.55f), false, wallTex, glm::vec2(1.0f));
  drawCube(s, pPos, glm::vec3(5.0f, 1.2f, 5.0f), glm::vec3(0.65f), false,
           wallTex, glm::vec2(1.5f, 0.4f));
  drawCube(s, pPos + glm::vec3(0, 0.8f, 0), glm::vec3(4.5f, 0.2f, 4.5f),
           glm::vec3(0.5f, 0.85f, 1.0f));

  glm::vec3 hatPos = sBase + glm::vec3(14.0f, 6.5f, -8.0f);
  drawCube(s, hatPos - glm::vec3(0, 3.0f, 0), glm::vec3(0.5f, 6.0f, 0.5f),
           glm::vec3(0.2f, 0.1f, 0.05f));
  drawCube(s, hatPos, glm::vec3(4.0f, 0.4f, 4.0f),
           glm::vec3(0.35f, 0.25f, 0.15f), false, floorTex, glm::vec2(1.0f));
  glm::mat4 hm = glm::translate(glm::mat4(1), hatPos + glm::vec3(0, 2.5f, 0));
  hm = glm::scale(hm, glm::vec3(2.5f, 5.0f, 2.5f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(hm));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.38f, 0.28f, 0.18f)));
  setTexUniforms(s, wallTex, glm::vec2(0.5f));
  glBindVertexArray(pyramidVAO);
  glDrawArrays(GL_TRIANGLES, 0, 18);

  glm::vec3 bedBase = sBase + glm::vec3(10.0f, 1.0f, 6.0f); 
  const float bW = 4.5f, bL = 8.0f, bH = 0.5f;
  const float postH = 8.0f, postW = 0.18f;
  const glm::vec3 woodCol(0.32f, 0.18f, 0.08f);
  const glm::vec3 sheetCol(0.95f, 0.92f, 0.88f);
  const glm::vec3 blanketCol(0.52f, 0.10f, 0.10f); 
  const glm::vec3 pillowCol(0.97f, 0.95f, 0.90f);

  drawCube(s, bedBase, {bW, bH, bL}, woodCol, false, floorTex, glm::vec2(1.5f, 2.5f));

  drawCube(s, bedBase + glm::vec3(0, bH + 2.5f, -bL * 0.5f + 0.1f), {bW, 5.0f, 0.25f},
           woodCol, false, floorTex, glm::vec2(1.5f, 1.5f));

  drawCube(s, bedBase + glm::vec3(0, bH + 1.0f, bL * 0.5f - 0.1f), {bW, 2.0f, 0.25f},
           woodCol, false, floorTex, glm::vec2(1.5f, 0.6f));

  drawCube(s, bedBase + glm::vec3(0, bH + 0.55f, 0), {bW - 0.2f, 1.1f, bL - 0.2f},
           glm::vec3(0.78f, 0.72f, 0.68f), false, floorTex, glm::vec2(2.0f, 3.0f));

  drawCube(s, bedBase + glm::vec3(0.1f, bH + 1.2f, 0.5f), {bW - 0.4f, 0.18f, bL - 1.2f},
           blanketCol);

  drawCube(s, bedBase + glm::vec3(0.0f, bH + 1.42f, 0.8f), {bW - 0.1f, 0.07f, bL * 0.35f},
           sheetCol);

  drawCube(s, bedBase + glm::vec3(-1.0f, bH + 1.38f, -bL * 0.38f), {1.6f, 0.25f, 0.7f}, pillowCol);
  drawCube(s, bedBase + glm::vec3( 1.0f, bH + 1.38f, -bL * 0.38f), {1.6f, 0.25f, 0.7f}, pillowCol);

  float px = bW * 0.5f - postW;
  float pz = bL * 0.5f - postW;
  drawCube(s, bedBase + glm::vec3(-px, bH + postH * 0.5f, -pz), {postW, postH, postW}, woodCol);
  drawCube(s, bedBase + glm::vec3( px, bH + postH * 0.5f, -pz), {postW, postH, postW}, woodCol);
  drawCube(s, bedBase + glm::vec3(-px, bH + postH * 0.5f,  pz), {postW, postH, postW}, woodCol);
  drawCube(s, bedBase + glm::vec3( px, bH + postH * 0.5f,  pz), {postW, postH, postW}, woodCol);

  drawCube(s, bedBase + glm::vec3(0, bH + postH, -pz), {bW, postW, postW * 2}, woodCol);
  drawCube(s, bedBase + glm::vec3(0, bH + postH,  pz), {bW, postW, postW * 2}, woodCol);
  drawCube(s, bedBase + glm::vec3(-px, bH + postH, 0), {postW * 2, postW, bL}, woodCol);
  drawCube(s, bedBase + glm::vec3( px, bH + postH, 0), {postW * 2, postW, bL}, woodCol);

  glm::vec3 nsPos = bedBase + glm::vec3(bW * 0.5f + 1.2f, 0, -bL * 0.25f);
  drawCube(s, nsPos + glm::vec3(0, 1.5f, 0), {1.8f, 3.0f, 1.8f},
           woodCol, false, floorTex, glm::vec2(0.5f, 1.0f));

  drawCylinder(s, nsPos + glm::vec3(0, 3.25f, 0), 0.1f, 0.5f, glm::vec3(0.98f, 0.96f, 0.88f));
  drawSphere(s, nsPos + glm::vec3(0, 3.8f, 0), 0.15f, glm::vec3(1.0f, 0.9f, 0.3f), true); 

  glm::vec3 fPos = sBase + glm::vec3(12.0f, 1.0f, 12.0f);
  drawCube(s, fPos + glm::vec3(0, 4.0f, 0), glm::vec3(0.8f, 8.0f, 0.8f),
           glm::vec3(0.85f, 0.75f, 0.25f));
  drawCube(s, fPos + glm::vec3(0, 8.0f, 0), glm::vec3(6.0f, 0.5f, 0.5f),
           glm::vec3(0.85f, 0.75f, 0.25f));
  drawSphere(s, fPos + glm::vec3(0, 9.5f, 0), 1.2f,
             glm::vec3(1.0f, 0.35f, 0.15f), false, wallTex, glm::vec2(1.0f));

  float prog = g_secretRoomProgress;  
  float t_now = (float)glfwGetTime(); 
  if (prog < 0.01f)
    return;

  float slideDist = 0.0f;

  float backWallZ = -30.5f;
  float chamberFloorY = secondFloorY - 1.0f; 

  glm::vec3 chamberBase = base + glm::vec3(0.0f, chamberFloorY, backWallZ);

  glm::vec3 cBase = chamberBase;                         
  float alpha2 = std::min((prog - 0.05f) / 0.95f, 1.0f); 

  glm::vec3 stoneWall(0.18f, 0.20f, 0.16f);
  glm::vec3 wetStone(0.12f, 0.14f, 0.12f);

  drawCube(s, cBase + glm::vec3(0, 0.5f, -24.5f), glm::vec3(40.0f, 1.0f, 70.0f),
           stoneWall, false, slimyStoneTex, glm::vec2(6.0f, 10.5f));

  drawCube(s, cBase + glm::vec3(0, 28.0f, -24.5f),
           glm::vec3(40.0f, 1.0f, 70.0f), wetStone, false, slimyStoneTex,
           glm::vec2(5.0f, 8.4f));

  drawCube(s, cBase + glm::vec3(-20.0f, 14.0f, -24.5f),
           glm::vec3(1.0f, 28.0f, 70.0f), stoneWall, false, slimyStoneTex,
           glm::vec2(8.4f, 4.0f));

  drawCube(s, cBase + glm::vec3(20.0f, 14.0f, -24.5f),
           glm::vec3(1.0f, 28.0f, 70.0f), stoneWall, false, slimyStoneTex,
           glm::vec2(8.4f, 4.0f));

  drawCube(s, cBase + glm::vec3(0, 14.0f, -59.5f),
           glm::vec3(40.0f, 28.0f, 1.0f), wetStone, false, slimyStoneTex,
           glm::vec2(5.0f, 4.0f));

  drawCube(s, cBase + glm::vec3(-10.5f, 14.0f, 10.5f),
           glm::vec3(20.0f, 28.0f, 1.0f), stoneWall, false, slimyStoneTex,
           glm::vec2(3.0f, 4.0f));
  drawCube(s, cBase + glm::vec3(12.5f, 14.0f, 10.5f),
           glm::vec3(15.0f, 28.0f, 1.0f), stoneWall, false, slimyStoneTex,
           glm::vec2(2.0f, 4.0f));
  drawCube(s, cBase + glm::vec3(0, 24.5f, 10.5f), glm::vec3(40.0f, 7.0f, 1.0f),
           stoneWall, false, slimyStoneTex, glm::vec2(5.0f, 1.0f));

  glUniform1i(glGetUniformLocation(s, "isWater"), 1);
  drawCube(s, cBase + glm::vec3(0.0f, 1.1f, -20.0f),
           glm::vec3(6.0f, 0.12f, 20.0f), glm::vec3(0.08f, 0.20f, 0.18f));
  drawCube(s, cBase + glm::vec3(-5.5f, 1.1f, -42.0f),
           glm::vec3(3.5f, 0.12f, 12.0f), glm::vec3(0.08f, 0.20f, 0.18f));
  drawCube(s, cBase + glm::vec3(4.0f, 1.1f, -50.0f),
           glm::vec3(2.5f, 0.12f, 8.0f), glm::vec3(0.08f, 0.20f, 0.18f));
  glUniform1i(glGetUniformLocation(s, "isWater"), 0);

  for (int col = 0; col < 3; col++) {
    float colZ = -12.0f - col * 15.0f;
    for (int side : {-1, 1}) {
      float colX = side * 12.5f;
      glm::vec3 pillarBase = cBase + glm::vec3(colX, 1.0f, colZ);

      drawCylinder(s, pillarBase, 1.8f, 22.0f, glm::vec3(0.18f, 0.22f, 0.15f),
                   false, snakeScalesTex, glm::vec2(2.0f, 5.0f));

      for (int ring = 0; ring < 5; ring++) {
        float ry = 2.0f + ring * 4.0f;
        glm::mat4 rm =
            glm::translate(glm::mat4(1), pillarBase + glm::vec3(0, ry, 0));
        rm = glm::rotate(rm, glm::radians(ring * 18.0f), glm::vec3(0, 1, 0));
        rm = glm::scale(rm, glm::vec3(2.2f, 0.55f, 2.2f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                           glm::value_ptr(rm));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                     glm::value_ptr(glm::vec3(0.12f, 0.38f, 0.15f)));
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
        setTexUniforms(s, wallTex, glm::vec2(0.5f));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
      }

      drawSphere(s, pillarBase + glm::vec3(0, 23.5f, 0), 2.0f,
                 glm::vec3(0.82f, 0.80f, 0.72f));
      drawSphere(s, pillarBase + glm::vec3(0, 22.5f, side < 0 ? 1.0f : -1.0f),
                 0.7f, glm::vec3(0.05f, 0.05f, 0.05f)); 
    }
  }

  {
    glm::vec3 diaryPos = cBase + glm::vec3(8.5f, 2.8f, -5.0f);

    drawCylinder(s, diaryPos - glm::vec3(0, 2.2f, 0), 0.5f, 2.5f,
                 glm::vec3(0.25f, 0.18f, 0.12f));
    drawCube(s, diaryPos - glm::vec3(0, 0.2f, 0), glm::vec3(2.8f, 0.35f, 0.2f),
             glm::vec3(0.25f, 0.18f, 0.12f)); 

    glm::mat4 bookM =
        glm::translate(glm::mat4(1), diaryPos + glm::vec3(0, 0.5f, 0));
    bookM = glm::rotate(bookM, glm::radians(-15.0f),
                        glm::vec3(1, 0, 0)); 
    bookM = glm::scale(bookM, glm::vec3(1.8f, 0.25f, 2.4f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(bookM));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.40f, 0.05f, 0.05f)));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    setTexUniforms(s, roofTex, glm::vec2(0.5f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glm::mat4 inkM =
        glm::translate(glm::mat4(1), diaryPos + glm::vec3(0, 0.64f, 0));
    inkM = glm::rotate(inkM, glm::radians(-15.0f), glm::vec3(1, 0, 0));
    inkM = glm::scale(inkM, glm::vec3(1.2f, 0.05f, 0.18f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(inkM));
    float inkPulse = 0.5f + 0.5f * sinf(t_now * 2.5f);
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.3f, 0.9f, 0.4f) * inkPulse));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), inkPulse * 1.5f);
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
  }

  {
    srand(2023);
    int numSpiders = 12;
    for (int i = 0; i < numSpiders; i++) {
      float baseAngle = (rand() % 360) * glm::pi<float>() / 180.0f;
      float baseDist = 2.0f + (rand() % 5) * 0.8f;

      float flee = g_chamberSpiderEscapeT * (1.5f + (rand() % 3) * 0.5f);
      float spiderX = cosf(baseAngle) * (baseDist + flee);
      float spiderZ = -5.0f + sinf(baseAngle) * (baseDist + flee) * 0.5f;

      spiderX = glm::clamp(spiderX, -15.0f, 15.0f);
      glm::vec3 spPos = cBase + glm::vec3(spiderX, 1.2f, spiderZ);

      drawSphere(s, spPos, 0.5f, glm::vec3(0.08f, 0.06f, 0.06f));

      for (int leg = 0; leg < 8; leg++) {
        float la = glm::radians(leg * 45.0f);
        glm::vec3 legEnd =
            spPos + glm::vec3(cosf(la) * 1.1f, -0.3f, sinf(la) * 1.1f);
        glm::vec3 legMid = (spPos + legEnd) * 0.5f;
        float legLen = glm::length(legEnd - spPos);
        glm::mat4 lm = glm::translate(glm::mat4(1), legMid);
        lm = glm::rotate(lm, la, glm::vec3(0, 1, 0));
        lm = glm::scale(lm, glm::vec3(0.08f, 0.08f, legLen));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                           glm::value_ptr(lm));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                     glm::value_ptr(glm::vec3(0.06f, 0.05f, 0.05f)));
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
        setTexUniforms(s, wallTex, glm::vec2(0.2f));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
      }
    }
  }

  {
    for (int ri = 0; ri < 3; ri++) {
      float rz = -55.0f - ri * 5.0f;
      float rx = (ri % 2 == 0) ? -9.0f : 9.0f;
      glm::vec3 roosPos = cBase + glm::vec3(rx, 1.2f, rz);

      drawSphere(s, roosPos, 1.0f, glm::vec3(0.85f, 0.82f, 0.78f));

      drawSphere(s, roosPos + glm::vec3(0.9f, 0.4f, 0.0f), 0.55f,
                 glm::vec3(0.80f, 0.78f, 0.72f));

      drawCone(s, roosPos + glm::vec3(0.9f, 0.8f, 0.0f), 0.2f, 0.6f,
               glm::vec3(0.85f, 0.10f, 0.10f));

      drawCube(s, roosPos + glm::vec3(-0.4f, 0.3f, 0.0f),
               glm::vec3(1.4f, 0.3f, 0.8f), glm::vec3(0.82f, 0.80f, 0.75f));

      if (g_chamberRoosterCrow) {
        float rippleR = g_chamberRoosterCrowT * 18.0f;
        float rippleA = std::max(0.0f, 1.0f - g_chamberRoosterCrowT / 3.0f);
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), rippleA * 0.9f);
        drawCylinder(s, roosPos + glm::vec3(0, 0.5f, 0), rippleR, 0.6f,
                     glm::vec3(1.0f, 0.95f, 0.60f) * rippleA, true);
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
      }
    }
  }

  {
    int numSegs = 28;
    float bodyLen = 65.0f;
    float swayAmp = 2.0f;
    float swaySpd = 0.6f;
    for (int seg = 0; seg < numSegs; seg++) {
      float t0 = seg / (float)numSegs;

      float bx = sinf(t0 * glm::pi<float>() * 1.5f +
                      g_chamberBasiliskSwayT * swaySpd) *
                 swayAmp;
      float bz = -10.0f - t0 * bodyLen;
      float by = 2.5f + sinf(t0 * glm::pi<float>() * 3.0f) *
                            1.2f;    
      float segR = 2.8f - t0 * 0.8f; 
      glm::vec3 segPos = cBase + glm::vec3(bx, by, bz);
      drawSphere(s, segPos, segR, glm::vec3(0.22f, 0.38f, 0.18f + t0 * 0.06f));

      if (seg % 3 == 0) {
        drawSphere(s, segPos + glm::vec3(segR * 0.7f, 0, 0), segR * 0.35f,
                   glm::vec3(0.12f, 0.28f, 0.10f));
        drawSphere(s, segPos - glm::vec3(segR * 0.7f, 0, 0), segR * 0.35f,
                   glm::vec3(0.12f, 0.28f, 0.10f));
      }
    }

    glm::vec3 headPos =
        cBase + glm::vec3(sinf(g_chamberBasiliskSwayT * swaySpd + 0.5f) *
                              swayAmp * 1.5f,
                          6.0f + sinf(g_chamberBasiliskSwayT * 0.4f) * 1.5f,
                          -8.0f);
    drawSphere(s, headPos, 3.8f, glm::vec3(0.25f, 0.42f, 0.18f)); 
    drawSphere(s, headPos + glm::vec3(0, 0, 3.5f), 2.8f,
               glm::vec3(0.28f, 0.45f, 0.18f)); 

    glUniform1f(glGetUniformLocation(s, "emissiveFactor"),
                1.2f + 0.4f * sinf(t_now * 3.0f));
    drawSphere(s, headPos + glm::vec3(-1.8f, 1.2f, 2.0f), 0.9f,
               glm::vec3(2.0f, 1.5f, 0.0f), true);
    drawSphere(s, headPos + glm::vec3(1.8f, 1.2f, 2.0f), 0.9f,
               glm::vec3(2.0f, 1.5f, 0.0f), true);

    drawSphere(s, headPos + glm::vec3(-1.8f, 1.2f, 2.6f), 0.32f,
               glm::vec3(0.02f, 0.01f, 0.01f), true);
    drawSphere(s, headPos + glm::vec3(1.8f, 1.2f, 2.6f), 0.32f,
               glm::vec3(0.02f, 0.01f, 0.01f), true);
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);

    glm::mat4 tongM =
        glm::translate(glm::mat4(1), headPos + glm::vec3(0, -0.8f, 5.0f));
    tongM = glm::scale(tongM, glm::vec3(0.3f, 0.15f, 2.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(tongM));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.95f, 0.15f, 0.15f)));
    glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    setTexUniforms(s, roofTex, glm::vec2(0.5f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glm::mat4 lForkM =
        glm::translate(glm::mat4(1), headPos + glm::vec3(-0.4f, -0.8f, 6.8f));
    lForkM = glm::rotate(lForkM, glm::radians(-20.0f), glm::vec3(0, 1, 0));
    lForkM = glm::scale(lForkM, glm::vec3(0.15f, 0.1f, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(lForkM));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.95f, 0.15f, 0.15f)));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glm::mat4 rForkM =
        glm::translate(glm::mat4(1), headPos + glm::vec3(0.4f, -0.8f, 6.8f));
    rForkM = glm::rotate(rForkM, glm::radians(20.0f), glm::vec3(0, 1, 0));
    rForkM = glm::scale(rForkM, glm::vec3(0.15f, 0.1f, 1.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(rForkM));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.95f, 0.15f, 0.15f)));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }

  {
    glm::vec3 statBase = cBase + glm::vec3(0.0f, 1.0f, -57.0f);

    drawCube(s, statBase, glm::vec3(12.0f, 3.0f, 8.0f),
             glm::vec3(0.28f, 0.26f, 0.22f), false, wallTex, glm::vec2(2.0f));

    drawCylinder(s, statBase + glm::vec3(0, 3.0f, 0), 4.0f, 18.0f,
                 glm::vec3(0.30f, 0.28f, 0.24f), false, wallTex,
                 glm::vec2(1.0f, 3.0f));

    drawCube(s, statBase + glm::vec3(0, 20.5f, 0), glm::vec3(13.0f, 2.5f, 6.0f),
             glm::vec3(0.34f, 0.30f, 0.26f));

    drawCylinder(s, statBase + glm::vec3(0, 22.5f, 0), 1.8f, 3.5f,
                 glm::vec3(0.30f, 0.28f, 0.24f));

    drawSphere(s, statBase + glm::vec3(0, 27.5f, 0), 5.0f,
               glm::vec3(0.33f, 0.30f, 0.26f));

    for (int sc = 0; sc < 6; sc++) {
      float sa = glm::radians(sc * 60.0f + t_now * 15.0f);
      float sy = 5.0f + sc * 2.0f;
      glm::vec3 scPos =
          statBase + glm::vec3(cosf(sa) * 3.8f, sy, sinf(sa) * 3.8f);
      drawSphere(s, scPos, 0.8f, glm::vec3(0.08f, 0.50f, 0.15f));
    }

    float mouthOpen = g_chamberStatueMouth; 
    float jawDrop = mouthOpen * 4.5f;       

    glm::vec3 upperJaw = statBase + glm::vec3(0, 23.5f, 5.5f);
    drawCube(s, upperJaw, glm::vec3(6.0f, 2.0f, 3.0f),
             glm::vec3(0.28f, 0.26f, 0.22f));

    for (int tooth = -2; tooth <= 2; tooth++) {
      drawCone(s, upperJaw + glm::vec3(tooth * 1.1f, -1.5f, 0.5f), 0.38f, 1.0f,
               glm::vec3(0.90f, 0.88f, 0.82f));
    }

    glm::vec3 lowerJaw = statBase + glm::vec3(0, 23.5f - jawDrop, 5.5f);
    drawCube(s, lowerJaw, glm::vec3(6.0f, 2.0f, 3.0f),
             glm::vec3(0.28f, 0.26f, 0.22f));

    for (int tooth = -2; tooth <= 2; tooth++) {
      drawCone(s, lowerJaw + glm::vec3(tooth * 1.1f, 1.5f, 0.5f), 0.38f, 1.0f,
               glm::vec3(0.88f, 0.86f, 0.80f));
    }

    if (mouthOpen > 0.3f) {
      float throatAlpha = (mouthOpen - 0.3f) / 0.7f;
      drawCylinder(s, statBase + glm::vec3(0, 22.0f, 3.0f), 2.5f * throatAlpha,
                   4.0f, glm::vec3(0.03f, 0.03f, 0.03f));

      glUniform1f(glGetUniformLocation(s, "emissiveFactor"),
                  0.8f + 0.4f * sinf(t_now * 2.0f));
      drawSphere(s, statBase + glm::vec3(-2.2f, 28.5f, 4.0f), 0.8f,
                 glm::vec3(0.1f, 1.5f, 0.2f), true);
      drawSphere(s, statBase + glm::vec3(2.2f, 28.5f, 4.0f), 0.8f,
                 glm::vec3(0.1f, 1.5f, 0.2f), true);
      glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    }
  }

  for (int torch = 0; torch < 6; torch++) {
    float tz = -12.0f - torch * 9.5f;
    for (int side : {-1, 1}) {
      float tx = side * 16.5f;
      glm::vec3 tPos = cBase + glm::vec3(tx, 14.0f, tz);
      drawCylinder(s, tPos, 0.35f, 1.2f, glm::vec3(0.22f, 0.15f, 0.08f));
      float flicker = 0.7f + 0.3f * sinf(t_now * 7.0f + torch * 2.3f + side);
      glUniform1f(glGetUniformLocation(s, "emissiveFactor"), flicker * 0.9f);
      drawSphere(s, tPos + glm::vec3(0, 1.5f, 0), 1.0f,
                 glm::vec3(1.4f * flicker, 0.6f * flicker, 0.05f), true);
      glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    }
  }

  {

    float mistT = t_now * 0.5f;
    for (int m = 0; m < 5; m++) {
      float mx = -15.5f + (m % 2 == 0 ? 0.0f : 31.0f);
      float mz = -20.0f - m * 9.0f;
      float mBob = sinf(mistT + m * 1.2f) * 1.5f;
      float mistAlpha = 0.2f + 0.1f * sinf(mistT * 1.8f + m);
      glUniform1f(glGetUniformLocation(s, "emissiveFactor"), mistAlpha);
      drawSphere(s, cBase + glm::vec3(mx, 4.0f + mBob, mz), 3.5f,
                 glm::vec3(0.0f, 0.6f, 0.15f) * mistAlpha, true);
      glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
    }
  }
}

void drawCoveredBridge(GLuint s, glm::vec3 start, glm::vec3 end) {
  glm::vec3 dir = end - start;
  float len = glm::length(dir);
  float angle = atan2f(-dir.z, dir.x);

  glm::vec3 mid = (start + end) * 0.5f;

  glm::mat4 bm = glm::translate(glm::mat4(1), mid);
  bm = glm::rotate(bm, angle, glm::vec3(0, 1, 0));

  glm::mat4 fm = glm::scale(bm, glm::vec3(len, 2.0f, 14.0f));
  glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                     glm::value_ptr(fm));
  glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
               glm::value_ptr(glm::vec3(0.4f)));
  setTexUniforms(s, floorTex, glm::vec2(len / 10.0f, 1.0f));
  glBindVertexArray(cubeVAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);

  {

    float halfLen = len * 0.5f;
    float crownY = 2.0f + 10.0f; 
    float wallZ  = 7.0f;         

    int vaultSegs = 22; 
    int archSegs  = 16; 
    float wallTopY = 20.0f; 
    float stoneR_col = 0.36f, stoneG_col = 0.33f, stoneB_col = 0.29f;
    glm::vec3 vaultColor(stoneR_col, stoneG_col, stoneB_col);
    for (int i = 0; i < vaultSegs; i++) {
      float xA = -halfLen + (float)i       * len / vaultSegs;
      float xB = -halfLen + (float)(i + 1) * len / vaultSegs;

      auto archPt = [&](float x, float t) -> glm::vec3 {
        std::vector<glm::vec3> cp = {
            {x, wallTopY,  -wallZ},
            {x, wallTopY + 7.0f, -wallZ * 0.2f},
            {x, wallTopY + 7.0f,  wallZ * 0.2f},
            {x, wallTopY,   wallZ}};
        return evalBezier(t, cp);
      };
      for (int j = 0; j < archSegs; j++) {
        float t0 = (float)j       / archSegs;
        float t1 = (float)(j + 1) / archSegs;

        glm::vec3 pA0_local = archPt(xA, t0);
        glm::vec3 pA1_local = archPt(xA, t1);
        glm::vec3 pB0_local = archPt(xB, t0);
        glm::vec3 pB1_local = archPt(xB, t1);

        glm::vec4 wA0 = bm * glm::vec4(pA0_local, 1.0f);
        glm::vec4 wA1 = bm * glm::vec4(pA1_local, 1.0f);
        glm::vec4 wB0 = bm * glm::vec4(pB0_local, 1.0f);
        glm::vec4 wB1 = bm * glm::vec4(pB1_local, 1.0f);
        glm::vec3 qA0(wA0), qA1(wA1), qB0(wB0), qB1(wB1);

        glm::vec3 cen = (qA0 + qA1 + qB0 + qB1) * 0.25f;
        glm::vec3 across = ((qA1 + qB1) - (qA0 + qB0)) * 0.5f; 
        glm::vec3 along  = ((qB0 + qB1) - (qA0 + qA1)) * 0.5f; 
        float wid = glm::length(across);
        float lng = glm::length(along);
        if (lng < 0.001f || wid < 0.001f) continue;
        glm::vec3 axX = glm::normalize(along);
        glm::vec3 axZ = glm::normalize(across);
        glm::vec3 axY = glm::normalize(glm::cross(axZ, axX));

        glm::mat4 r(1.0f);
        r[0] = glm::vec4(axX, 0); r[1] = glm::vec4(axY, 0); r[2] = glm::vec4(axZ, 0);
        glm::mat4 panelM = glm::translate(glm::mat4(1.0f), cen) * r *
                           glm::scale(glm::mat4(1.0f), glm::vec3(lng * 1.02f, 0.28f, wid * 1.02f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                           glm::value_ptr(panelM));
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                     glm::value_ptr(vaultColor));
        glUniform1f(glGetUniformLocation(s, "emissiveFactor"), 0.0f);
        setTexUniforms(s, roofTex, glm::vec2(lng * 0.12f, wid * 0.12f));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
      }
    }

    int numRibs = (int)(len / 16.0f) + 1;
    for (int r = 0; r <= numRibs; r++) {
      float xRib = -halfLen + (float)r * len / numRibs;
      int ribSegs = 16;
      for (int j = 0; j < ribSegs; j++) {
        float t0 = (float)j / ribSegs;
        float t1 = (float)(j + 1) / ribSegs;
        std::vector<glm::vec3> ribCp = {
            {xRib, wallTopY, -wallZ},
            {xRib, wallTopY + 7.0f, -wallZ * 0.2f},
            {xRib, wallTopY + 7.0f,  wallZ * 0.2f},
            {xRib, wallTopY,  wallZ}};
        glm::vec3 rA_local = evalBezier(t0, ribCp);
        glm::vec3 rB_local = evalBezier(t1, ribCp);
        glm::vec4 rAw = bm * glm::vec4(rA_local, 1.0f);
        glm::vec4 rBw = bm * glm::vec4(rB_local, 1.0f);
        glm::vec3 rA(rAw), rB(rBw);
        glm::vec3 rMid = (rA + rB) * 0.5f;
        float segL = glm::length(rB - rA);
        if (segL < 0.001f) continue;
        glm::vec3 tang = glm::normalize(rB - rA);

        glm::vec3 yAxis(0, 1, 0);
        glm::mat4 rm2 = glm::translate(glm::mat4(1.0f), rMid);
        if (glm::abs(glm::dot(tang, yAxis)) < 0.999f) {
          glm::vec3 ax = glm::normalize(glm::cross(yAxis, tang));
          float ag = acosf(glm::clamp(glm::dot(yAxis, tang), -1.0f, 1.0f));
          rm2 = glm::rotate(rm2, ag, ax);
        }
        rm2 = glm::scale(rm2, glm::vec3(0.45f, segL * 1.02f, 0.45f));
        glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                           glm::value_ptr(rm2));
        glm::vec3 ribColor(0.28f, 0.25f, 0.22f);
        glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                     glm::value_ptr(ribColor));
        setTexUniforms(s, wallTex, glm::vec2(1.0f));
        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
      }
    }
  }

  int numPillars = int(len / 16.0f);
  if (numPillars < 1)
    numPillars = 1;
  float step = len / numPillars;
  for (int i = 0; i <= numPillars; i++) {
    float xOffset = -len / 2.0f + i * step;

    glm::mat4 pm1 = glm::translate(bm, glm::vec3(xOffset, 10.0f, -6.5f));
    pm1 = glm::scale(pm1, glm::vec3(4.0f, 20.0f, 2.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(pm1));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.5f)));
    setTexUniforms(s, wallTex, glm::vec2(0.5f, 2.0f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glm::mat4 pm2 = glm::translate(bm, glm::vec3(xOffset, 10.0f, 6.5f));
    pm2 = glm::scale(pm2, glm::vec3(4.0f, 20.0f, 2.0f));
    glUniformMatrix4fv(glGetUniformLocation(s, "model"), 1, GL_FALSE,
                       glm::value_ptr(pm2));
    glUniform3fv(glGetUniformLocation(s, "objectColor"), 1,
                 glm::value_ptr(glm::vec3(0.5f)));
    setTexUniforms(s, wallTex, glm::vec2(0.5f, 2.0f));
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glm::vec4 lp1 = bm * glm::vec4(xOffset, 18.0f, -7.5f, 1.0f);
    glm::vec4 lp2 = bm * glm::vec4(xOffset, 18.0f, 7.5f, 1.0f);
    drawHangingLight(s, glm::vec3(lp1), 2.5f);
    drawHangingLight(s, glm::vec3(lp2), 2.5f);
  }
}

void drawCastleFence(GLuint s) {
  const float R = FENCE_RADIUS;
  const float py = FENCE_PILLAR_Y; 
  const float ph = FENCE_PILLAR_H; 
  const float pr = FENCE_PILLAR_R; 

  const float gateAngle = glm::pi<float>() * 0.5f;
  const float gateHalfRad = FENCE_GATE_HW / R; 

  const int nPosts = (int)(2.0f * glm::pi<float>() * R / FENCE_PILLAR_ARC);

  glm::vec3 colMain = {
      0.42f, 0.40f,
      0.38f}; 
  glm::vec3 colCap = {0.52f, 0.50f, 0.46f};   
  glm::vec3 colSpire = {0.28f, 0.18f, 0.32f}; 

  for (int i = 0; i < nPosts; i++) {
    float angle = (float)i / (float)nPosts * 2.0f * glm::pi<float>();

    float da = angle - gateAngle;
    while (da > glm::pi<float>())
      da -= 2.0f * glm::pi<float>();
    while (da < -glm::pi<float>())
      da += 2.0f * glm::pi<float>();

    float currentPy = py;
    if (fabsf(da) < gateHalfRad) {

      currentPy -= (ph + 30.0f) * g_roadProgress;
    }

    float px = cosf(angle) * R;
    float pz = sinf(angle) * R;

    drawCylinder(s, {px, currentPy, pz}, pr, ph, colMain, false,
                 wingStoneDarkTex, glm::vec2(0.65f, 6.5f));

    drawCylinder(s, {px, currentPy + ph - 0.5f, pz}, pr * 1.4f, 3.5f, colCap,
                 false, wallTex, glm::vec2(0.6f, 0.6f));

    if (i % 7 == 0) {
      drawPyramid(s, {px, currentPy + ph + 2.0f, pz},
                  {pr * 2.8f, 10.0f, pr * 2.8f}, colSpire, roofTex,
                  glm::vec2(0.5f, 1.2f));
    }
  }
}

void drawCastleRoad(GLuint s, float progress) {
  if (progress <= 0.0f)
    return;

  const float roadW = 14.0f;               
  const float startZ = 196.0f;             
  const float endZ = FENCE_RADIUS + 12.0f; 
  const float totalLen = endZ - startZ;    
  const float slabD = 4.0f;                

  float currentEndZ = startZ + progress * totalLen;
  int numSlabs = (int)((currentEndZ - startZ) / slabD);

  for (int i = 0; i < numSlabs; i++) {
    float z = startZ + i * slabD + slabD * 0.5f;
    float t = (z - startZ) / totalLen;

    float slabY = glm::mix(HILL_A_Y + 0.3f, -6.0f, t);
    glm::vec3 slabCol = (i % 2 == 0) ? glm::vec3(0.52f, 0.48f, 0.42f)
                                     : glm::vec3(0.45f, 0.41f, 0.37f);
    drawCube(s, {0.0f, slabY, z}, {roadW, 0.35f, slabD - 0.12f}, slabCol, false,
             stairTex, glm::vec2(2.5f, 0.6f));

    float kx = roadW * 0.5f + 0.8f;
    drawCube(s, {-kx, slabY + 0.5f, z}, {0.8f, 1.0f, slabD - 0.12f},
             {0.38f, 0.34f, 0.30f}, false, wallTex, glm::vec2(0.25f, 0.5f));
    drawCube(s, {kx, slabY + 0.5f, z}, {0.8f, 1.0f, slabD - 0.12f},
             {0.38f, 0.34f, 0.30f}, false, wallTex, glm::vec2(0.25f, 0.5f));
  }

  const float lampSpacing = 30.0f;
  int numLamps = (int)((currentEndZ - startZ) / lampSpacing);
  for (int i = 1; i <= numLamps; i++) {
    float lz = startZ + i * lampSpacing;
    float t = (lz - startZ) / totalLen;
    float ly = glm::mix(HILL_A_Y + 0.3f, -6.0f, t);
    float lx = roadW * 0.5f + 2.8f;
    for (int side : {-1, 1}) {
      float sx = side * lx;

      drawCylinder(s, {sx, ly, lz}, 0.5f, 14.0f, {0.30f, 0.26f, 0.22f}, false,
                   wallTex, glm::vec2(0.2f, 2.0f));

      drawCube(s, {sx, ly + 14.8f, lz}, {1.6f, 1.6f, 1.6f},
               {0.75f, 0.65f, 0.45f}, false, wallTex, glm::vec2(0.3f, 0.3f));

      drawSphere(s, {sx, ly + 15.4f, lz}, 0.9f, {1.4f, 0.65f, 0.08f}, true);
    }
  }

  if (progress > 0.88f) {
    float gateZ = FENCE_RADIUS - 0.5f;
    float gateX = FENCE_GATE_HW + 3.5f;
    for (int side : {-1, 1}) {
      float sx = side * gateX;

      drawCube(s, {sx, FENCE_PILLAR_Y + 2.0f, gateZ},
               {FENCE_PILLAR_R * 5.0f, 4.0f, FENCE_PILLAR_R * 5.0f},
               {0.50f, 0.46f, 0.42f}, false, wallTex, glm::vec2(0.6f, 0.6f));
      drawCylinder(s, {sx, FENCE_PILLAR_Y + 6.0f, gateZ}, FENCE_PILLAR_R * 1.5f,
                   30.0f, {0.48f, 0.44f, 0.40f}, false, wallTex,
                   glm::vec2(0.5f, 3.5f));
      drawCube(s, {sx, FENCE_PILLAR_Y + 37.0f, gateZ},
               {FENCE_PILLAR_R * 5.5f, 3.5f, FENCE_PILLAR_R * 5.5f},
               {0.53f, 0.49f, 0.44f}, false, wallTex, glm::vec2(0.7f, 0.6f));
      drawPyramid(s, {sx, FENCE_PILLAR_Y + 39.5f, gateZ},
                  {FENCE_PILLAR_R * 5.0f, 8.0f, FENCE_PILLAR_R * 5.0f},
                  {0.30f, 0.18f, 0.36f}, roofTex, glm::vec2(0.6f, 1.2f));

      drawSphere(s, {sx, FENCE_PILLAR_Y + 48.5f, gateZ}, 2.2f,
                 {1.4f, 0.55f, 0.06f}, true);
    }
  }
}

void drawCastleLift(GLuint s, float progress) {
  if (progress <= 0.0f)
    return;

  float liftY = glm::mix(LIFT_Y_CLOSED, LIFT_Y_OPEN, progress);
  float liftZ = LIFT_Z_START + LIFT_DEPTH * 0.5f;

  glm::vec3 stoneCol = {0.42f, 0.38f, 0.34f};
  glm::vec3 railingCol = {0.32f, 0.28f, 0.24f};

  drawCube(s, {0.0f, liftY, liftZ}, {LIFT_WIDTH, 2.5f, LIFT_DEPTH}, stoneCol,
           false, wallTex, glm::vec2(2.5f, 2.5f));

  float px = LIFT_WIDTH * 0.40f;
  float pz = LIFT_DEPTH * 0.40f;
  for (float sx : {-px, px}) {
    for (float sz : {-pz, pz}) {
      drawCylinder(s, {sx, liftY - 100.0f, liftZ + sz}, 2.8f, 100.0f, stoneCol,
                   false, wallTex, glm::vec2(1.0f, 6.0f));
    }
  }

  float rh = 3.5f;

  for (float sx : {-LIFT_WIDTH * 0.48f, LIFT_WIDTH * 0.48f}) {
    drawCube(s, {sx, liftY + 1.25f + rh * 0.5f, liftZ}, {0.6f, rh, LIFT_DEPTH},
             railingCol);
  }

  drawCube(s, {0.0f, liftY + 1.25f + rh * 0.5f, liftZ + LIFT_DEPTH * 0.48f},
           {LIFT_WIDTH, rh, 0.6f}, railingCol);

  if (progress > 0.8f) {
    for (float sx : {-LIFT_WIDTH * 0.45f, LIFT_WIDTH * 0.45f}) {
      for (float sz : {-LIFT_DEPTH * 0.45f, LIFT_DEPTH * 0.45f}) {
        float tx = sx;
        float tz = liftZ + sz;
        float ty = liftY + 1.25f + rh;
        drawCylinder(s, {tx, ty, tz}, 0.3f, 2.0f, {0.2f, 0.2f, 0.2f});
        drawSphere(s, {tx, ty + 2.4f, tz}, 0.8f, {1.4f, 0.7f, 0.1f}, true);
      }
    }
  }
}

void drawHogwarts(GLuint s, bool forceInside = false, Camera *vc = nullptr) {

  if (g_sortingActive) {
    float elapsed = glfwGetTime() - g_sortingStartTime;
    float duration = 6.5f;

    float dimLevel = 1.0f;
    if (elapsed > 0.5f && elapsed < 5.5f)
      dimLevel = 0.2f; 

    glm::vec3 spotPos = g_sortingChairPos + glm::vec3(0, 25.0f, 0);
    glm::vec3 spotCol(0.0f);

    if (elapsed > 0.5f && elapsed < 5.5f) {
      if (elapsed > 4.0f) { 
        if (g_sortingHouse == 0)
          spotCol = {1.0f, 0.15f, 0.15f}; 
        else if (g_sortingHouse == 1)
          spotCol = {0.15f, 1.0f, 0.25f}; 
        else if (g_sortingHouse == 2)
          spotCol = {0.15f, 0.35f, 1.0f}; 
        else
          spotCol = {1.0f, 0.85f, 0.15f}; 
      } else {
        spotCol = {0.8f, 0.8f, 0.6f}; 
      }
    }

    glUniform1f(glGetUniformLocation(s, "u_sortingLightDim"), dimLevel);
    glUniform3fv(glGetUniformLocation(s, "u_sortingSpotPos"), 1,
                 glm::value_ptr(spotPos));
    glUniform3fv(glGetUniformLocation(s, "u_sortingSpotColor"), 1,
                 glm::value_ptr(spotCol));

    float hallWidth = 90.0f;
    float wallThickness = 1.5f;
    float innerLeftX = -hallWidth * 0.5f + wallThickness;
    float bannerHallInset = 2.8f;
    float hallCenterZ = 135.0f;

    glm::vec3 yellowBannerPos(innerLeftX + bannerHallInset, HILL_A_Y + 19.5f,
                              hallCenterZ + 17.0f);
    glm::vec3 chairPos =
        g_sortingChairPos +
        glm::vec3(0, 1.3f, 0); 

    float tFlight = glm::clamp((elapsed - 0.5f) / 2.0f, 0.0f, 1.0f);
    glm::vec3 curPos = mix(yellowBannerPos, chairPos, tFlight);
    curPos.y += sin(tFlight * 3.14159f) *
                15.0f; 

    if (elapsed < 6.0f)
      drawSortingHat(s, curPos);

    if (elapsed > 4.2f)
      drawHouseFlag(s, g_sortingChairPos, g_sortingHouse);

    if (elapsed > duration) {
      g_sortingActive = false;

      g_persistentFlags.push_back({g_sortingChairPos, g_sortingHouse});
    }

  } else {
    glUniform1f(glGetUniformLocation(s, "u_sortingLightDim"), 1.0f);
    glUniform3fv(glGetUniformLocation(s, "u_sortingSpotColor"), 1,
                 glm::value_ptr(glm::vec3(0.0f)));
  }

  for (auto &flag : g_persistentFlags) {
    drawHouseFlag(s, flag.pos, flag.houseID);
  }

  bool dayLightsOn = (directionalLightOn || g_isDay) && !g_sortingActive;

  glUniform3fv(glGetUniformLocation(s, "lightDir"), 1,
               glm::value_ptr(g_sunDirection));
  drawSkySphere(s);
  drawStarsLayer(s);

  drawMassiveBaseRock(s);

  drawMagicalForest(s);

  drawCastleFence(s);
  if (g_roadProgress > 0.0f) {
    drawCastleRoad(s, g_roadProgress);
    drawCastleLift(s, g_roadProgress);
  }

#if 0

    drawRoundTower({30.0f, 0.0f, -100.0f}, 13.0f, 150.0f, 40.0f, tC, rC);
    { 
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
                    drawCube(s,bp+glm::vec3(px,0.75f,pz),{0.18f,1.5f,0.18f},{0.38f,0.25f,0.20f});}}}} 
    drawCylinder(s, {90.0f, 104.0f, -30.0f}, 0.22f, 18.0f, {0.44f, 0.39f, 0.35f});
    drawHouseBanner(s, {79.5f, 116.0f, -30.0f}, 4.2f, 8.0f, 90.0f, houseTex[0], glm::vec3(0.55f, 0.12f, 0.12f));
#endif
#if 0

    drawRoundTower({-105.0f, 0.0f, 15.0f}, 10.0f, 105.0f, 28.0f, tC, {0.15000000000000002f, 0.2f, 0.6000000000000001f});
    { glm::vec3 rp{-105.0f, 0.0f, 15.0f}; float r=10.0f;

        drawCylinder(s,rp+glm::vec3(r*0.95f,2.0f,0),0.5f,0.3f,{0.8999999999999999f, 0.55f, 0.5249999999999999f}); 
        drawSphere(s,rp+glm::vec3(r*0.95f,2.5f,0),0.35f,{0.9299999999999999f, 0.57f, 0.495f}); 

        drawCylinder(s,rp+glm::vec3(0,19.8f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
        drawCube(s,rp+glm::vec3(0,19.8f,0),{r*1.6f,0.12f,r*1.6f},{0.15000000000000002f, 0.15f, 0.63f}); 

        drawCube(s,rp+glm::vec3(-r*0.6f,20.3f,0),{1.5f, 0.4f, 1.5f},{0.72f, 0.68f, 0.75f}); 
        drawCube(s,rp+glm::vec3(-r*0.6f,21.5f,0),{1.2f, 2.5f, 0.9f},{0.65f, 0.60f, 0.70f}); 
        drawSphere(s,rp+glm::vec3(-r*0.6f,23.3f,0),0.45f,{0.65f, 0.60f, 0.70f}); 
        drawCube(s,rp+glm::vec3(-r*0.6f,23.8f,0),{1.35f, 0.2f, 1.35f},{0.95f, 0.80f, 0.35f},true); 

        for(int s2=0;s2<4;s2++){float sa=glm::radians(s2*90.0f+45.0f);
            glm::vec3 sp=rp+glm::vec3(cos(sa)*r*0.80f,21.5f,sin(sa)*r*0.80f);
            drawCube(s,sp,{0.4f,2.0f,r*0.55f},{0.42000000000000004f, 0.2f, 0.21000000000000002f});
            for(int b=0;b<6;b++)drawCube(s,sp+glm::vec3(0,-0.8f+b*0.3f,0),{0.35f,0.25f,r*0.2f},{0.3f+b*0.08f,0.2f,0.2f});}}

    drawRoundTower({0.0f, 0.0f, -150.0f}, 9.0f, 95.0f, 25.0f, tC, rC);
    { glm::vec3 np{0.0f, 0.0f, -150.0f}; float r=9.0f;

        drawCylinder(s,np+glm::vec3(0,19.8f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
        drawCube(s,np+glm::vec3(0,20.05f,0),{2.25f, 0.15f, 2.25f},{0.5249999999999999f, 0.28f, 0.27f}); 

        drawCube(s,np+glm::vec3(0,21.0f,-r*0.78f),{4.5f, 3.5f, 1.2000000000000002f},{0.33f, 0.16f, 0.18f}); 
        drawCube(s,np+glm::vec3(0,21.0f,-r*0.72f),{3.3000000000000003f, 2.5f, 0.6000000000000001f},{1.35f, 0.5f, 0.15000000000000002f},true); 

        for(int t=0;t<5;t++){float ta=glm::radians(t*72.0f);glm::vec3 tp=np+glm::vec3(cos(ta)*r*0.5f,20.4f,sin(ta)*r*0.5f);
            drawCylinder(s,tp,0.9f,0.2f,{0.63f, 0.32f, 0.33f}); 
            drawSphere(s,tp+glm::vec3(0,0.5f,0),0.38f,{1.0499999999999998f, 0.85f, 1.5f},true); 
            for(int p=0;p<3;p++){float pa=glm::radians(p*120.0f);
                drawSphere(s,tp+glm::vec3(cos(pa)*1.4f,0.15f,sin(pa)*1.4f),0.4f,{0.8999999999999999f, 0.18f, 0.27f});}}} 

    drawRoundTower({-135.0f, 0.0f, -45.0f}, 8.0f, 80.0f, 15.0f, tC, {0.22499999999999998f, 0.15f, 0.30000000000000004f});
    drawCylinder(s, {-135.0f, 75.0f, -45.0f}, 7.5f, 10.0f, {0.15000000000000002f, 0.1f, 0.15000000000000002f});
    { glm::vec3 op{-135.0f, 0.0f, -45.0f}; float r=8.0f;

        for(int y=3;y<78;y+=5){for(int p=0;p<8;p++){float pa=glm::radians(p*45.0f);
            glm::vec3 pp=op+glm::vec3(cos(pa)*r*0.85f,(float)y,sin(pa)*r*0.85f);
            drawCube(s,pp,{r*0.25f,0.15f,0.4f},{0.5700000000000001f, 0.28f, 0.27f}); 
            if((y+p)%3==0)drawSphere(s,pp+glm::vec3(0,0.35f,0),0.22f,{1.32f, 0.84f, 1.2000000000000002f});}}

        drawCylinder(s,op+glm::vec3(0,0.15f,0),r*0.88f,0.3f,{0.78f, 0.38f, 0.33f});

        drawCylinder(s,op+glm::vec3(0,0.45f,0),0.8f,0.9f,{0.75f, 0.45f, 0.6000000000000001f});
        drawCube(s,op+glm::vec3(0,1.5f,0),{3.0f, 0.2f, 3.0f},{0.675f, 0.4f, 0.5249999999999999f});}

    drawSquareTower({60.0f, 0.0f, -135.0f}, 12.0f, 12.0f, 140.0f, 40.0f, {0.44999999999999996f, 0.28f, 0.42000000000000004f}, {0.12f, 0.08f, 0.12f});
    { 
        glm::vec3 dt{60.0f, 0.0f, -135.0f}; float dh=140.0f, dhw=12.0f;

        for(int i=0;i<6;i++){
            float y=20.0f+i*20.0f;
            for(int b=-2;b<=2;b++){
                drawCube(s,dt+glm::vec3(b*2.0f, y,-dhw*0.5f+0.2f),{0.5f,3.0f,0.45f},{0.12f,0.08f,0.12f}); 
                drawCube(s,dt+glm::vec3(b*2.0f, y, dhw*0.5f-0.2f),{0.5f,3.0f,0.45f},{0.12f,0.08f,0.12f}); 
            }
        }

        float top=138.0f;
        drawCube(s,dt+glm::vec3(0,top,0),{10.0f,0.4f,10.0f},{0.48f,0.28f,0.375f}); 
        for(int b=-2;b<=2;b++){
            drawCube(s,dt+glm::vec3(b*2.0f,top+2.5f,-dhw*0.5f+0.2f),{0.4f,5.0f,0.4f},{0.33f,0.22f,0.33f}); 
            drawCube(s,dt+glm::vec3(b*2.0f,top+2.5f, dhw*0.5f-0.2f),{0.4f,5.0f,0.4f},{0.33f,0.22f,0.33f}); 
        }
        drawCube(s,dt+glm::vec3(0,top+1.5f,-dhw*0.5f+0.2f),{10.0f,0.25f,0.4f},{0.33f,0.22f,0.33f}); 
        drawCube(s,dt+glm::vec3(0,top+3.5f,-dhw*0.5f+0.2f),{10.0f,0.25f,0.4f},{0.33f,0.22f,0.33f});   
    }

    drawRoundTower({-45.0f, 0.0f, -75.0f}, 9.0f, 120.0f, 35.0f, tC, rC);

    drawCylinder(s, {-36.0f, 105.0f, -66.0f}, 4.0f, 30.0f, tC, false, wallTex, glm::vec2(0.5f, 3.0f));
    drawCone(s,    {-36.0f, 135.0f, -66.0f}, 4.2f, 15.0f, rC, false, roofTex, glm::vec2(0.5f, 1.5f));
    for(int b=0;b<6;b++){float a=glm::radians(b*60.0f);
        drawCube(s,{-36.0f+cos(a)*3.6f,136.5f,-66.0f+sin(a)*3.6f},{1.5f,2.5f,1.5f},tC);}
    drawCylinder(s, {-54.0f, 127.5f, -67.5f}, 3.0f, 20.0f, tC, false, wallTex, glm::vec2(0.4f, 2.0f));
    drawCone(s,    {-54.0f, 147.5f, -67.5f}, 3.15f, 10.0f, rC, false, roofTex, glm::vec2(0.4f, 1.0f));
    for(int b=0;b<6;b++){float a=glm::radians(b*60.0f);
        drawCube(s,{-54.0f+cos(a)*2.7f,148.5f,-67.5f+sin(a)*2.7f},{1.2f,2.0f,1.2f},tC);}

    drawCylinder(s, {-36.0f, 0.0f, -66.0f},  2.5f, 105.0f, tC); 
    drawCylinder(s, {-54.0f, 0.0f, -67.5f},  2.0f, 127.5f, tC); 
    { glm::vec3 hp{-45.0f, 0.0f, -75.0f}; float r=9.0f;

        drawSphere(s,hp+glm::vec3(r*0.9f,3.5f,0),0.7f,{0.5700000000000001f, 0.34f, 0.44999999999999996f}); 
        drawCube(s,hp+glm::vec3(r*0.9f,2.2f,0),{1.5f, 2.4f, 1.2000000000000002f},{0.54f, 0.32f, 0.42000000000000004f}); 

        for(int i=0;i<60;i++){float a=glm::radians(i*7.0f);
            drawCube(s,hp+glm::vec3(cos(a)*r*0.65f,i*2.0f,sin(a)*r*0.65f),{2.4f,0.3f,1.35f},{0.62f,0.50f,0.46f},false,stairTex,glm::vec2(0.48f,0.12f));}

        float oY=60.0f; drawCylinder(s,hp+glm::vec3(0,oY-0.2f,0),r*0.88f,0.35f,{0.50f, 0.44f, 0.40f});
        for(int p=0;p<8;p++){float pa=glm::radians(p*45.0f);
            drawCube(s,hp+glm::vec3(cos(pa)*r*0.84f,oY+2.0f,sin(pa)*r*0.84f),{1.9500000000000002f, 2.0f, 0.27f},{0.48f, 0.24f, 0.21000000000000002f}); 
            drawCube(s,hp+glm::vec3(cos(pa)*r*0.84f,oY+2.0f,sin(pa)*r*0.84f),{1.5f, 1.6f, 0.33f},{0.55f+p*0.04f,0.48f,0.38f});} 

        for(int t=0;t<4;t++){float ta=glm::radians(t*90.0f+22.5f);glm::vec3 tp=hp+glm::vec3(cos(ta)*r*0.5f,oY+0.4f,sin(ta)*r*0.5f);
            drawCylinder(s,tp,0.12f,1.0f,{0.6000000000000001f, 0.34f, 0.36f}); 
            drawCube(s,tp+glm::vec3(0,1.1f,0),{1.7999999999999998f, 0.12f, 1.2000000000000002f},{0.5249999999999999f, 0.28f, 0.27f}); 
            drawSphere(s,tp+glm::vec3(0,1.5f,0),0.25f,{1.0499999999999998f, 0.8f, 1.35f},true);} 

        drawCylinder(s,hp+glm::vec3(0,oY+0.4f,r*0.5f),0.15f,1.8f,{0.5700000000000001f, 0.28f, 0.27f}); 
        drawSphere(s,hp+glm::vec3(0,oY+2.4f,r*0.5f),0.4f,{1.35f, 0.4f, 0.07500000000000001f},true); 
        drawCone(s,hp+glm::vec3(r*0.55f,oY+0.6f,0),0.28f,0.8f,{0.5700000000000001f, 0.3f, 0.27f}); 
        drawCube(s,hp+glm::vec3(-r*0.5f,oY+1.5f,0),{0.18f, 2.8f, 0.18f},{1.125f, 0.7f, 0.8250000000000001f}); 
        drawCube(s,hp+glm::vec3(-r*0.5f,oY+1.0f,0),{1.7999999999999998f, 0.15f, 0.22499999999999998f},{0.8250000000000001f, 0.45f, 0.44999999999999996f});}
#endif

  glUniform1f(glGetUniformLocation(s, "u_interiorSunDim"), 0.1f);

  drawHillFrustum(s, {0.0f, HILL_B_Y, -22.5f}, 85.0f, 85.0f, 62.0f);
  drawClockTowerHub(s, glm::vec3(0.0f, HILL_B_Y, -22.5f), g_sceneTime);

  drawHillFrustum(s, {125.0f, HILL_E_Y, -155.0f}, 80.0f, 85.0f, 75.0f);
  drawAstronomyTower(s, glm::vec3(125.0f, HILL_E_Y, -155.0f));

  drawHillFrustum(s, {240.0f, HILL_C_Y, -40.0f}, 75.0f, 80.0f, 60.0f);
  drawClassroomWingInterior(s, {240.0f, HILL_C_Y, -40.0f}, 38.0f, 36.0f, 42.0f);

  drawHillFrustum(s, {-230.0f, HILL_D_Y, 70.0f}, 95.0f, 85.0f, 60.0f);
  drawClassroomWingInterior(s, {-230.0f, HILL_D_Y, 70.0f}, 54.0f, 36.0f, 34.0f);

  drawHillFrustum(s, {210.0f, HILL_D_Y, 150.0f}, 80.0f, 95.0f, 60.0f);
  drawLibraryInterior(s, {210.0f, HILL_D_Y, 150.0f}, 30.0f, 45.0f, 60.0f);

  drawHillFrustum(s, {-170.0f, HILL_D_Y, -120.0f}, 90.0f, 90.0f, 60.0f);
  drawHospitalWingInterior(s, {-170.0f, HILL_D_Y, -120.0f}, 50.0f, 44.0f,
                           50.0f);
  glUniform1f(glGetUniformLocation(s, "u_interiorSunDim"), 1.0f);

#if 0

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

    {
        glm::vec3 cA{-105.f,0.f,15.f};
        glm::vec3 target{-80.f,0.f,35.f}; 
        glm::vec3 d = glm::normalize(target - cA);
        glm::vec3 s3 = cA + d*10.f; s3.y = 35.f;
        glm::vec3 e3 = target; e3.y = 35.f;
        drawCoveredBridge(s, s3, e3, 6.0f, 5.5f);
        float angA = glm::degrees(atan2(d.x, d.z));
        float angB = glm::degrees(atan2(-d.x, -d.z));
        drawTowerArch(s3, angA, 4.0f, 6.0f);
        drawTowerArch(e3, angB, 4.0f, 6.0f);
    }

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

    drawTowerArch({73.5f, 0.0f, -30.0f}, 90.0f);
    drawEntrySteps({73.5f, 0.0f, -30.0f}, -90.0f);
#endif

#if 0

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

    drawCylinder(s, {90.0f, 0.02f, -30.0f}, 12.5f, 0.18f, {0.68f, 0.30f, 0.28f});
    drawSecretThreshold(s, {81.0f, 20.0f, -30.0f}, {1.0f, 0.75f, 0.25f});
#endif

#if 0

    drawCylinder(s, {-105.0f, 0.02f, 15.0f}, 11.5f, 0.18f, {0.30f, 0.35f, 0.72f});

    drawSecretThreshold(s, {-97.0f, 20.0f, 15.0f}, {0.55f, 0.65f, 1.0f});

    drawSpiralStair(s, {-105.0f, 0.0f, 15.0f}, 8.0f, 0.0f, 22.0f, {0.38f, 0.42f, 0.68f});

    drawCylinder(s, {-135.0f, 0.02f, -45.0f}, 9.5f, 0.18f, {0.52f, 0.44f, 0.35f});

    drawSpiralStair(s, {-135.0f, 0.0f, -45.0f}, 7.0f, 0.0f, 78.0f, {0.48f, 0.40f, 0.33f});

    drawCylinder(s, {-45.0f, 0.02f, -75.0f}, 10.5f, 0.18f, {0.60f, 0.35f, 0.50f});

    drawSecretThreshold(s, {-37.5f, 60.0f, -75.0f}, {0.85f, 0.45f, 1.0f});

    drawCylinder(s, {-45.0f, 61.5f, -75.0f}, 8.0f, 0.4f, {0.42f, 0.36f, 0.50f});

    drawCylinder(s, {0.0f, 0.02f, -150.0f}, 10.5f, 0.18f, {0.72f, 0.55f, 0.30f});

    for(int rung = 0; rung < 18; rung++) {
        float ry = 2.0f + rung * 1.1f;
        drawCube(s, {1.0f, ry, -150.0f}, {0.12f, 0.12f, 0.9f}, {0.42f, 0.35f, 0.28f}); 
        drawCube(s, {1.0f, ry, -149.55f}, {0.08f, 1.2f, 0.08f}, {0.38f, 0.30f, 0.22f}); 
        drawCube(s, {1.0f, ry, -150.45f}, {0.08f, 1.2f, 0.08f}, {0.38f, 0.30f, 0.22f}); 
    }

    drawCube(s, {1.0f, 20.2f, -150.0f}, {2.5f, 0.2f, 2.5f}, {0.50f, 0.30f, 0.25f});
    drawCube(s, {1.0f, 20.3f, -150.0f}, {2.2f, 0.12f, 2.2f}, {0.35f, 0.22f, 0.15f}, true); 

    drawCylinder(s, {60.0f, 0.02f, -135.0f}, 7.0f, 0.18f, {0.25f, 0.15f, 0.28f});

    drawTeleportPortal(s, {60.0f, 140.0f, -135.0f}, {0.5f, 0.3f, 1.0f}); 

    for(int ec = 0; ec < 7; ec++) {
        float ey = 20.0f + ec * 18.0f;
        drawCube(s, {60.0f + 7.0f, ey, -135.0f}, {0.4f, 2.0f, 0.4f}, {0.4f, 0.2f, 0.55f}, true);
    }
#endif

  bool insideHall = (vc && vc->pos.x >= HALL_MIN_X && vc->pos.x <= HALL_MAX_X &&
                     vc->pos.y >= HALL_MIN_Y && vc->pos.y <= HALL_MAX_Y &&
                     vc->pos.z >= HALL_MIN_Z && vc->pos.z <= HALL_MAX_Z);
  bool insideLibrary =
      (vc && vc->pos.x >= 90.0f && vc->pos.x <= 120.0f &&
       vc->pos.y >= HILL_C_Y && vc->pos.y <= HILL_C_Y + 45.0f &&
       vc->pos.z >= -65.0f && vc->pos.z <= -5.0f);
  bool inside = forceInside || insideHall || insideLibrary;

  drawHillFrustum(s, {0.0f, HILL_A_Y, 135.0f}, 125.0f, 175.0f, 65.0f);

  drawPyramid(s, {0, HILL_A_Y + 28.0f, 135.0f}, {96.0f, 22.0f, 126.0f},
              {0.33f, 0.19f, 0.405f}, roofTex, glm::vec2(4.0f, 2.0f));
  for (float bz = 90.0f; bz <= 180.0f; bz += 30.0f) {
    drawCube(s, {-47.5f, HILL_A_Y + 14.0f, bz}, {5.0f, 28.0f, 5.5f},
             {0.68f, 0.45f, 0.55f}, false, wallTex, glm::vec2(0.35f, 2.8f));
    drawCube(s, {47.5f, HILL_A_Y + 14.0f, bz}, {5.0f, 28.0f, 5.5f},
             {0.68f, 0.45f, 0.55f}, false, wallTex, glm::vec2(0.35f, 2.8f));
  }
  drawGrandEntrance(s, {0, HILL_A_Y + 2.0f, 195.0f}, doorAngle);
  glUniform1f(glGetUniformLocation(s, "u_interiorSunDim"), 0.1f);
  drawGreatHallInterior(s, HILL_A_Y);
  glUniform1f(glGetUniformLocation(s, "u_interiorSunDim"), 1.0f);

  glm::vec3 headmasterPos(0.0f, HILL_F_Y, -240.0f);
  drawHillFrustum(s, headmasterPos, 90.0f, 95.0f, 85.0f);

  auto addBridgeEdge = [&](glm::vec3 p1, float r1, glm::vec3 p2, float r2) {

    glm::vec3 dir = glm::normalize(glm::vec3(p2.x, 0.0f, p2.z) -
                                   glm::vec3(p1.x, 0.0f, p1.z));

    glm::vec3 startEdge = p1 + dir * (r1 - 1.5f);
    glm::vec3 endEdge = p2 - dir * (r2 - 1.5f);
    drawCoveredBridge(s, startEdge, endEdge);
  };

  glm::vec3 clkPos(0.0f, HILL_B_Y + 0.2f, -22.5f);     
  glm::vec3 hmPos(0.0f, HILL_F_Y + 0.2f, -240.0f);     
  glm::vec3 astPos(125.0f, HILL_E_Y + 0.2f, -155.0f);  
  glm::vec3 cAPos(240.0f, HILL_C_Y + 0.2f, -40.0f);    
  glm::vec3 libPos(210.0f, HILL_D_Y + 0.2f, 150.0f);   
  glm::vec3 hosPos(-170.0f, HILL_D_Y + 0.2f, -120.0f); 
  glm::vec3 cBPos(-230.0f, HILL_D_Y + 0.2f, 70.0f);    

  addBridgeEdge(clkPos, 42.5f, hmPos, 46.0f); 
  addBridgeEdge(hmPos, 46.0f, astPos, 41.5f); 
  addBridgeEdge(astPos, 41.5f, cAPos, 39.0f); 
  addBridgeEdge(cAPos, 39.0f, libPos, 42.5f); 
  addBridgeEdge(hmPos, 46.0f, hosPos, 45.0f); 
  addBridgeEdge(hosPos, 45.0f, cBPos,
                45.0f); 

  glm::vec3 headBackOffset = headmasterPos;
  glUniform1f(glGetUniformLocation(s, "u_interiorSunDim"), 0.1f);
  drawHeadmasterHouse(s, headBackOffset);
  drawHeadmasterHouseInterior(s, headBackOffset);
  glUniform1f(glGetUniformLocation(s, "u_interiorSunDim"), 1.0f);

  if (pointLightsOn && !inside) {
    for (auto &c : candles) {
      if (c.enabled) {
        if (c.position.y > 10.0f) {
          drawCube(s, c.position + glm::vec3(0, -3.0f, 0), {0.5f, 6.0f, 0.5f},
                   {0.35f, 0.28f, 0.22f});
        }
        drawCandle(s, c.position, c.intensity);
      }
    }
  }

  struct LPBase { float x, hill, z; };
  std::vector<LPBase> g_lampposts = {

    {-52.0f, HILL_A_Y, 102.0f}, { 52.0f, HILL_A_Y, 102.0f}, {-52.0f, HILL_A_Y, 168.0f}, { 52.0f, HILL_A_Y, 168.0f},

    {-44.0f, HILL_B_Y, -10.0f}, { 44.0f, HILL_B_Y, -10.0f}, {-44.0f, HILL_B_Y, -36.0f}, { 44.0f, HILL_B_Y, -36.0f},

    {-28.0f, HILL_F_Y, -220.0f}, { 28.0f, HILL_F_Y, -220.0f}, {-28.0f, HILL_F_Y, -260.0f}, { 28.0f, HILL_F_Y, -260.0f},

    {103.0f, HILL_E_Y, -141.0f}, {148.0f, HILL_E_Y, -141.0f}, {103.0f, HILL_E_Y, -170.0f}, {148.0f, HILL_E_Y, -170.0f},

    {218.0f, HILL_C_Y, -24.0f}, {264.0f, HILL_C_Y, -24.0f}, {218.0f, HILL_C_Y, -57.0f}, {264.0f, HILL_C_Y, -57.0f},

    {-254.0f, HILL_D_Y, 54.0f}, {-208.0f, HILL_D_Y, 54.0f}, {-254.0f, HILL_D_Y, 87.0f}, {-208.0f, HILL_D_Y, 87.0f}
  };

  for (const auto& lp : g_lampposts) {

    drawLamppost(s, {lp.x, lp.hill + 0.3f, lp.z}, 18.0f);
  }
}

void renderViewport(GLuint s, Camera &cam, int mode, int fbW, int fbH) {
  if (fbW < 1)
    fbW = 1;
  if (fbH < 1)
    fbH = 1;
  glViewport(0, 0, fbW, fbH);
  bool amb = ambientOn, diff = diffuseOn, spec = specularOn,
       dir = directionalLightOn, pt = pointLightsOn, spot = spotLightOn,
       forceInside = false;
  bool inHall = cam.pos.x >= HALL_MIN_X && cam.pos.x <= HALL_MAX_X &&
                cam.pos.y >= HALL_MIN_Y && cam.pos.y <= HALL_MAX_Y &&
                cam.pos.z >= HALL_MIN_Z && cam.pos.z <= HALL_MAX_Z;
  float sunStr = inHall ? 0.12f : 1.0f;

  glm::vec3 sunCol = g_sunBaseCol * (g_sunElev > 0.0f ? sunStr * 2.5f : sunStr);

  glUniform1i(glGetUniformLocation(s, "ambientEnabled"), amb ? 1 : 0);
  glUniform1i(glGetUniformLocation(s, "diffuseEnabled"), diff ? 1 : 0);
  glUniform1i(glGetUniformLocation(s, "specularEnabled"), spec ? 1 : 0);
  glUniform1i(glGetUniformLocation(s, "directionalLightEnabled"), dir ? 1 : 0);
  glUniform1i(glGetUniformLocation(s, "pointLightsEnabled"), pt ? 1 : 0);
  glUniform1f(glGetUniformLocation(s, "time"), (float)glfwGetTime());
  glUniform1i(glGetUniformLocation(s, "u_roadOpen"), g_roadOpen ? 1 : 0);
  glUniform1f(glGetUniformLocation(s, "u_roadProgress"), g_roadProgress);
  glUniform1i(glGetUniformLocation(s, "isWater"), 0);
  glUniform3fv(glGetUniformLocation(s, "directionalLightColor"), 1,
               glm::value_ptr(sunCol));
  glUniform1i(glGetUniformLocation(s, "isDay"), g_isDay ? 1 : 0);
  glUniform3fv(glGetUniformLocation(s, "u_skyColor"), 1,
               glm::value_ptr(g_skyColor));
  glUniform1f(glGetUniformLocation(s, "u_interiorSunDim"),
              1.0f); 

  float nightAmbient = 0.25f; 
  float curAmbient = glm::mix(nightAmbient, 0.88f, std::max(0.0f, g_sunElev));
  curAmbient = std::max(curAmbient, nightAmbient);
  glUniform1f(glGetUniformLocation(s, "ambientIntensity"), curAmbient);

  glm::mat4 view = glm::lookAt(cam.pos, cam.pos + cam.front, cam.up);
  glm::mat4 proj =
      customPerspective(fov, (float)fbW / (float)fbH, 0.1f, 1200.0f);
  glUniformMatrix4fv(glGetUniformLocation(s, "view"), 1, GL_FALSE,
                     glm::value_ptr(view));
  glUniformMatrix4fv(glGetUniformLocation(s, "projection"), 1, GL_FALSE,
                     glm::value_ptr(proj));
  glUniform3fv(glGetUniformLocation(s, "viewPos"), 1, glm::value_ptr(cam.pos));

  spotLightData.position = cam.pos;
  spotLightData.direction = cam.front;
  glUniform3fv(glGetUniformLocation(s, "spotLight.position"), 1,
               glm::value_ptr(spotLightData.position));
  glUniform3fv(glGetUniformLocation(s, "spotLight.direction"), 1,
               glm::value_ptr(spotLightData.direction));
  glUniform1i(glGetUniformLocation(s, "spotLight.enabled"),
              (spot && spotLightOn) ? 1 : 0);
  glUniform1i(glGetUniformLocation(s, "lightingModel"), g_lightingModel);
  glUniform1i(glGetUniformLocation(s, "textureBlendMode"), g_textureBlendMode);

  float celDist = 600.0f;
  glm::vec3 sunPos = glm::vec3(cos(g_sunAngle) * celDist, sin(g_sunAngle) * celDist,
                               -celDist * 0.3f);
  glm::vec3 moonPos = -sunPos;

  if (g_sunElev > -0.1f) {
    drawSphere(s, sunPos, 35.0f, glm::vec3(1.0f, 0.9f, 0.6f),
               true); 
  }
  if (g_sunElev < 0.1f) {
    drawSphere(s, moonPos, 20.0f, glm::vec3(1.0f, 1.0f, 1.0f), true,
               wingStoneMidTex, glm::vec2(1.0f)); 
  }

  drawHogwarts(s, forceInside, &cam);
}

int main() {
  if (!glfwInit()) {
    std::cerr << "GLFW init failed\n";
    return -1;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
  GLFWwindow *win =
      glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                       "Hogwarts Castle - Gothic Edition", nullptr, nullptr);
  if (!win) {
    std::cerr << "Window failed\n";
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(win);
  glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
  glfwSetKeyCallback(win, greatHallWindowKeyCallback);
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cerr << "GLAD failed\n";
    return -1;
  }

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_PROGRAM_POINT_SIZE);
  GLuint prog = createShaderProgram();
  if (!prog) {
    std::cerr << "Shader program creation failed\n";
    glfwTerminate();
    return -1;
  }
  glUseProgram(prog);

  stbi_set_flip_vertically_on_load(true);
  wallTex = loadTexture("brick_texture.jpg");
  roofTex = loadTexture("roof.jpg");
  doorTex = loadTexture("door.jpg");
  windowTex = loadTexture("window.jpg");
  insideTex = loadTexture("inside.jpg");
  floorTex = loadTexture("floor.jpg");
  outsideTex = loadTexture("outside.jpg");
  stairTex = loadTexture("stair.jpg");
  stair2Tex = loadTexture("stair2.jpg");
  clockTex = loadTexture("clock.jpg");
  daySkyTex = loadTexture("day_sky.png");
  nightSkyTex = loadTexture("night_sky.png");
  tableTex = loadTexture("table.jpg");
  chairTex = loadTexture("chair.jpg");
  stageTex = loadTexture("Stage.jpg");
  doorPartTex = loadTexture("door-part.png");
  windowPartTex = loadTexture("window-part.png");
  houseTex[0] = loadTexture("gryff.jpeg");
  houseTex[1] = loadTexture("Sly.jpeg");
  houseTex[2] = loadTexture("Rav.jpeg");
  houseTex[3] = loadTexture("Haff.jpeg");

  wingStoneDarkTex = loadTexture("stone_dark.png");
  wingStoneLightTex =
      loadTexture("stone_light.jpg"); 

  wingStoneMidTex = loadTexture("stone_mid.jpg");
  cliffRockTex = loadTexture("cliff_rock.png");
  darkWaterTex = loadTexture("dark_water.png");
  forestBarkTex   = loadTexture("forest_bark.png");
  forestLeavesTex = loadTexture("forest_leaves.png");
  grassyHillTex = loadTexture("grassy_hill.png");

  marbleFloorTex = loadTexture("marble_floor.png");
  ancientWoodTex = loadTexture("ancient_wood.png");
  stainedGlassTex = loadTexture("stained_glass.png");
  slimyStoneTex = loadTexture("slimy_stone.png");
  snakeScalesTex = loadTexture("snake_scales.png");

  setupCube();
  setupPyramid();
  setupSphere();
  setupCylinder();
  setupCone();
  setupFrustumCone();
  setupRectFrustum();
  setupDisk();
  setupRing();
  setupRingFloor();
  setupDoorCylinder();
  setupCandle();
  setupFlame();
  setupQuad();

  cameras[0] = {{150, 90, 340}, {-0.35f, -0.15f, -0.92f}, {0, 1, 0}, -160, -10};
  cameras[1] = {{0, 500, 90}, {0, -1, 0}, {0, 0, -1}, -90, -89.9f};
  cameras[2] = {{0, 80, 450}, {0, 0, -1}, {0, 1, 0}, -90, 0};
  cameras[3] = {{0, HILL_A_Y + 16.0f, 127.5f}, {0, 0, 1}, {0, 1, 0}, 90, -3};

  printControls();

  while (!glfwWindowShouldClose(win)) {
    float cf = glfwGetTime();
    deltaTime = cf - lastFrame;
    lastFrame = cf;

    if (g_dayCycleRunning) {
      g_dayCycleTime += deltaTime / DAY_CYCLE_DURATION;
      if (g_dayCycleTime >= 1.0f)
        g_dayCycleTime -= 1.0f;
    }
    g_isDay = (g_dayCycleTime > 0.0f && g_dayCycleTime < 0.5f);
    g_sceneTime = cf;

    g_sunAngle = g_dayCycleTime * glm::pi<float>() * 2.0f;
    g_sunElev = sin(g_sunAngle);
    g_sunDirection = glm::normalize(glm::vec3(-cos(g_sunAngle), -sin(g_sunAngle), 0.3f));

    if (g_sunElev > 0.2f) {
      g_skyColor = glm::mix(glm::vec3(0.85f, 0.55f, 0.35f), glm::vec3(0.45f, 0.72f, 1.00f), (g_sunElev - 0.2f) / 0.8f);
    } else if (g_sunElev > 0.0f) {
      g_skyColor = glm::mix(glm::vec3(0.08f, 0.12f, 0.30f), glm::vec3(0.85f, 0.55f, 0.35f), g_sunElev / 0.2f);
    } else if (g_sunElev > -0.2f) {
      g_skyColor = glm::mix(glm::vec3(0.04f, 0.09f, 0.26f), glm::vec3(0.08f, 0.12f, 0.30f), (g_sunElev + 0.2f) / 0.2f);
    } else {
      g_skyColor = glm::vec3(0.04f, 0.09f, 0.26f);
    }

    if (g_sunElev > 0.2f) {
      g_sunBaseCol = glm::mix(glm::vec3(1.0f, 0.7f, 0.4f), glm::vec3(1.0f, 0.98f, 0.90f), (g_sunElev - 0.2f) / 0.8f);
    } else if (g_sunElev > 0.0f) {
      g_sunBaseCol = glm::mix(glm::vec3(0.0f), glm::vec3(1.0f, 0.7f, 0.4f), g_sunElev / 0.2f);
    } else {
      g_sunBaseCol = glm::mix(glm::vec3(0.1f, 0.15f, 0.3f), glm::vec3(0.20f, 0.25f, 0.45f), std::min(1.0f, -g_sunElev / 0.8f));
    }

    if (g_astro_slitOpen) {

      float scanYaw = glm::radians(180.0f);
      if (g_astro_autoScan)
        scanYaw += sin(g_astro_scanAngle) * 0.4f;
      g_astro_domeAngle = -scanYaw - glm::radians(90.0f);
    } else {

      if (g_astro_domeRotating)
        g_astro_domeAngle += deltaTime * 0.18f;
    }
    if (g_astro_autoScan)
      g_astro_scanAngle += deltaTime * 0.3f;
    if (g_astro_pendulumActive)
      g_astro_pendulumTime += deltaTime * 1.5f;
    if (g_astro_tellurionActive)
      g_astro_tellurionTime += deltaTime * 1.0f;
    if (g_astro_anemometerOn)
      g_astro_windAngle += deltaTime * 3.5f;
    if (g_libBookFloat)
      g_libBookAngle += deltaTime * 0.8f; 

    processInput(win);

    static bool kPressed = false;
    if (glfwGetKey(win, GLFW_KEY_K) == GLFW_PRESS) {
      if (!kPressed) {
        g_headmasterDoorOpen = !g_headmasterDoorOpen;
        kPressed = true;
      }
    } else {
      kPressed = false;
    }

    float h_doorTarget = g_headmasterDoorOpen ? 90.0f : 0.0f;
    if (g_headmasterDoorAngle < h_doorTarget) {
      g_headmasterDoorAngle += DOOR_SPEED * deltaTime;
      if (g_headmasterDoorAngle > h_doorTarget)
        g_headmasterDoorAngle = h_doorTarget;
    } else if (g_headmasterDoorAngle > h_doorTarget) {
      g_headmasterDoorAngle -= DOOR_SPEED * deltaTime;
      if (g_headmasterDoorAngle < h_doorTarget)
        g_headmasterDoorAngle = h_doorTarget;
    }

    float step = DOOR_SPEED * deltaTime;
    float targetAngle = doorOpen ? DOOR_OPEN_ANGLE : DOOR_CLOSE_ANGLE;
    if (doorAngle < targetAngle) {
      doorAngle += step;
      if (doorAngle > targetAngle)
        doorAngle = targetAngle;
    } else if (doorAngle > targetAngle) {
      doorAngle -= step;
      if (doorAngle < targetAngle)
        doorAngle = targetAngle;
    }

    float backTargetAngle = backDoorOpen ? 80.0f : 0.0f;
    if (backDoorAngle < backTargetAngle) {
      backDoorAngle += step;
      if (backDoorAngle > backTargetAngle)
        backDoorAngle = backTargetAngle;
    } else if (backDoorAngle > backTargetAngle) {
      backDoorAngle -= step;
      if (backDoorAngle < backTargetAngle)
        backDoorAngle = backTargetAngle;
    }

    if (g_roadAnimating) {
      if (g_roadOpen) {
        g_roadProgress =
            std::min(1.0f, g_roadProgress + ROAD_ANIM_SPEED * deltaTime);
        if (g_roadProgress >= 1.0f) {
          g_roadProgress = 1.0f;
          g_roadAnimating = false;
        }
      } else {
        g_roadProgress =
            std::max(0.0f, g_roadProgress - ROAD_ANIM_SPEED * deltaTime);
        if (g_roadProgress <= 0.0f) {
          g_roadProgress = 0.0f;
          g_roadAnimating = false;
        }
      }
    }

    if (g_secretRoomAnimating) {
      if (g_secretRoomOpen) {
        g_secretRoomProgress = std::min(
            1.0f, g_secretRoomProgress + SECRET_ROOM_SPEED * deltaTime);
        if (g_secretRoomProgress >= 1.0f) {
          g_secretRoomProgress = 1.0f;
          g_secretRoomAnimating = false;
        }
      } else {
        g_secretRoomProgress = std::max(
            0.0f, g_secretRoomProgress - SECRET_ROOM_SPEED * deltaTime);
        if (g_secretRoomProgress <= 0.0f) {
          g_secretRoomProgress = 0.0f;
          g_secretRoomAnimating = false;
        }
      }
    }

    if (g_secretRoomProgress > 0.01f) {

      g_chamberSinkAngle += 180.0f * g_secretRoomProgress * deltaTime;

      g_chamberBasiliskSwayT += deltaTime;

      if (g_chamberSpiderEscapeT < 12.0f)
        g_chamberSpiderEscapeT += deltaTime * g_secretRoomProgress;

      if (g_secretRoomProgress >= 0.98f) {
        if (!g_chamberRoosterCrow) {
          static float roosterCooldown = 0.0f;
          roosterCooldown += deltaTime;
          if (roosterCooldown > 8.0f) {
            g_chamberRoosterCrow = true;
            g_chamberRoosterCrowT = 0.0f;
            roosterCooldown = 0.0f;
          }
        } else {
          g_chamberRoosterCrowT += deltaTime;
          if (g_chamberRoosterCrowT > 3.0f) { 
            g_chamberRoosterCrow = false;
            g_chamberRoosterCrowT = 0.0f;
          }
        }
      }

      float mouthTarget = g_chamberStatueMouthOpen ? 1.0f : 0.0f;
      if (g_secretRoomProgress >= 0.98f)
        mouthTarget = 1.0f; 
      float mouthSpeed = 0.5f;
      if (g_chamberStatueMouth < mouthTarget)
        g_chamberStatueMouth = std::min(
            mouthTarget, g_chamberStatueMouth + mouthSpeed * deltaTime);
      else if (g_chamberStatueMouth > mouthTarget)
        g_chamberStatueMouth = std::max(
            mouthTarget, g_chamberStatueMouth - mouthSpeed * deltaTime);
    } else {

      g_chamberSinkAngle = 0.0f;
      g_chamberSpiderEscapeT = 0.0f;
      g_chamberBasiliskSwayT = 0.0f;
      g_chamberStatueMouth = 0.0f;
      g_chamberStatueMouthOpen = false;
      g_chamberRoosterCrow = false;
      g_chamberRoosterCrowT = 0.0f;
    }

    if (g_stairMagicAnimating) {
      g_stairMagicProgress += deltaTime * MAGIC_STAIR_SPEED;
      if (g_stairMagicProgress >= 1.0f) {
        g_stairMagicProgress = 1.0f;
        g_stairMagicAnimating = false;
        g_stairMagicRevealed = true;
      }
    }

    float targetWinAngle = windowOpen ? WINDOW_OPEN_ANGLE : 0.0f;
    if (windowAngle < targetWinAngle) {
      windowAngle += step;
      if (windowAngle > targetWinAngle)
        windowAngle = targetWinAngle;
    } else if (windowAngle > targetWinAngle) {
      windowAngle -= step;
      if (windowAngle < targetWinAngle)
        windowAngle = targetWinAngle;
    }
    windowAngle = std::min(WINDOW_OPEN_ANGLE, std::max(0.0f, windowAngle));

    glClearColor(g_skyColor.r, g_skyColor.g, g_skyColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(prog);

    glDepthMask(GL_FALSE);
    glm::vec3 camPos = cameras[activeCamera].pos;
    float skyRadius = 2500.0f; 

    GLuint currentSkyTex = (g_sunElev > 0.0f) ? daySkyTex : nightSkyTex;

    glUniform1f(glGetUniformLocation(prog, "emissiveFactor"), 1.0f);

    drawSphere(prog, camPos, skyRadius, glm::vec3(1.0f), true, currentSkyTex, glm::vec2(2.0f, 1.0f));

    glUniform1f(glGetUniformLocation(prog, "emissiveFactor"), 0.0f);
    glDepthMask(GL_TRUE);

    float t = glfwGetTime();
    for (int i = 0; i < candles.size() && i < MAX_POINT_LIGHTS; i++) {
      Candle &c = candles[i];
      float flick = 0.92f + sin(t * 7 + i * 2.3f) * 0.08f +
                    sin(t * 13 + i * 1.7f) * 0.05f;
      glm::vec3 flamePos = c.position + glm::vec3(0, 0.42f, 0);
      glm::vec3 flickCol = c.color * flick * c.intensity;
      std::string base = "pointLights[" + std::to_string(i) + "].";
      glUniform3fv(glGetUniformLocation(prog, (base + "position").c_str()), 1,
                   glm::value_ptr(flamePos));
      glUniform3fv(glGetUniformLocation(prog, (base + "color").c_str()), 1,
                   glm::value_ptr(flickCol));
      glUniform1f(glGetUniformLocation(prog, (base + "constant").c_str()),
                  0.4f);
      glUniform1f(glGetUniformLocation(prog, (base + "linear").c_str()), 0.15f);
      glUniform1f(glGetUniformLocation(prog, (base + "quadratic").c_str()),
                  0.08f);
      glUniform1i(glGetUniformLocation(prog, (base + "enabled").c_str()),
                  c.enabled ? 1 : 0);
    }
    int nextLight = (int)candles.size();
    if (castleHallLights && nextLight <= 6) {
      glm::vec3 warm(1.15f, 1.05f, 0.88f);
      glm::vec3 pVault(0.0f, 24.5f, 135.0f);
      glUniform3fv(glGetUniformLocation(prog, "pointLights[6].position"), 1,
                   glm::value_ptr(pVault));
      glUniform3fv(glGetUniformLocation(prog, "pointLights[6].color"), 1,
                   glm::value_ptr(warm * 1.1f));
      glUniform1f(glGetUniformLocation(prog, "pointLights[6].constant"), 0.32f);
      glUniform1f(glGetUniformLocation(prog, "pointLights[6].linear"), 0.07f);
      glUniform1f(glGetUniformLocation(prog, "pointLights[6].quadratic"),
                  0.018f);
      glUniform1i(glGetUniformLocation(prog, "pointLights[6].enabled"), 1);
      glm::vec3 pFront(0.0f, 21.0f, 108.0f);
      glUniform3fv(glGetUniformLocation(prog, "pointLights[7].position"), 1,
                   glm::value_ptr(pFront));
      glUniform3fv(glGetUniformLocation(prog, "pointLights[7].color"), 1,
                   glm::value_ptr(warm));
      glUniform1f(glGetUniformLocation(prog, "pointLights[7].constant"), 0.35f);
      glUniform1f(glGetUniformLocation(prog, "pointLights[7].linear"), 0.08f);
      glUniform1f(glGetUniformLocation(prog, "pointLights[7].quadratic"),
                  0.022f);
      glUniform1i(glGetUniformLocation(prog, "pointLights[7].enabled"), 1);
      nextLight = 8;
    }

    {
      float nf = glm::clamp(-g_sunElev * 4.0f, 0.0f, 1.0f); 
      int lampOn = (nf > 0.05f) ? 1 : 0;

      glm::vec3 lampCol(18.0f * nf, 11.0f * nf, 3.0f * nf);

      struct LPBase { float x, hill, z; };
      std::vector<LPBase> g_lampposts = {
        {-52.0f, HILL_A_Y, 102.0f}, { 52.0f, HILL_A_Y, 102.0f}, {-52.0f, HILL_A_Y, 168.0f}, { 52.0f, HILL_A_Y, 168.0f},
        {-44.0f, HILL_B_Y, -10.0f}, { 44.0f, HILL_B_Y, -10.0f}, {-44.0f, HILL_B_Y, -36.0f}, { 44.0f, HILL_B_Y, -36.0f},
        {-28.0f, HILL_F_Y, -220.0f}, { 28.0f, HILL_F_Y, -220.0f}, {-28.0f, HILL_F_Y, -260.0f}, { 28.0f, HILL_F_Y, -260.0f},
        {103.0f, HILL_E_Y, -141.0f}, {148.0f, HILL_E_Y, -141.0f}, {103.0f, HILL_E_Y, -170.0f}, {148.0f, HILL_E_Y, -170.0f},
        {218.0f, HILL_C_Y, -24.0f}, {264.0f, HILL_C_Y, -24.0f}, {218.0f, HILL_C_Y, -57.0f}, {264.0f, HILL_C_Y, -57.0f},
        {-254.0f, HILL_D_Y, 54.0f}, {-208.0f, HILL_D_Y, 54.0f}, {-254.0f, HILL_D_Y, 87.0f}, {-208.0f, HILL_D_Y, 87.0f}
      };

      int lampBase = 8; 
      int li = 0;
      for (const auto& base : g_lampposts) {
        int slot = lampBase + li;
        std::string pfx = "pointLights[" + std::to_string(slot) + "].";

        glm::vec3 corePos(base.x + 3.8f, base.hill + 0.3f + 19.85f, base.z);

        glUniform3fv(glGetUniformLocation(prog, (pfx+"position").c_str()),  1, glm::value_ptr(corePos));
        glUniform3fv(glGetUniformLocation(prog, (pfx+"color").c_str()),     1, glm::value_ptr(lampCol));

        glUniform1f (glGetUniformLocation(prog, (pfx+"constant").c_str()),  1.0f);
        glUniform1f (glGetUniformLocation(prog, (pfx+"linear").c_str()),    0.045f);
        glUniform1f (glGetUniformLocation(prog, (pfx+"quadratic").c_str()), 0.0075f);
        glUniform1i (glGetUniformLocation(prog, (pfx+"enabled").c_str()),   lampOn);
        li++;
      }
      if (nextLight < lampBase + li) nextLight = lampBase + li;
    }

    for (int i = nextLight; i < MAX_POINT_LIGHTS; i++) {
      std::string base = "pointLights[" + std::to_string(i) + "].enabled";
      glUniform1i(glGetUniformLocation(prog, base.c_str()), 0);
    }

    glUniform3fv(glGetUniformLocation(prog, "spotLight.color"), 1,
                 glm::value_ptr(spotLightData.color));
    glUniform1f(glGetUniformLocation(prog, "spotLight.cutOff"),
                spotLightData.cutOff);
    glUniform1f(glGetUniformLocation(prog, "spotLight.outerCutOff"),
                spotLightData.outerCutOff);
    glUniform1f(glGetUniformLocation(prog, "spotLight.constant"),
                spotLightData.constant);
    glUniform1f(glGetUniformLocation(prog, "spotLight.linear"),
                spotLightData.linear);
    glUniform1f(glGetUniformLocation(prog, "spotLight.quadratic"),
                spotLightData.quadratic);

    int fw, fh;
    glfwGetFramebufferSize(win, &fw, &fh);
    if (activeCamera < 0 || activeCamera > 3)
      activeCamera = 0;
    renderViewport(prog, cameras[activeCamera], 0, fw, fh);

    glfwSwapBuffers(win);
    glfwPollEvents();
  }

  glDeleteVertexArrays(1, &cubeVAO);
  glDeleteBuffers(1, &cubeVBO);
  glDeleteVertexArrays(1, &pyramidVAO);
  glDeleteBuffers(1, &pyramidVBO);
  glDeleteVertexArrays(1, &sphereVAO);
  glDeleteBuffers(1, &sphereVBO);
  glDeleteVertexArrays(1, &candleVAO);
  glDeleteBuffers(1, &candleVBO);
  glDeleteVertexArrays(1, &flameVAO);
  glDeleteBuffers(1, &flameVBO);
  glDeleteProgram(prog);
  glfwTerminate();
  return 0;
}