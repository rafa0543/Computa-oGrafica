#include "Scene0.h"
#include <cmath>
#include <random>

namespace {
    const glm::mat4 identidade(1.0f);
    struct Arvore { glm::vec3 pos; glm::vec3 escala; };
    const Arvore floresta[] = {
        {{-4.8f,0,-1.8f}, {1.05f,1.15f,1.05f}},
        {{ 4.5f,0,-2.8f}, {0.9f,1.05f,0.9f}},
        {{-2.8f,0,-6.5f}, {1.0f,1.35f,1.0f}},
        {{ 1.0f,0,-8.5f}, {1.2f,1.3f,1.2f}},
        {{ 6.0f,0,-7.0f}, {1.15f,1.4f,1.15f}},
        {{-7.0f,0,-8.0f}, {1.25f,1.5f,1.25f}}
    };
}

Scene0::Scene0() : camera({0.0f, 4.3f, 13.0f}, {0,1,0}, -90.0f, -10.0f)
{
    shader.LoadShader("Inverno", "Scenes/Common/Inverno.vert", "Scenes/Common/Inverno.frag");
    // Cada malha e criada uma unica vez, e reutilizada em todos os objetos.
    esfera.generateSphere(1.0f, 24, 16); esfera.setupBuffers();
    cilindro.generateCylinder(1.0f, 1.0f, 28); cilindro.setupBuffers();
    cone.generateCone(1.0f, 1.0f, 28); cone.setupBuffers();
    plano.generatePlane(32.0f, 32.0f); plano.setupBuffers();

    std::mt19937 rng(37);
    std::uniform_real_distribution<float> horizontal(-14.0f,14.0f);
    std::uniform_real_distribution<float> altura(0.0f,12.0f);
    std::uniform_real_distribution<float> velocidade(0.8f,2.0f);
    for (int i=0; i<160; ++i) {
        neve.push_back({{horizontal(rng), altura(rng), horizontal(rng)},
            velocidade(rng), horizontal(rng)});
    }
}

// Transformacao local: primeiro escala, depois deslocamento; o pai agrupa as partes.
void Scene0::Desenhar(CPrimitives& forma, const glm::mat4& pai,
    const glm::vec3& pos, const glm::vec3& escala, const glm::vec3& cor)
{
    const glm::mat4 modelo = glm::scale(glm::translate(pai,pos),escala);
    shader.SetMat4("model", modelo);
    shader.SetVec3("cor", cor);
    forma.render();
}

void Scene0::CriarArvore(const glm::vec3& posicao, const glm::vec3& escala)
{
    const auto base = glm::scale(glm::translate(identidade,posicao),escala);
    Desenhar(cilindro,base,{0,0.65f,0},{0.23f,1.3f,0.23f},{0.42f,0.23f,0.11f});
    // Tres camadas de folhas, com raios decrescentes.
    for (int camada=0; camada<3; ++camada) {
        const float raio = 1.35f - camada*0.29f;
        const float y = 1.9f + camada*0.78f;
        Desenhar(cone,base,{0,y,0},{raio,1.85f,raio},
            {0.045f,0.36f + 0.08f*camada,0.22f});
    }
}

void Scene0::CriarBoneco(float angulo)
{
    // O boneco inteiro gira em torno do centro da esfera inferior.
    const auto base = glm::rotate(glm::translate(identidade,{0,0.95f,0}),
        glm::radians(angulo),glm::vec3(0,0,1));
    const glm::vec3 branco(0.95f,0.98f,1.0f), escuro(0.045f,0.075f,0.12f);
    const glm::vec3 azul(0.10f,0.30f,0.67f), vermelho(0.72f,0.10f,0.14f);
    const float alturas[] = {0,1.25f,2.20f};
    const float raios[] = {0.95f,0.65f,0.47f};
    for (int i=0; i<3; ++i)
        Desenhar(esfera,base,{0,alturas[i],0},glm::vec3(raios[i]),branco);
    for (float lado : {-1.0f,1.0f})
        Desenhar(esfera,base,{lado*0.16f,2.28f,0.43f},glm::vec3(0.065f),escuro);
    // O cone aponta originalmente para Y; a rotacao o orienta para +Z.
    const auto nariz = glm::rotate(glm::translate(base,{0,2.15f,0.54f}),
        glm::radians(90.0f),glm::vec3(1,0,0));
    Desenhar(cone,nariz,{0,0,0},{0.085f,0.34f,0.085f},{1.0f,0.45f,0.09f});
    Desenhar(cilindro,base,{0,2.58f,0},{0.57f,0.10f,0.57f},azul);
    Desenhar(cilindro,base,{0,2.86f,0},{0.36f,0.48f,0.36f},azul);
    Desenhar(cilindro,base,{0,2.67f,0},{0.365f,0.08f,0.365f},vermelho);
    for (int i=0; i<3; ++i) {
        const float y = 1.25f + (i-1)*0.24f;
        const float z = std::sqrt(0.65f*0.65f - (y-1.25f)*(y-1.25f));
        Desenhar(esfera,base,{0,y,z},glm::vec3(0.075f),vermelho);
    }
}

