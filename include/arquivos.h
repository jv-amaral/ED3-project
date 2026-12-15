#ifndef ARQUIVOS_H
#define ARQUIVOS_H

#include <stdio.h>
#include "estruturas.h"

/**
 * Abre um binário existente para leitura ou atualização e exige status '1'.
 * Em caso de falha, imprime a mensagem de erro e retorna NULL. Em caso de
 * sucesso, o chamador recebe o arquivo no início e deve fechá-lo.
 */
FILE *abrir_arquivo(char *nome, char *modo);

/** Lê o cabeçalho de PoPs desde o início e deixa o cursor no primeiro registro. */
CabecalhoPoPs ler_cabecalho(FILE *arquivo);

/** Grava o cabeçalho de PoPs, inclusive o status que o chamador definiu. */
void escrever_cabecalho(FILE *arquivo, CabecalhoPoPs *cabecalho);

/** Altera só o primeiro byte e descarrega o buffer. O cursor fica após o status. */
void alterar_status(FILE *arquivo, char status);

/** Lê o cabeçalho de conexões desde o início e posiciona o cursor no RRN 0. */
CabecalhoConexoes ler_cabecalho_conexoes(FILE *arquivo);

/** Grava o cabeçalho de conexões e posiciona o cursor no RRN 0. */
void escrever_cabecalho_conexoes(FILE *arquivo, CabecalhoConexoes *cabecalho);

/**
 * Reabre o binário pelo nome e imprime a soma dos bytes dividida por 100.
 * Feche o arquivo de escrita antes de chamar esta função.
 */
void BinarioNaTela(char *arquivo);

#endif
