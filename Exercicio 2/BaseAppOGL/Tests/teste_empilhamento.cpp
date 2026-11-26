#include "../Scenes/Scene0/Empilhamento.h"
#include <cassert>
#include <iostream>
int main() {
  for (unsigned seed = 0; seed < 100; ++seed) {
    Empilhamento e(seed);
    e.atualizar(0.5); assert(e.total()==0);
    e.atualizar(0.5); assert(e.total()==1);
    for (int k=2;k<=50;++k) {
      e.atualizar(1.0); assert(e.total()==k);
      for(int i=0;i<5;++i) {
        const auto& p=e.obterPilha(i); assert(p.size()<=10);
        for(const auto& c:p) assert(c.r>=0.25f && c.r<=1 && c.g>=0.25f && c.g<=1 && c.b>=0.25f && c.b<=1);
      }
    }
    for(int i=0;i<5;++i) assert(e.obterPilha(i).size()==10);
    e.atualizar(1.0); assert(e.total()==0 && e.ciclosConcluidos()==1);
    e.atualizar(3.5); assert(e.total()==3);
    e.atualizar(0.5); assert(e.total()==4);
    e.reiniciar(); assert(e.total()==0 && e.ciclosConcluidos()==0);
  }
  std::cout << "OK: 100 sementes, capacidade, cores, intervalo e reinicio.\n";
}
