#ifndef GRAFO_H
#define GRAFO_H

#include <stdint.h>
#include <stdio.h>

// grafo nao direcionado com listas de vizinhos ordenadas por id
typedef struct Grafo Grafo;

// monta o grafo ou retorna null em erro e deixa os arquivos para o chamador fechar
Grafo *carregar_grafo(FILE *pops, FILE *conexoes);

// mostra os pops com vizinhos e os pesos em mbps
void imprimir_adjacencias(const Grafo *grafo);

// grava o numero de ciclos simples e retorna 0 em falha
int contar_ciclos(const Grafo *grafo, uint64_t *quantidade);

// grava o fluxo em mbps ou -1 para um par invalido ou sem caminho conhecido
// retorna 0 em falha de memoria ou de soma
int calcular_fluxo_maximo(const Grafo *grafo, int id_origem, int id_destino, int64_t *fluxo);

// grava o comprimento em mbps ou -1 se faltar um pop ou um trecho
// retorna 0 se faltar memoria
int caminho_minimo_com_parada(const Grafo *grafo, int id_origem, int id_destino,
                              int id_parada, double *comprimento);

// libera os nomes, as listas, o vetor de vertices e o grafo
void liberar_grafo(Grafo *grafo);

#endif
