#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <shader/shader.h>
#include <camera/camera.h>
#include <model/model_folder.h>
#include <array>
#include <cmath>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

static fs::path executableDirectory()
{
#ifdef __APPLE__
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> path(size);
    _NSGetExecutablePath(path.data(), &size);
    return fs::canonical(path.data()).parent_path();
#elif defined(_WIN32)
    std::vector<wchar_t> path(32768);
    DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length == path.size()) throw std::runtime_error("Cannot locate engine executable");
    return fs::path(std::wstring(path.data(), length)).parent_path();
#else
    return fs::canonical("/proc/self/exe").parent_path();
#endif
}


void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void processInput(GLFWwindow *window);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);


// Константы
const unsigned int SCR_WIDTH = 900;
const unsigned int SCR_HEIGHT = 600;

// Камера
Camera camera(glm::vec3(0.0f, 0.0f, 5.f));

bool isFirstMouse = true;
float lastX = SCR_WIDTH / 2.0;
float lastY = SCR_HEIGHT / 2.0;

// Тайминги
float deltaTime = 0.0f; // время между текущим кадром и последним кадром
float lastFrame = 0.0f;

static Mesh makeLightCube()
{
    // Первые четыре вершины лежат на задней грани, остальные — на передней.
    const std::vector<Vertex> corners = {
        {{-1, -1, -1}}, {{1, -1, -1}}, {{-1, 1, -1}}, {{1, 1, -1}},
        {{-1, -1,  1}}, {{1, -1,  1}}, {{-1, 1,  1}}, {{1, 1,  1}}
    };
    const std::vector<unsigned int> triangles = {
        0, 1, 3,  0, 3, 2,   // задняя грань
        4, 6, 7,  4, 7, 5,   // передняя
        0, 4, 5,  0, 5, 1,   // нижняя
        2, 3, 7,  2, 7, 6,   // верхняя
        0, 2, 6,  0, 6, 4,   // левая
        1, 5, 7,  1, 7, 3    // правая
    };
    return Mesh(corners, triangles);
}

// Цвета RGB задаются числами от 0 до 1. Первый фон используется при запуске.
static const std::array<glm::vec3, 5> backgroundColors = {{
    {0.05f, 0.05f, 0.05f}, // графитовый
    {0.46f, 0.46f, 0.46f}, // серый
    {0.90f, 0.90f, 0.90f}, // светлый
    {0.10f, 0.17f, 0.28f}, // тёмно-синий
    {0.23f, 0.18f, 0.14f}  // коричневый
}};

static const std::array<glm::vec3, 9> lightColors = {{
    {1.00f, 1.00f, 1.00f}, // 1 — белый
    {1.00f, 0.08f, 0.05f}, // 2 — красный
    {1.00f, 0.35f, 0.04f}, // 3 — оранжевый
    {1.00f, 0.85f, 0.08f}, // 4 — жёлтый
    {0.08f, 1.00f, 0.16f}, // 5 — зелёный
    {0.08f, 0.90f, 1.00f}, // 6 — голубой
    {0.08f, 0.18f, 1.00f}, // 7 — синий
    {0.62f, 0.12f, 1.00f}, // 8 — фиолетовый
    {1.00f, 0.18f, 0.53f}  // 9 — розовый
}};

struct SceneSettings
{
    std::size_t backgroundIndex = 0;
    glm::vec3 lightColor = lightColors[0];
    float brightness = 5.0f;
    float ambientIntensity = 0.12f;
};

static SceneSettings scene;

static void sceneKeyCallback(GLFWwindow*, int key, int, int action, int)
{
    // Одно нажатие выбирает цвет. Удержание стрелки меняет параметр несколько раз.
    if (action == GLFW_PRESS) {
        if (key >= GLFW_KEY_1 && key <= GLFW_KEY_9) {
            scene.lightColor = lightColors[key - GLFW_KEY_1];
        } else if (key >= GLFW_KEY_KP_1 && key <= GLFW_KEY_KP_9) {
            scene.lightColor = lightColors[key - GLFW_KEY_KP_1];
        } else if (key == GLFW_KEY_B) {
            scene.backgroundIndex = (scene.backgroundIndex + 1) % backgroundColors.size();
        } else if (key == GLFW_KEY_0 || key == GLFW_KEY_KP_0) {
            scene = SceneSettings{};
        }
    }
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    switch (key) {
        case GLFW_KEY_UP:    scene.brightness = glm::min(scene.brightness + 0.5f, 20.0f); break;
        case GLFW_KEY_DOWN:  scene.brightness = glm::max(scene.brightness - 0.5f, 0.0f); break;
        case GLFW_KEY_LEFT:  scene.ambientIntensity = glm::max(scene.ambientIntensity - 0.02f, 0.0f); break;
        case GLFW_KEY_RIGHT: scene.ambientIntensity = glm::min(scene.ambientIntensity + 0.02f, 1.0f); break;
    }
}