void Scene0::AtualizarNeve(float dt)
{
    for (auto& floco : neve) {
        floco.pos.y -= floco.velocidade*dt;
        if (floco.pos.y < 0.0f) floco.pos.y += 12.0f;
        auto pos = floco.pos;
        pos.x += 0.35f*std::sin(tempo + floco.fase);
        Desenhar(esfera,identidade,pos,glm::vec3(0.032f),{0.92f,0.96f,1.0f});
    }
}

void Scene0::DrawScene(float deltaTime)
{
    if (animar) tempo += deltaTime;
    glClearColor(fundo.r,fundo.g,fundo.b,fundo.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.Use("Inverno");
    GLint viewport[4]; glGetIntegerv(GL_VIEWPORT,viewport);
    const float aspecto = viewport[3] > 0 ? float(viewport[2])/viewport[3] : ASPECT_RATIO;
    shader.SetMat4("projection",glm::perspective(glm::radians(camera.Zoom),aspecto,Z_NEAR,Z_FAR));
    shader.SetMat4("view",camera.GetViewMatrix());
    Desenhar(plano,identidade,{0,0,0},{1,1,1},{0.86f,0.92f,0.99f});
    for (const auto& arvore : floresta) CriarArvore(arvore.pos,arvore.escala);
    // Seno produz movimento suave de -45 a +45 graus, sem acumular rotacao.
    CriarBoneco(45.0f*std::sin(tempo*1.7f));
    if (mostrarNeve) AtualizarNeve(animar ? deltaTime : 0.0f);
}

void Scene0::ProcessSceneInput(GLFWwindow*, float deltaTime)
{
    auto& input = InputManager::GetInstance();
    if (input.IsKeyJustPressed(GLFW_KEY_ENTER)) {
        bShowGUI = !bShowGUI;
        input.SetCursorMode(bShowGUI ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    }
    if (bShowGUI) { ShowGUI(); return; }
    camera.MovementSpeed = input.IsKeyPressed(GLFW_KEY_LEFT_SHIFT) ? SPEED_MULTIPLIER : SPEED;
    struct Controle { int tecla; Camera_Movement direcao; };
    const Controle controles[] = {{GLFW_KEY_W,FORWARD},{GLFW_KEY_S,BACKWARD},
        {GLFW_KEY_A,LEFT},{GLFW_KEY_D,RIGHT},{GLFW_KEY_E,UP},{GLFW_KEY_Q,DOWN},
        {GLFW_KEY_SPACE,UP}};
    for (const auto& controle : controles)
        if (input.IsKeyPressed(controle.tecla)) camera.ProcessKeyboard(controle.direcao,deltaTime);
    const auto mouse = input.GetMouseDelta();
    camera.ProcessMouseMovement(mouse.x,mouse.y);
    camera.ProcessMouseScroll(input.GetScrollOffset());
}

void Scene0::ShowGUI()
{
    ImGui::Begin("Cena de inverno");
    ImGui::Checkbox("Animar cena", &animar);
    ImGui::Checkbox("Exibir neve", &mostrarNeve);
    ImGui::ColorEdit4("Cor do ceu", &fundo[0]);
    ImGui::Text("Angulo: %.1f graus",45.0f*std::sin(tempo*1.7f));
    ImGui::End();
}
