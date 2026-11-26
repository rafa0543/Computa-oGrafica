// Exercicio 3 - cena texturizada com OpenGL de compatibilidade.
// Geometria, coordenadas UV, texturas e camera em funcoes independentes.
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <iostream>
#include <array>
#include <cstddef>
#include "stb_image.h"
#pragma comment(lib, "opengl32.lib")

namespace {
using Vec = glm::vec3;
struct UV { float u0, v0, u1, v1; };
// Cada quadrante do atlas tem 256x256 pixels; pequena margem evita
// que a filtragem linear misture pixels de quadrantes vizinhos.
constexpr float margem = 0.5f / 512.0f;
constexpr UV madeira{margem, margem, 0.5f-margem, 0.5f-margem};
constexpr UV janela{0.5f+margem, margem, 1.0f-margem, 0.5f-margem};
constexpr UV porta{margem, 0.5f+margem, 0.5f-margem, 1.0f-margem};
constexpr UV telhas{0.5f+margem, 0.5f+margem, 1.0f-margem, 1.0f-margem};
constexpr UV inteira{0,0,1,1};

GLuint carregarTextura(const char* nome, bool repetir) {
    int w=0, h=0, canais=0;
    stbi_set_flip_vertically_on_load(true);
    // Forca RGBA para tratar qualquer numero de canais da imagem.
    unsigned char* pixels = stbi_load(nome, &w, &h, &canais, 4);
    if (!pixels) {
        std::cerr << "Nao foi possivel abrir " << nome << '\n';
        return 0;
    }
    GLuint id=0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repetir ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repetir ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, repetir ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    if (repetir) glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(pixels);
    return id;
}

void vertice(const Vec& p, float u, float v) {
    glTexCoord2f(u,v); glVertex3f(p.x,p.y,p.z);
}
void normal(const Vec& a, const Vec& b, const Vec& c) {
    Vec n=glm::normalize(glm::cross(b-a,c-a));
    glNormal3f(n.x,n.y,n.z);
}
// Os quatro vertices devem seguir a ordem anti-horaria vistos de fora.
void quadrilatero(const Vec& a, const Vec& b, const Vec& c, const Vec& d, UV uv) {
    glBegin(GL_QUADS);
    normal(a,b,c);
    vertice(a,uv.u0,uv.v0); vertice(b,uv.u1,uv.v0);
    vertice(c,uv.u1,uv.v1); vertice(d,uv.u0,uv.v1);
    glEnd();
}
void triangulo(const Vec& a,const Vec& b,const Vec& c,UV uv) {
    glBegin(GL_TRIANGLES); normal(a,b,c);
    vertice(a,uv.u0,uv.v0); vertice(b,uv.u1,uv.v0);
    vertice(c,(uv.u0+uv.u1)*0.5f,uv.v1); glEnd();
}
// Uma parede vertical dividida em paineis de igual largura. A lista de
// regioes UV determina onde aparecem a madeira, a janela ou a porta.
template<std::size_t N>
void parede(Vec inicio, Vec fim, float altura, const std::array<UV,N>& regioes) {
    for (std::size_t i=0;i<N;++i) {
        Vec a=inicio+(fim-inicio)*(static_cast<float>(i)/N);
        Vec b=inicio+(fim-inicio)*(static_cast<float>(i+1)/N);
        const Vec topo(0,altura,0);
        quadrilatero(a,b,b+topo,a+topo,regioes[i]);
    }
}
void desenharCasa() {
    // Dimensoes locais; a casa tem a cumeeira paralela ao eixo X.
    constexpr float x=5.0f,z=2.5f,h=3.6f;
    parede(Vec(-x,0,z),Vec(x,0,z),h,std::array<UV,3>{janela,madeira,porta});
    parede(Vec(x,0,-z),Vec(-x,0,-z),h,std::array<UV,3>{madeira,madeira,madeira});
    parede(Vec(-x,0,-z),Vec(-x,0,z),h,std::array<UV,2>{madeira,janela});
    parede(Vec(x,0,z),Vec(x,0,-z),h,std::array<UV,2>{madeira,madeira});
    constexpr float pico=5.1f, e=0.38f;
    // Fechamento triangular das empenas, sem buracos entre parede e telhado.
    triangulo(Vec(-x,h,-z),Vec(-x,h,z),Vec(-x,pico,0),madeira);
    triangulo(Vec(x,h,z),Vec(x,h,-z),Vec(x,pico,0),madeira);
    // Beiral acompanha a inclinacao do telhado. Cada trecho recebe o mesmo
    // quadrante de telhas, para nao alongar a textura em toda a cumeeira.
    constexpr float yBorda=h-(pico-h)*e/z;
    constexpr int trechos=4;
    for (int i=0;i<trechos;++i) {
        float a=-(x+e)+2*(x+e)*i/trechos;
        float b=-(x+e)+2*(x+e)*(i+1)/trechos;
        quadrilatero(Vec(a,yBorda,z+e),Vec(b,yBorda,z+e),Vec(b,pico,0),Vec(a,pico,0),telhas);
        quadrilatero(Vec(b,yBorda,-z-e),Vec(a,yBorda,-z-e),Vec(a,pico,0),Vec(b,pico,0),telhas);
    }
}
void desenharCaixa(float x,float z,float lado) {
    const float m=lado*0.5f;
    // Coordenadas em torno da base: todas as caixas tocam o chao (y=0).
    const std::array<Vec,8> p{{
        {x-m,0,z+m},{x+m,0,z+m},{x+m,lado,z+m},{x-m,lado,z+m},
        {x-m,0,z-m},{x+m,0,z-m},{x+m,lado,z-m},{x-m,lado,z-m}
    }};
    constexpr int faces[6][4]={{0,1,2,3},{5,4,7,6},{4,0,3,7},
                               {1,5,6,2},{3,2,6,7},{4,5,1,0}};
    for (const auto& f:faces) quadrilatero(p[f[0]],p[f[1]],p[f[2]],p[f[3]],inteira);
}
struct Caixa { float x,z,lado; };
void desenharCena(GLuint atlas,GLuint caixa,GLuint grama) {
    glColor3f(1,1,1);
    glBindTexture(GL_TEXTURE_2D,grama);
    quadrilatero(Vec(-35,0,35),Vec(35,0,35),Vec(35,0,-35),Vec(-35,0,-35),UV{0,0,28,28});
    glBindTexture(GL_TEXTURE_2D,atlas);
    glPushMatrix(); glTranslatef(-3,0,0); desenharCasa(); glPopMatrix();
    glBindTexture(GL_TEXTURE_2D,caixa);
    const Caixa grupo[]={{6.8f,0.1f,3.2f},{5.0f,2.8f,2.0f},{4.0f,4.5f,1.15f}};
    for (const Caixa& c:grupo) desenharCaixa(c.x,c.z,c.lado);
    glBindTexture(GL_TEXTURE_2D,0);
}

struct Camera {
    Vec pos{-9.0f,4.1f,20.0f};
    float yaw=-68.0f,pitch=-5.0f;
    double anteriorX=0,anteriorY=0;
    bool primeiro=true;
    Vec direcao() const {
        float a=glm::radians(yaw), b=glm::radians(pitch);
        return Vec(std::cos(a)*std::cos(b),std::sin(b),std::sin(a)*std::cos(b));
    }
    void atualizar(GLFWwindow* w,float dt) {
        if (glfwGetKey(w,GLFW_KEY_R)==GLFW_PRESS) { *this=Camera{}; return; }
        double x,y; glfwGetCursorPos(w,&x,&y);
        if (!primeiro) {
            yaw+=static_cast<float>(x-anteriorX)*0.1f;
            pitch+=static_cast<float>(anteriorY-y)*0.1f;
            pitch=glm::clamp(pitch,-89.0f,89.0f);
        }
        primeiro=false; anteriorX=x; anteriorY=y;
        Vec frente=direcao(), direita=glm::normalize(glm::cross(frente,Vec(0,1,0)));
        Vec desloc(0);
        if(glfwGetKey(w,GLFW_KEY_W)==GLFW_PRESS) desloc+=frente;
        if(glfwGetKey(w,GLFW_KEY_S)==GLFW_PRESS) desloc-=frente;
        if(glfwGetKey(w,GLFW_KEY_D)==GLFW_PRESS) desloc+=direita;
        if(glfwGetKey(w,GLFW_KEY_A)==GLFW_PRESS) desloc-=direita;
        if(glfwGetKey(w,GLFW_KEY_SPACE)==GLFW_PRESS) desloc.y+=1;
        if(glfwGetKey(w,GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS) desloc.y-=1;
        if(glm::length(desloc)>0) pos+=glm::normalize(desloc)*8.0f*dt;
    }
    void aplicar() const {
        Vec alvo=pos+direcao();
        const glm::mat4 vista = glm::lookAt(pos, alvo, Vec(0.0f, 1.0f, 0.0f));
        glMultMatrixf(glm::value_ptr(vista));
    }
};
} // namespace

int main() {
    if (!glfwInit()) return 1;
    // A API de desenho utilizada exige um contexto de compatibilidade.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,6);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_SAMPLES,4);
    GLFWwindow* w=glfwCreateWindow(1280,720,"Exercicio 3 - Casa e texturas | R: restaurar camera",nullptr,nullptr);
    if (!w) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(w);
    glewExperimental=GL_TRUE;
    if (glewInit()!=GLEW_OK) { glfwDestroyWindow(w); glfwTerminate(); return 1; }
    glfwSwapInterval(1);
    glfwSetInputMode(w,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
    const GLuint atlas=carregarTextura("CasaAtlas.jpg",false);
    const GLuint caixa=carregarTextura("CRATE.BMP",true);
    const GLuint grama=carregarTextura("grama.bmp",true);
    const GLuint texturas[]={atlas,caixa,grama};
    if (!atlas || !caixa || !grama) {
        glDeleteTextures(3,texturas); glfwDestroyWindow(w); glfwTerminate(); return 1;
    }
    glEnable(GL_DEPTH_TEST); glEnable(GL_MULTISAMPLE); glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    const GLfloat ambiente[]={0.48f,0.48f,0.48f,1};
    const GLfloat difusa[]={0.85f,0.85f,0.85f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambiente);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,difusa);
    glClearColor(0.045f,0.055f,0.065f,1);
    Camera camera;
    double anterior=glfwGetTime();
    while (!glfwWindowShouldClose(w)) {
        glfwPollEvents();
        if (glfwGetKey(w,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(w,GLFW_TRUE);
        double agora=glfwGetTime();
        float dt=glm::clamp(static_cast<float>(agora-anterior),0.0f,0.1f); anterior=agora;
        camera.atualizar(w,dt);
        int largura,altura; glfwGetFramebufferSize(w,&largura,&altura);
        if (largura<=0 || altura<=0) { glfwWaitEventsTimeout(0.05); continue; }
        glViewport(0,0,largura,altura);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        const glm::mat4 projecao = glm::perspective(glm::radians(48.0f),
            static_cast<float>(largura)/static_cast<float>(altura), 0.1f, 150.0f);
        glMultMatrixf(glm::value_ptr(projecao));
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); camera.aplicar();
        // Posicao da luz em coordenadas do mundo, depois de aplicar a camera.
        const GLfloat luz[]={-8,15,12,1}; glLightfv(GL_LIGHT0,GL_POSITION,luz);
        desenharCena(atlas,caixa,grama);
        glfwSwapBuffers(w);
    }
    glDeleteTextures(3,texturas); glfwDestroyWindow(w); glfwTerminate();
    return 0;
}
