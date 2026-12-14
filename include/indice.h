#ifndef INDICE_H
#define INDICE_H

#include <stdio.h>
#include "estruturas.h"

// estado em memoria de uma alteracao dos pops e do respectivo indice.
typedef struct
{
    char nome_dados[100];
    char nome_indice[100];
    FILE *dados;
    CabecalhoPoPs cabecalho;
    IndicePoPs *indice;
    int quantidade;
} ArquivoIndexado;

int iniciar_alteracao_pops(ArquivoIndexado *arquivo, int insercoes);
void finalizar_alteracao_pops(ArquivoIndexado *arquivo, int erro);

// quantidade deve apontar para o numero de pops ativos do cabecalho de dados.
// o chamador libera o vetor devolvido. em falha, devolve null.
IndicePoPs *carregar_indice(FILE *arquivo, int *quantidade);
int buscar_no_indice(IndicePoPs *indice, int quantidade, int id);
int comparar_indices(const void *primeiro, const void *segundo);
void retirar_do_indice(IndicePoPs *indice, int *quantidade, int posicao);
int salvar_indice(char *nome, IndicePoPs *indice, int quantidade);
void inserir_no_indice(IndicePoPs *indice, int *quantidade, int id, int64_t posicao);

#endif
