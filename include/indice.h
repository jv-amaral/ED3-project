#ifndef INDICE_H
#define INDICE_H

#include <stdio.h>
#include "estruturas.h"

/**
 * Dados de um lote das opções 12 a 14. O campo quantidade conta as entradas
 * em uso no índice, uma por PoP ativo.
 */
typedef struct
{
    char nome_dados[100];
    char nome_indice[100];
    FILE *dados;
    CabecalhoPoPs cabecalho;
    IndicePoPs *indice;
    int quantidade;
} ArquivoIndexado;

/**
 * Preencha nome_dados e nome_indice antes da chamada. A função abre os dois
 * arquivos, reserva espaço para as novas chaves e marca os binários com '0'.
 * Se retornar 1, conclua o lote com finalizar_alteracao_pops(). Se retornar 0,
 * os arquivos já estão fechados.
 */
int iniciar_alteracao_pops(ArquivoIndexado *arquivo, int insercoes);

/**
 * Salva o índice e o cabeçalho, fecha os dados e libera o vetor. Se erro for
 * diferente de zero, informa a falha e mantém as mudanças já efetuadas.
 */
void finalizar_alteracao_pops(ArquivoIndexado *arquivo, int erro);

/**
 * Lê exatamente *quantidade pares, conforme nroPoPs no cabeçalho dos dados.
 * O chamador libera o vetor mesmo se vazio. Retorna NULL em caso de erro.
 */
IndicePoPs *carregar_indice(FILE *arquivo, int *quantidade);

/** Busca binária por ID. Retorna a posição no vetor ordenado ou -1 se ausente. */
int buscar_no_indice(IndicePoPs *indice, int quantidade, int id);

/** Compara duas entradas por ID crescente para qsort(). */
int comparar_indices(const void *primeiro, const void *segundo);

/** Remove a entrada da posição indicada e ajusta *quantidade. Ignora -1. */
void retirar_do_indice(IndicePoPs *indice, int *quantidade, int posicao);

/** Recria o índice na ordem do vetor. Retorna 1 se gravar e fechar sem erro. */
int salvar_indice(char *nome, IndicePoPs *indice, int quantidade);

/**
 * Insere o par (id, posicao) em ordem e incrementa *quantidade. O chamador
 * deve garantir que a chave seja única e que haja espaço no vetor.
 */
void inserir_no_indice(IndicePoPs *indice, int *quantidade, int id, int64_t posicao);

#endif
