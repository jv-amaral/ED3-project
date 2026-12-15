#ifndef LEITURA_H
#define LEITURA_H

#include <stdio.h>
#include "estruturas.h"

/**
 * Lê uma linha sem a quebra final. Na primeira chamada, use *linha = NULL e
 * *capacidade = 0. Reutilize o buffer nas chamadas seguintes e libere-o ao fim.
 * Retorna 1 por linha, 0 no fim do arquivo e -1 se faltar memória.
 */
int ler_linha_csv(FILE *csv, char **linha, size_t *capacidade);

/**
 * Separa os campos na própria linha. Os ponteiros valem até a linha ser
 * alterada ou liberada. Retorna o total de colunas ou -1 se exceder max_campos.
 */
int separar_campos_csv(char *linha, char *campos[], int max_campos);

/**
 * Lê um PoP a partir do cursor. Retorna 1 também ao pular um removido,
 * caso em que só a marca e o tamanho são lidos. Retorna 0 no fim ou em erro.
 * Após uma leitura bem-sucedida, use liberar_registro() para liberar os nomes.
 */
int ler_registro(FILE *arquivo, RegistroPoP *registro);

/**
 * Libera os nomes alocados por ler_registro() ou ler_pop_terminal().
 * Na importação do CSV os nomes pertencem à linha e dispensam esta chamada.
 */
void liberar_registro(RegistroPoP *registro);

/**
 * Lê da entrada padrão um valor com ou sem aspas. NULO sem aspas vira texto
 * vazio. O chamador libera o resultado. Retorna NULL se faltar memória.
 */
char *ler_valor(void);

/**
 * Lê uma unidade ou sigla entre aspas, ou NULO. O vetor de destino deve
 * comportar o texto e o terminador.
 */
void ScanQuoteString(char *str);

/**
 * Avança uma posição de conexão. Retorna 1 para ativos e removidos e 0 no
 * fim ou em erro. Se o registro foi removido, só a marca é válida.
 */
int ler_conexao(FILE *arquivo, RegistroConexao *registro);

/** Lê os dois IDs, a velocidade e a unidade de uma nova conexão. */
RegistroConexao ler_conexao_terminal(void);

/** Lê ID, nome, país e sigla. Use liberar_registro() após a inserção. */
RegistroPoP ler_pop_terminal(void);

#endif
