#ifndef INDICE_H
#define INDICE_H

#include <stdio.h>
#include "estruturas.h"

// estado do cadastro e do indice durante um lote de alteracoes
typedef struct
{
    char nome_dados[100];
    char nome_indice[100];
    FILE *dados;
    CabecalhoPoPs cabecalho;
    IndicePoPs *indice;
    int quantidade;
} ArquivoIndexado;

// abre os arquivos e reserva espaco no indice para as insercoes previstas
int iniciar_alteracao_pops(ArquivoIndexado *arquivo, int insercoes);

// salva as alteracoes feitas, fecha os dados e libera o indice
void finalizar_alteracao_pops(ArquivoIndexado *arquivo, int erro);

// le um par por pop ativo e devolve o vetor para o chamador liberar ou null em erro
IndicePoPs *carregar_indice(FILE *arquivo, int *quantidade);

// devolve a posicao do id no vetor ordenado ou -1 se nao encontrar
int buscar_no_indice(IndicePoPs *indice, int quantidade, int id);

// compara entradas por id crescente para o qsort
int comparar_indices(const void *primeiro, const void *segundo);

// retira uma entrada e ajusta a quantidade sem realocar o vetor
void retirar_do_indice(IndicePoPs *indice, int *quantidade, int posicao);

// recria o indice na ordem do vetor e retorna 1 em sucesso
int salvar_indice(char *nome, IndicePoPs *indice, int quantidade);

// insere o par de id e endereco no vetor com espaco ja reservado
void inserir_no_indice(IndicePoPs *indice, int *quantidade, int id, int64_t posicao);

#endif
