#ifndef ENTRADA_GRAFO_H
#define ENTRADA_GRAFO_H

#include "grafo.h"

#define FALHA_GRAFO "Falha na execução da funcionalidade."

/**
 * Lê os dois pares de arquivo e campo. Se consultas for diferente de NULL,
 * lê também a quantidade de consultas. Fecha os arquivos e retorna o grafo
 * ou NULL em caso de erro. O chamador libera o resultado com liberar_grafo().
 */
Grafo *ler_grafo_da_entrada(int *consultas);

/**
 * Lê número, origem e destino. Se parada for diferente de NULL, lê mais um ID.
 * Retorna 1 se todos os valores foram lidos e 0 se a entrada estiver incompleta.
 */
int ler_consulta_grafo(int *origem, int *destino, int *parada);

#endif
