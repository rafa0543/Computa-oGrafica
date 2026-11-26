#pragma once
#include <array>
#include <vector>
#include <random>
#include <cstddef>

// Modelo da simulacao: independente de OpenGL e da interface.
class Empilhamento {
public:
    static constexpr int NUM_PILHAS = 5;
    static constexpr int LIMITE = 10;
    static constexpr int CAPACIDADE = NUM_PILHAS * LIMITE;
    struct Cor { float r, g, b; };
    using Pilha = std::vector<Cor>;

    explicit Empilhamento(unsigned seed = std::random_device{}()) : sorteador(seed) {
        for (auto& pilha : pilhas) pilha.reserve(LIMITE);
    }
    void atualizar(double segundos) {
        if (segundos <= 0.0) return;
        acumulado += segundos;
        while (acumulado >= 1.0) {
            acumulado -= 1.0;
            executarPasso();
        }
    }
    void reiniciar() {
        limparPilhas();
        acumulado = 0.0;
        ciclos = 0;
    }
    const Pilha& obterPilha(int indice) const { return pilhas.at(indice); }
    int total() const {
        int soma = 0;
        for (const auto& pilha : pilhas) soma += static_cast<int>(pilha.size());
        return soma;
    }
    unsigned ciclosConcluidos() const { return ciclos; }
    double tempoAteProximoPasso() const { return 1.0 - acumulado; }

private:
    std::array<Pilha, NUM_PILHAS> pilhas;
    std::mt19937 sorteador;
    std::uniform_real_distribution<float> canal{0.25f, 1.0f};
    double acumulado = 0.0;
    unsigned ciclos = 0;

    void limparPilhas() { for (auto& pilha : pilhas) pilha.clear(); }
    void executarPasso() {
        // Mostra o recipiente completo durante um segundo antes de limpar.
        if (total() == CAPACIDADE) {
            limparPilhas();
            ++ciclos;
            return;
        }
        std::array<int, NUM_PILHAS> disponiveis{};
        int quantidade = 0;
        for (int i = 0; i < NUM_PILHAS; ++i) {
            if (pilhas[i].size() < static_cast<std::size_t>(LIMITE))
                disponiveis[quantidade++] = i;
        }
        // Sorteia diretamente entre as pilhas com espaco, sem tentativas repetidas.
        std::uniform_int_distribution<int> escolher(0, quantidade - 1);
        auto& destino = pilhas[disponiveis[escolher(sorteador)]];
        destino.push_back({canal(sorteador), canal(sorteador), canal(sorteador)});
    }
};
