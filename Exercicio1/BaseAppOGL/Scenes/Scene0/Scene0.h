#pragma once
#include "Engine/CSceneBase.h"
#include "Engine/CCamera.h"
#include "Engine/CShader.h"
#include "Engine/CPrimitives.h"
#include <vector>

class Scene0 : public CSceneBase
{
public:
    Scene0();
    ~Scene0() override = default;
    void DrawScene(float deltaTime) override;
    void ProcessSceneInput(GLFWwindow* window, float deltaTime) override;
    void ShowGUI();
private:
    struct Floco { glm::vec3 pos; float velocidade; float fase; };
    CCamera camera;
    CShader shader;
    CPrimitives esfera, cilindro, cone, plano;
    std::vector<Floco> neve;
    bool bShowGUI = false;
    bool mostrarNeve = true;
    bool animar = true;
    float tempo = 0.0f;
    glm::vec4 fundo{0.055f, 0.09f, 0.16f, 1.0f};
    void Desenhar(CPrimitives& forma, const glm::mat4& pai,
        const glm::vec3& pos, const glm::vec3& escala, const glm::vec3& cor);
    void CriarArvore(const glm::vec3& posicao, const glm::vec3& escala);
    void CriarBoneco(float angulo);
    void AtualizarNeve(float dt);
};
