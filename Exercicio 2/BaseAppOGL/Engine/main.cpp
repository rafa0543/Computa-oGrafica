#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <iostream>
#include "Defines.h"
#include "CCamera.h"
#include "CInputManager.h"
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "../Scenes/Scene0/Empilhamento.h"
#pragma comment(lib, "opengl32.lib")

namespace {
// Oito vertices compartilhados por seis faces de um cubo de lado 1.
constexpr GLfloat vertices[8][3] = {
    {-0.5f,-0.5f,-0.5f}, {0.5f,-0.5f,-0.5f},
    {0.5f,0.5f,-0.5f}, {-0.5f,0.5f,-0.5f},
    {-0.5f,-0.5f,0.5f}, {0.5f,-0.5f,0.5f},
    {0.5f,0.5f,0.5f}, {-0.5f,0.5f,0.5f}
};
constexpr int faces[6][4] = {
    {4,5,6,7}, {1,0,3,2}, {0,4,7,3},
    {5,1,2,6}, {7,6,2,3}, {0,1,5,4}
};
constexpr GLfloat normais[6][3] = {
    {0,0,1}, {0,0,-1}, {-1,0,0}, {1,0,0}, {0,1,0}, {0,-1,0}
};

void desenharBloco(float x, float y, float z, float sx, float sy, float sz,
                   const Empilhamento::Cor& cor, bool contorno = false) {
    glPushMatrix();
    glTranslatef(x,y,z);
    glScalef(sx,sy,sz);
    glColor3f(cor.r,cor.g,cor.b);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f,1.0f);
    glBegin(GL_QUADS);
    for (int f = 0; f < 6; ++f) {
        glNormal3fv(normais[f]);
        for (int indice : faces[f]) glVertex3fv(vertices[indice]);
    }
    glEnd();
    glDisable(GL_POLYGON_OFFSET_FILL);
    if (contorno) {
        constexpr int arestas[12][2] = {
            {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},
            {0,4},{1,5},{2,6},{3,7}
        };
        glDisable(GL_LIGHTING);
        glColor3f(0.09f,0.11f,0.15f);
        glBegin(GL_LINES);
        for (const auto& a : arestas) {
            glVertex3fv(vertices[a[0]]); glVertex3fv(vertices[a[1]]);
        }
        glEnd();
        glEnable(GL_LIGHTING);
    }
    glPopMatrix();
}

void desenharRecipiente() {
    const Empilhamento::Cor metal{0.33f,0.42f,0.52f};
    desenharBloco(0,-0.15f,0,5.4f,0.3f,1.35f,metal);
    for (float lado : {-1.0f,1.0f}) {
        desenharBloco(lado*2.6f,5.0f,0,0.2f,10.0f,1.35f,metal);
    }
}

void desenharPilhas(const Empilhamento& simulacao) {
    for (int coluna = 0; coluna < Empilhamento::NUM_PILHAS; ++coluna) {
        const auto& pilha = simulacao.obterPilha(coluna);
        for (std::size_t nivel = 0; nivel < pilha.size(); ++nivel) {
            // Cada centro sobe exatamente uma unidade: cubos de lado 1 sem folgas.
            desenharBloco(static_cast<float>(coluna)-2.0f,
                static_cast<float>(nivel)+0.5f,0,1,1,1,pilha[nivel],true);
        }
    }
}

void renderizar(GLFWwindow* janela, CCamera& camera, const Empilhamento& simulacao) {
    int largura, altura;
    glfwGetFramebufferSize(janela,&largura,&altura);
    if (largura <= 0 || altura <= 0) return;
    glViewport(0,0,largura,altura);
    glClearColor(0.075f,0.10f,0.15f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const glm::mat4 projecao = glm::perspective(glm::radians(camera.Zoom),
        static_cast<float>(largura) / static_cast<float>(altura), 0.1f, 100.0f);
    glLoadMatrixf(glm::value_ptr(projecao));
    glMatrixMode(GL_MODELVIEW);
    const glm::mat4 vista = camera.GetViewMatrix();
    glLoadMatrixf(glm::value_ptr(vista));
    const GLfloat luz[] = {8,14,12,1};
    const GLfloat ambiente[] = {0.30f,0.30f,0.30f,1};
    const GLfloat difusa[] = {0.9f,0.9f,0.9f,1};
    glLightfv(GL_LIGHT0,GL_POSITION,luz);
    glLightfv(GL_LIGHT0,GL_AMBIENT,ambiente);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,difusa);
    desenharRecipiente();
    desenharPilhas(simulacao);
    glDisable(GL_LIGHTING);
}

