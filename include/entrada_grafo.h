#ifndef ENTRADA_GRAFO_H
#define ENTRADA_GRAFO_H

#include "grafo.h"

#define FALHA_GRAFO "Falha na execução da funcionalidade."

// le os arquivos e, se solicitado, a quantidade de consultas das opcoes 19 e 20.
// devolve null em falha. o chamador deve liberar o grafo.
Grafo *ler_grafo_da_entrada(int *consultas);

// le uma consulta numerada, com parada opcional. devolve zero em falha.
int ler_consulta_grafo(int *origem, int *destino, int *parada);

#endif
