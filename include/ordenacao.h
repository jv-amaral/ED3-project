#ifndef ORDENACAO_H
#define ORDENACAO_H

#include <stdio.h>
#include "estruturas.h"

/**
 * Lê pares de prioridade e campo para conexões (tipo 1) ou PoPs (tipo 2).
 * Retorna os códigos dos campos em ordem de prioridade ou NULL em erro.
 * O chamador libera o vetor.
 */
int *ler_campos_ordenacao(int tipo_arquivo, int qtd_campos);

/**
 * Grava as conexões ativas em ordem crescente em outro arquivo, sem posições
 * removidas. Fecha a saída e mantém a entrada aberta. Retorna 1 em sucesso
 * e 0 em caso de erro.
 */
int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const int *campos, int qtd_campos);

/**
 * Grava os PoPs ativos em ordem crescente em outro arquivo, sem espaços
 * removidos nem sobras. Fecha a saída e mantém a entrada aberta. Retorna 1
 * em sucesso e 0 em caso de erro.
 */
int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const int *campos, int qtd_campos);

#endif
