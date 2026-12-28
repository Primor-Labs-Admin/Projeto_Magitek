// soma os registros e classifica cada byte (ver junta.py)
#include <stdint.h>
void soma(uint16_t* A, uint32_t* Q, const uint16_t* u, const uint32_t* q, int n) { for(int i = 0; i < n; i++) { A[i] |= u[i]; if(!Q[i]) Q[i] = q[i]; } }
// executou onde a desmontagem diz que nao ha comeco de instrucao: a corrida saiu dos trilhos
int sujo(const uint16_t* u, const uint8_t* e, int n) { int c = 0; for(int i = 0; i < n; i++) c += (u[i] & 1) && e[i] != 1 && e[i] != 5; return c; }
// instrucao so conta como provada se executou; ler o byte dela (sobra de DMA, indice que passa da tabela) nao prova
// 1 executado jogando, 2 lido jogando, 3 executado com injecao, 4 lido com injecao, 5 so deduzido (codigo), 6 so deduzido (dado), 7 sem uso
void classe(uint8_t* c, const uint16_t* R, const uint16_t* I, const uint8_t* e, int n) {
  for(int i = 0; i < n; i++) c[i] = R[i] & 3 ? 1 : I[i] & 3 ? 3 : (e[i] == 1 || e[i] == 2) ? 5 : R[i] ? 2 : I[i] ? 4 : !e[i] ? 7 : (e[i] < 3 || e[i] == 5) ? 5 : 6;
}
