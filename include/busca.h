#ifndef BUSCA_H
#define BUSCA_H

#include <stdio.h>
#include "estruturas.h"

/**
 * Seleção ou atualização de PoPs. buscar_id indica se o ID foi informado.
 * Nos textos, NULL omite o campo e uma string vazia representa o valor NULO.
 */
typedef struct
{
    int buscar_id;
    int idPoPs;
    char *nomePoPs;
    char *nomePais;
    char *siglaPais;
} CriteriosPoPs;

/** Lê os pares de campo e valor. Libere os textos com liberar_criterios(). */
CriteriosPoPs ler_criterios(int quantidade);

/** Retorna 1 se todos os critérios coincidirem. Verifique antes se o PoP está ativo. */
int verificar_criterios(CriteriosPoPs *criterios, RegistroPoP *registro);

/**
 * Busca idPoPs no índice e testa os demais critérios no registro ativo.
 * Retorna a posição no vetor de índice ou -1 se a busca falhar. Em caso de
 * sucesso, libere os nomes com liberar_registro() após consultar o PoP.
 */
int buscar_registro_indexado(FILE *arquivo, IndicePoPs *indice, int quantidade, CriteriosPoPs *criterios, RegistroPoP *registro);

/** Libera apenas os textos alocados por ler_criterios(). */
void liberar_criterios(CriteriosPoPs *criterios);

/**
 * Seleção ou atualização de conexões. O valor -2 omite o campo. Um inteiro
 * nulo vale -1 e uma unidade nula vale '$'.
 */
typedef struct
{
    int idPoPs;
    int idPoPsConectado;
    int velocidade;
    int unidadeMedida;
} CriteriosConexoes;

/** Lê os pares de campo e valor da entrada padrão para uma conexão. */
CriteriosConexoes ler_criterios_conexoes(int quantidade);

/** Retorna 1 se a conexão satisfizer todos os critérios e 0 caso contrário. */
int verificar_conexao(CriteriosConexoes *criterios, RegistroConexao *registro);

#endif
