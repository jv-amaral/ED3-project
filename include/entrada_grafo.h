#ifndef ENTRADA_GRAFO_H
#define ENTRADA_GRAFO_H

#include "grafo.h"

#define FALHA_GRAFO "Falha na execução da funcionalidade."

// carrega o grafo e le a quantidade de consultas se o ponteiro nao for nulo
Grafo *ler_grafo_da_entrada(int *consultas);

// le uma consulta numerada com parada opcional e retorna 0 em falha
int ler_consulta_grafo(int *origem, int *destino, int *parada);

#endif
