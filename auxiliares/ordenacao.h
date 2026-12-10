#ifndef ORDENACAO_H
#define ORDENACAO_H

#include <stdio.h>
#include "../estruturas.h"

typedef enum
{
    CAMPO_ORDENACAO_INVALIDO = -1,
    CAMPO_ORDENACAO_ID_POPS,
    CAMPO_ORDENACAO_ID_POPS_CONECTADO,
    CAMPO_ORDENACAO_VELOCIDADE,
    CAMPO_ORDENACAO_UNIDADE_MEDIDA,
    CAMPO_ORDENACAO_NOME_POPS,
    CAMPO_ORDENACAO_NOME_PAIS,
    CAMPO_ORDENACAO_SIGLA_PAIS
} CampoOrdenacao;

// le os pares ordem/campo da entrada padrao e devolve o vetor na prioridade de ordenacao.
// quem chama libera o vetor devolvido; retorna null se algum parametro for invalido.
CampoOrdenacao *ler_campos_ordenacao(int tipo_arquivo, int qtd_campos);

// carrega as conexoes ativas, ordena com merge sort e grava o novo binario sem removidos.
// devolve 1 em sucesso ou 0 em erro de leitura, memoria ou escrita.
int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const CampoOrdenacao *campos, int qtd_campos);

// carrega os pops ativos, ordena com merge sort e grava o novo binario sem removidos nem sobra.
// devolve 1 em sucesso ou 0 em erro de leitura, memoria ou escrita.
int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const CampoOrdenacao *campos, int qtd_campos);

#endif