static glm::vec3 lightPosition(double seconds)
{
    const float radius = 2.1f;
    const float height = 0.85f;
    const float radiansPerSecond = 0.25f;
    float angle = static_cast<float>(seconds) * radiansPerSecond;
    return {radius * std::cos(angle), height, radius * std::sin(angle)};
}

static void renderScene(GLFWwindow* window, const fs::path& root)
{
    fs::path shaders = root / "resources/shaders";
    Shader surface(shaders / "modelVS.glsl", shaders / "modelFS.glsl");
    Shader lamp(shaders / "vertexShaderWhite.glsl", shaders / "fragmentShaderWhite.glsl");
    Mesh cube = makeLightCube();

    fs::path modelsDirectory = root / "models";
    fs::create_directories(modelsDirectory);
    ModelFolder folder(modelsDirectory);
    double nextScan = 0;
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        if (now >= nextScan) {
            folder.refresh();
            nextScan = glfwGetTime() + 1.0;
        }
        deltaTime = glm::clamp(static_cast<float>(now) - lastFrame, 0.f, 0.1f);
        lastFrame = static_cast<float>(now);
        processInput(window);
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (!width || !height) {
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        glViewport(0, 0, width, height);
        const glm::vec3& background = backgroundColors[scene.backgroundIndex];
        glClearColor(background.r, background.g, background.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        auto projection = glm::perspective(glm::radians(camera.Zoom), float(width) / height, 0.1f, 100.f);
        auto view = camera.GetViewMatrix();
        glm::vec3 lightPos = lightPosition(now);

        lamp.use();
        lamp.setVec3("lightColor", scene.lightColor);
        lamp.setFloat("brightness", scene.brightness);
        lamp.setMat4("projection", projection);
        lamp.setMat4("view", view);
        glm::mat4 cubeTransform = glm::translate(glm::mat4(1), lightPos);
        cubeTransform = glm::scale(cubeTransform, glm::vec3(0.09f));
        lamp.setMat4("model", cubeTransform);
        cube.drawGeometry();

        if (folder.current) {
            surface.use();
            surface.setMat4("projection", projection);
            surface.setMat4("view", view);
            surface.setVec3("lightPos", lightPos);
            surface.setVec3("lightColor", scene.lightColor);
            surface.setFloat("brightness", scene.brightness);
            surface.setFloat("ambientIntensity", scene.ambientIntensity);
            surface.setVec3("cameraPos", camera.Position);
            folder.current->Draw(surface, view);
        }
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}

int main()
{
    // glfw: инициализация и конфигурирование
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // раскомментируйте эту строку, если используете macOS
#endif

    // glfw: создание окна
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Model viewer | 1-9: light | B: background | Up/Down: brightness | Left/Right: ambient | 0: reset", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, sceneKeyCallback);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: загрузка всех указателей на OpenGL-функции
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    try {
        renderScene(window, executableDirectory());
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        glfwTerminate();
        return 1;
    }
    glfwTerminate();
    return 0;
}

// Обработка всех событий ввода: запрос GLFW о нажатии/отпускании кнопки мыши в данном кадре и соответствующая обработка данных событий
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera.ProcessKeyboard(UP, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        camera.ProcessKeyboard(DOWN, deltaTime);
}

// glfw: всякий раз, когда изменяются размеры окна (пользователем или операционной системой), вызывается данная callback-функция
void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    // Убеждаемся, что окно просмотра соответствует новым размерам окна.
    // Обратите внимание, высота и ширина будут значительно больше, чем указано, на Retina-дисплеях
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    if (isFirstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        isFirstMouse = false;
    }

    float xoffset = lastX - xpos;
    float yoffset = -(lastY - ypos);

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(yoffset);
}
