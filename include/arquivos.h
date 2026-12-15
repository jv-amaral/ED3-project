#ifndef ARQUIVOS_H
#define ARQUIVOS_H

#include <stdio.h>
#include "estruturas.h"

// abre um binario consistente no inicio ou retorna null em falha
FILE *abrir_arquivo(char *nome, char *modo);

// le o cabecalho dos pops e posiciona no primeiro bloco
CabecalhoPoPs ler_cabecalho(FILE *arquivo);

// grava o cabecalho dos pops com o status recebido
void escrever_cabecalho(FILE *arquivo, CabecalhoPoPs *cabecalho);

// altera somente o primeiro byte e descarrega o buffer de escrita
void alterar_status(FILE *arquivo, char status);

// le o cabecalho de conexoes e posiciona no rrn zero
CabecalhoConexoes ler_cabecalho_conexoes(FILE *arquivo);

// grava os 17 bytes de controle do arquivo de conexoes
void escrever_cabecalho_conexoes(FILE *arquivo, CabecalhoConexoes *cabecalho);

// reabre o arquivo pelo nome para exibir a soma dos bytes dividida por 100
void BinarioNaTela(char *arquivo);

#endif
