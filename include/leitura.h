#ifndef LEITURA_H
#define LEITURA_H

#include <stdio.h>
#include "estruturas.h"

// reutiliza a linha do chamador e retorna 1 na leitura, 0 no fim ou -1 se faltar memoria
int ler_linha_csv(FILE *csv, char **linha, size_t *capacidade);

// separa as colunas na propria linha e retorna a quantidade ou -1 se exceder o limite
int separar_campos_csv(char *linha, char *campos[], int max_campos);

// le um pop ou pula um removido e retorna 0 no fim ou em falha
int ler_registro(FILE *arquivo, RegistroPoP *registro);

// libera os nomes de um pop lido do binario ou da entrada padrao
void liberar_registro(RegistroPoP *registro);

// le um valor com ou sem aspas e devolve o texto para o chamador liberar
char *ler_valor(void);

// le uma unidade ou sigla no espaco reservado pelo chamador
void ScanQuoteString(char *str);

// le uma conexao ou pula um rrn removido e retorna 0 no fim ou em falha
int ler_conexao(FILE *arquivo, RegistroConexao *registro);

// le uma conexao da entrada padrao para insercao
RegistroConexao ler_conexao_terminal(void);

// le um pop da entrada padrao e calcula o tamanho necessario em disco
RegistroPoP ler_pop_terminal(void);

#endif
