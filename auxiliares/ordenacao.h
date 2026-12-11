#ifndef ORDENACAO_H
#define ORDENACAO_H

#include <stdio.h>
#include "../estruturas.h"

// le os pares ordem/campo da entrada e devolve o vetor com os indices dos campos.
// quem chama libera o vetor; devolve null se algum parametro for invalido.
int *ler_campos_ordenacao(int tipo_arquivo, int qtd_campos);

// carrega as conexoes ativas, ordena com merge sort e grava o novo binario sem removidos.
// devolve 1 em sucesso ou 0 em falha de leitura, memoria ou escrita.
int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const int *campos, int qtd_campos);

// carrega os pops ativos, ordena com merge sort e grava o novo binario sem removidos.
// devolve 1 em sucesso ou 0 em falha de leitura, memoria ou escrita.
int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const int *campos, int qtd_campos);

#endif
