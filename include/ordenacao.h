#ifndef ORDENACAO_H
#define ORDENACAO_H

#include <stdio.h>
#include "estruturas.h"

// le as prioridades e devolve o vetor de campos para o chamador liberar ou null em erro
int *ler_campos_ordenacao(int tipo_arquivo, int qtd_campos);

// ordena as conexoes ativas em outro arquivo e retorna 1 em sucesso
int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const int *campos, int qtd_campos);

// ordena e compacta os pops ativos em outro arquivo e retorna 1 em sucesso
int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const int *campos, int qtd_campos);

#endif