void painel(Empilhamento& simulacao, bool& pausado, bool cameraLivre) {
    ImGui::SetNextWindowPos(ImVec2(12,12),ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(270,0),ImGuiCond_FirstUseEver);
    ImGui::Begin("Empilhamento de cubos");
    ImGui::Text("Total: %d / %d",simulacao.total(),Empilhamento::CAPACIDADE);
    ImGui::ProgressBar(simulacao.total()/50.0f,ImVec2(-1,0));
    ImGui::Text("Ciclos concluidos: %u",simulacao.ciclosConcluidos());
    ImGui::Text("Proximo passo: %.1f s",simulacao.tempoAteProximoPasso());
    ImGui::Separator();
    for (int i=0; i<Empilhamento::NUM_PILHAS; ++i) {
        ImGui::Text("Pilha %d: %d / 10",i+1,static_cast<int>(simulacao.obterPilha(i).size()));
    }
    ImGui::Separator();
    if (ImGui::Button(pausado ? "Continuar" : "Pausar")) pausado = !pausado;
    ImGui::SameLine();
    if (ImGui::Button("Reiniciar")) simulacao.reiniciar();
    ImGui::TextUnformatted(cameraLivre ? "TAB: liberar cursor" : "TAB: camera livre");
    ImGui::TextUnformatted("WASD + mouse | Q/E: altura");
    ImGui::TextUnformatted("R: restaurar camera | ESC: sair");
    ImGui::End();
}
}

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,6);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_COMPAT_PROFILE);
    GLFWwindow* janela = glfwCreateWindow(SCR_WIDTH,SCR_HEIGHT,"Exercicio 2 - Empilhamento",nullptr,nullptr);
    if (!janela) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(janela);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { glfwDestroyWindow(janela); glfwTerminate(); return 1; }
    auto& entrada = InputManager::GetInstance();
    entrada.Initialize(janela);
    entrada.SetCursorMode(GLFW_CURSOR_NORMAL);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(janela,true);
    ImGui_ImplOpenGL3_Init("#version 330");

    Empilhamento simulacao;
    CCamera camera(glm::vec3(0,5.4f,18.5f));
    bool pausado = false, cameraLivre = false;
    double anterior = glfwGetTime();
    while (!glfwWindowShouldClose(janela)) {
        glfwPollEvents();
        const double agora = glfwGetTime();
        const double dt = agora-anterior;
        anterior = agora;
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        if (entrada.IsKeyJustPressed(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(janela,true);
        if (entrada.IsKeyJustPressed(GLFW_KEY_TAB)) {
            cameraLivre = !cameraLivre;
            entrada.SetCursorMode(cameraLivre ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        }
        if (entrada.IsKeyJustPressed(GLFW_KEY_R) && !ImGui::GetIO().WantTextInput)
            camera = CCamera(glm::vec3(0,5.4f,18.5f));
        if (cameraLivre) {
            const float movimento = static_cast<float>((std::min)(dt,0.1));
            if (entrada.IsKeyPressed(GLFW_KEY_W)) camera.ProcessKeyboard(FORWARD,movimento);
            if (entrada.IsKeyPressed(GLFW_KEY_S)) camera.ProcessKeyboard(BACKWARD,movimento);
            if (entrada.IsKeyPressed(GLFW_KEY_A)) camera.ProcessKeyboard(LEFT,movimento);
            if (entrada.IsKeyPressed(GLFW_KEY_D)) camera.ProcessKeyboard(RIGHT,movimento);
            if (entrada.IsKeyPressed(GLFW_KEY_E)) camera.Position.y += camera.MovementSpeed*movimento;
            if (entrada.IsKeyPressed(GLFW_KEY_Q)) camera.Position.y -= camera.MovementSpeed*movimento;
            const auto mouse = entrada.GetMouseDelta();
            camera.ProcessMouseMovement(mouse.x,mouse.y);
            camera.ProcessMouseScroll(entrada.GetScrollOffset());
        }
        if (!pausado) simulacao.atualizar(dt);
        painel(simulacao,pausado,cameraLivre);
        renderizar(janela,camera,simulacao);
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(janela);
        entrada.Update();
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(janela);
    glfwTerminate();
    return 0;
}
