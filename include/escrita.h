#ifndef ESCRITA_H
#define ESCRITA_H

#include <stdio.h>
#include "estruturas.h"
#include "busca.h"

/**
 * Grava um PoP ativo na posição atual. O tamanho do bloco deve incluir os
 * nomes e os dois delimitadores. O espaço que sobrar recebe '$'.
 */
void escrever_registro(FILE *arquivo, const RegistroPoP *registro);

/** Imprime os quatro campos de dados do PoP e representa ausências com NULO. */
void imprimir_registro(RegistroPoP *registro);

/** Grava os 18 bytes da conexão no cursor atual. */
void escrever_conexao(FILE *arquivo, RegistroConexao *registro);

/** Imprime a conexão com a unidade entre aspas quando preenchida. */
void imprimir_conexao(RegistroConexao *registro);

/**
 * Encadeia o bloco da posição indicada na lista de removidos. Atualiza o
 * cabeçalho em memória e deixa o cursor no registro seguinte. O chamador
 * retira a chave do índice.
 */
void remover_registro(FILE *arquivo, CabecalhoPoPs *cabecalho, RegistroPoP *registro, int64_t posicao);

/** Empilha o RRN, atualiza o cabeçalho em memória e avança ao próximo RRN. */
void remover_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho, RegistroConexao *registro, int rrn);

/** Reutiliza o topo da pilha ou grava no fim. O chamador persiste o cabeçalho. */
void inserir_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho, RegistroConexao *registro);

/** Aplica em memória apenas os campos de valores diferentes de -2. */
void aplicar_atualizacoes_conexao(RegistroConexao *registro, CriteriosConexoes *valores);

/**
 * Insere o PoP por Worst Fit e retorna a posição em bytes para o índice.
 * Atualiza o cabeçalho em memória e ajusta tamanhoRegistro ao bloco ocupado.
 */
int64_t inserir_pop(FILE *arquivo, CabecalhoPoPs *cabecalho, RegistroPoP *registro);

/**
 * Aplica os campos informados e copia os nomes para o registro. Cabe ao
 * chamador recalcular o tamanho necessário antes de decidir onde gravá-lo.
 */
void modifica_registro(RegistroPoP *reg, CriteriosPoPs *NovosValores);

#endif
