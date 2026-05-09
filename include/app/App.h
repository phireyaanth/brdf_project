#ifndef APP_H
#define APP_H

#include <array>
#include <memory>
#include <vector>

#include <glm/glm.hpp>

#include "app/Window.h"
#include "brdf/Light.h"
#include "util/Camera.h"


class Shader;
class Renderable;
class MerlTexture;
class Pedestal;


class App : private Window
{
public:
    static App & getInstance();

    void run();

private:
    static void cursorPosCallback(GLFWwindow *, double, double);
    static void framebufferSizeCallback(GLFWwindow *, int, int);
    static void keyCallback(GLFWwindow *, int, int, int, int);
    static void mouseButtonCallback(GLFWwindow *, int, int, int);
    static void scrollCallback(GLFWwindow *, double, double);

    static void perFrameTimeLogic(GLFWwindow *);
    static void processKeyInput(GLFWwindow *);

    // from CMakeLists.txt, compile definition
    static constexpr char kWindowName[] {WINDOW_NAME};
    static constexpr int kWindowWidth {1000};
    static constexpr int kWindowHeight {1000};

private:
    App();
    ~App();

    void initializeShadersAndObjects();

    void render();

    // Shaders.
    std::unique_ptr<Shader> pLineShader;
    std::unique_ptr<Shader> pMeshShader;
    std::unique_ptr<Shader> pSphereShader;
    std::unique_ptr<Shader> pMerlShader;
    std::unique_ptr<Shader> pSphereMerlShader;

    // MERL textures (Phase 7+). Index aligned with `shapes`; entries are
    // null for shapes that don't use a MERL material.
    std::vector<std::unique_ptr<MerlTexture>> merlTextures;

    // Objects to render.
    std::vector<std::unique_ptr<Renderable>> shapes;

    // Showcase mode: keys 0..7 toggle between grid view (0) and single-shape
    // views (1..7). The pedestal renders beneath the active shape.
    int activeView {0};   // 0 = grid view (default); 1..7 = single-shape showcase
    int lastActiveView {-1};         // tracks change so we only snap camera on transitions
    bool needsCameraSnap {true};     // snap on first frame too, for tidy startup
    std::unique_ptr<Pedestal> pedestal;
    std::unique_ptr<MerlTexture> pedestalTexture;

    // Per-light enable flags toggled by F1..F4.
    bool sunEnabled    {true};
    bool point0Enabled {true};
    bool point1Enabled {true};
    bool point2Enabled {true};
    // Press-edge debounce: track previous key state so holding the F key
    // doesn't flicker the toggle every frame.
    bool prevF1 {false}, prevF2 {false}, prevF3 {false}, prevF4 {false};

    // Viewing
    Camera camera {{0.0f, 0.0f, 10.0f}};
    glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);

    // Lighting (Phase 3). These are the *active* env's values; F1-F4 toggle
    // them and I/J/K/L/U/O move pointLights[0]. They are overwritten from the
    // active Environment on every view change (keys 0..7).
    DirectionalLight sunLight {};
    std::vector<PointLight> pointLights;
    glm::vec3 ambientColor {0.02f, 0.02f, 0.02f};  // near-zero ambient for black-room aesthetic

    // Per-view "own world" environment: each showcase view (1..7) has its own
    // sun, point-light rig, ambient, background, and camera framing so each
    // shape gets a fully distinct showroom. Grid view (0) uses gridEnvironment.
    struct Environment
    {
        DirectionalLight        sun;
        std::vector<PointLight> pointLights;     // absolute world positions
        glm::vec3               ambientColor;
        glm::vec3               backgroundColor; // glClearColor for this view
        glm::vec3               cameraPosition;
        float                   cameraYaw;
        float                   cameraPitch;
    };

    Environment                  gridEnvironment;
    std::array<Environment, 7>   shapeEnvironments;
    glm::vec3                    clearColor {0.0f, 0.0f, 0.0f};

    // Frontend GUI
    double timeElapsedSinceLastFrame {0.0};
    double lastFrameTimeStamp {0.0};

    bool mousePressed {false};
    glm::dvec2 mousePos {0.0, 0.0};

    // Used for camera movement from mouse dragging.
    // Note lastMouseLeftClickPos is different from lastMouseLeftPressPos.
    // If you press left button (and hold it there) and move the mouse,
    // lastMouseLeftPressPos gets updated to the current mouse position
    // (while lastMouseLeftClickPos, if there is one, remains the original value).
    glm::dvec2 lastMouseLeftClickPos {0.0, 0.0};
    glm::dvec2 lastMouseLeftPressPos {0.0, 0.0};
};


#endif  // APP_H
