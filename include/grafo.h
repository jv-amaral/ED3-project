#ifndef GRAFO_H
#define GRAFO_H

#include <stdint.h>
#include <stdio.h>

/** Grafo não direcionado. As consultas recebem IDs de PoPs e preservam o grafo. */
typedef struct Grafo Grafo;

/**
 * Monta o grafo com os PoPs ativos em ordem crescente de ID e as conexões
 * entre eles. Retorna NULL em falha. O chamador fecha os arquivos e, ao
 * terminar as consultas, chama liberar_grafo().
 */
Grafo *carregar_grafo(FILE *pops, FILE *conexoes);

/** Imprime os PoPs com vizinhos, em ordem de ID, com pesos em Mbps ou NULO. */
void imprimir_adjacencias(const Grafo *grafo);

/**
 * Grava em *quantidade o total de ciclos simples, contando cada laço uma vez.
 * Retorna 1 em sucesso ou 0 se faltar memória ou a conta exceder UINT64_MAX.
 */
int contar_ciclos(const Grafo *grafo, uint64_t *quantidade);

/**
 * Grava em *fluxo a capacidade máxima em Mbps. O resultado é -1 para IDs
 * iguais, PoPs ausentes ou falta de caminho com capacidade conhecida.
 * Retorna 1 mesmo nesses casos e 0 se faltar memória ou a soma exceder INT64_MAX.
 */
int calcular_fluxo_maximo(const Grafo *grafo, int id_origem, int id_destino, int64_t *fluxo);

/**
 * Grava em *comprimento a menor soma de pesos em Mbps passando pela parada,
 * ou -1 se faltar um dos PoPs ou um trecho. Retorna 1 em ambos os casos e
 * 0 se faltar memória.
 */
int caminho_minimo_com_parada(const Grafo *grafo, int id_origem, int id_destino,
                              int id_parada, double *comprimento);

/** Libera vértices, nomes e listas de adjacência. Aceita NULL. */
void liberar_grafo(Grafo *grafo);

#endif
