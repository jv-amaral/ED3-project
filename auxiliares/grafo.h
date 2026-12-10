#ifndef GRAFO_H
#define GRAFO_H

#include <stdint.h>
#include <stdio.h>

typedef struct Grafo Grafo;

// le os dois binarios ordenados desde o cabecalho ate o fim dos registros.
// o chamador fecha os arquivos e libera o grafo devolvido. em falha, devolve null.
Grafo *carregar_grafo(FILE *pops, FILE *conexoes);

// imprime as listas de adjacencia na saida padrao, sem modificar o grafo.
void imprimir_adjacencias(const Grafo *grafo);

// grava a contagem em quantidade sem modificar o grafo. devolve 1 em sucesso
// ou 0 se faltar memoria para a busca ou se a contagem exceder uint64_t.
int contar_ciclos(const Grafo *grafo, uint64_t *quantidade);

// libera as listas, os nomes de cada pop, o vetor de vertices e o proprio grafo.
void liberar_grafo(Grafo *grafo);

#endif
