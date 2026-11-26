#define NOMINMAX
#include "CSceneBase.h"
#include "CCamera.h"
#include "HouseMesh.h"
#include "stb_image.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>

namespace {
GLuint loadTexture(const char* path) {
    int width = 0, height = 0, channels = 0;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* pixels = stbi_load(path, &width, &height, &channels, STBI_rgb_alpha);
    if (!pixels) {
        std::cerr << "Cannot load texture: " << path << '\n';
        return 0;
    }
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(pixels);
    return id;
}

void drawGround(GLuint texture) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1,1,1);
    constexpr float corners[4][4] = {{-30,-30,0,24},{-30,30,0,0},{30,30,24,0},{30,-30,24,24}};
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    for (const auto& p : corners) {
        glTexCoord2f(p[2], p[3]);
        glVertex3f(p[0], -0.05f, p[1]);
    }
    glEnd();
}

void drawHouse(const HouseMesh& mesh, GLuint texture) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1,1,1);
    glBegin(GL_TRIANGLES);
    for (const auto& face : mesh.triangles) {
        glNormal3f(face.nx, face.ny, face.nz);
        for (const auto& v : face.vertices) {
            glTexCoord2f(v.u, v.v);
            glVertex3f(v.x, v.y, v.z);
        }
    }
    glEnd();
}

CCamera initialCamera() {
    CCamera camera(glm::vec3(19,12,29), glm::vec3(0,1,0), -123.2f, -12.0f);
    camera.MovementSpeed = 12.0f;
    return camera;
}

void updateCamera(CCamera& camera, const InputManager& input, float dt) {
    if (input.IsKeyPressed(GLFW_KEY_W)) camera.ProcessKeyboard(FORWARD,dt);
    if (input.IsKeyPressed(GLFW_KEY_S)) camera.ProcessKeyboard(BACKWARD,dt);
    if (input.IsKeyPressed(GLFW_KEY_A)) camera.ProcessKeyboard(LEFT,dt);
    if (input.IsKeyPressed(GLFW_KEY_D)) camera.ProcessKeyboard(RIGHT,dt);
    if (input.IsKeyPressed(GLFW_KEY_SPACE)) camera.Position.y += camera.MovementSpeed * dt;
    if (input.IsKeyPressed(GLFW_KEY_LEFT_SHIFT)) camera.Position.y -= camera.MovementSpeed * dt;
    auto delta = input.GetMouseDelta();
    camera.ProcessMouseMovement(delta.x,delta.y);
    camera.ProcessMouseScroll(input.GetScrollOffset());
}

void renderScene(const HouseMesh& mesh, GLuint house, GLuint ground, CCamera& camera, int width, int height, bool wireframe) {
    glViewport(0,0,width,height);
    glClearColor(0.31f,0.48f,0.65f,1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
        static_cast<float>(width) / static_cast<float>(height), 0.1f, 150.0f);
    glLoadMatrixf(glm::value_ptr(projection));
    glMatrixMode(GL_MODELVIEW);
    const glm::mat4 view = camera.GetViewMatrix();
    glLoadMatrixf(glm::value_ptr(view));
    const GLfloat lightPosition[] = {14,25,20,1};
    glLightfv(GL_LIGHT0,GL_POSITION,lightPosition);
    drawGround(ground);
    if (wireframe) {
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
    }
    drawHouse(mesh,house);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
}
}

int main() {
    HouseMesh mesh;
    std::string error;
    if (!mesh.load("Casa.txt",error)) { std::cerr << error << '\n'; return 1; }
    std::cout << mesh.triangles.size() << " triangles loaded\n";
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,6);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_COMPAT_PROFILE);
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH,SCR_HEIGHT,"Exercicio 4 - House Mesh",nullptr,nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { glfwDestroyWindow(window); glfwTerminate(); return 1; }
    glfwSwapInterval(1);
    auto& input = InputManager::GetInstance();
    input.Initialize(window);
    input.SetCursorMode(GLFW_CURSOR_DISABLED);
    GLuint house = loadTexture("CasaTex.jpg"), ground = loadTexture("grama.bmp");
    if (!house || !ground) {
        glDeleteTextures(1,&house); glDeleteTextures(1,&ground);
        glfwDestroyWindow(window); glfwTerminate(); return 1;
    }
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE);
    const GLfloat ambient[] = {0.45f,0.45f,0.45f,1};
    const GLfloat diffuse[] = {0.75f,0.75f,0.75f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window,true);
    ImGui_ImplOpenGL3_Init();
    CCamera camera = initialCamera();
    bool wireframe = false;
    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        const double now = glfwGetTime();
        float dt = float(std::min(now-previous,0.1));
        previous = now;
        if (input.IsKeyJustPressed(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window,true);
        if (input.IsKeyJustPressed(GLFW_KEY_TAB)) wireframe = !wireframe;
        if (input.IsKeyJustPressed(GLFW_KEY_R)) camera = initialCamera();
        else updateCamera(camera,input,dt);
        int width,height;
        glfwGetFramebufferSize(window,&width,&height);
        if (width > 0 && height > 0) {
            renderScene(mesh,house,ground,camera,width,height,wireframe);
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(12,12),ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.8f);
            ImGui::Begin("Casa.txt",nullptr,ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoCollapse);
            ImGui::Text("Triangles: %zu | Vertices: %zu",mesh.triangles.size(),mesh.triangles.size()*3);
            ImGui::Text("WASD / mouse | Space / Shift | R: reset");
            ImGui::Text("TAB: %s | ESC: exit",wireframe ? "Wireframe" : "Textured");
            ImGui::End();
            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }
        input.Update();
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glDeleteTextures(1,&house); glDeleteTextures(1,&ground);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
