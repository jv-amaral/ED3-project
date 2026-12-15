#ifndef ESCRITA_H
#define ESCRITA_H

#include <stdio.h>
#include "estruturas.h"
#include "busca.h"

// grava um pop no bloco atual e completa a sobra com $
void escrever_registro(FILE *arquivo, const RegistroPoP *registro);

// mostra os campos de dados de um pop ativo
void imprimir_registro(RegistroPoP *registro);

// grava uma conexao na posicao atual
void escrever_conexao(FILE *arquivo, RegistroConexao *registro);

// mostra os campos de uma conexao ativa
void imprimir_conexao(RegistroConexao *registro);

// encadeia o bloco do pop na lista livre e atualiza o cabecalho em memoria
void remover_registro(FILE *arquivo, CabecalhoPoPs *cabecalho, RegistroPoP *registro, int64_t posicao);

// empilha o rrn removido e atualiza o cabecalho em memoria
void remover_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho, RegistroConexao *registro, int rrn);

// usa o rrn livre mais recente ou anexa a conexao ao fim
void inserir_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho, RegistroConexao *registro);

// substitui na conexao apenas os campos informados
void aplicar_atualizacoes_conexao(RegistroConexao *registro, CriteriosConexoes *valores);

// insere o pop por worst fit e devolve seu endereco em bytes
int64_t inserir_pop(FILE *arquivo, CabecalhoPoPs *cabecalho, RegistroPoP *registro);

// atualiza a copia do pop em memoria e preserva os campos omitidos
void modifica_registro(RegistroPoP *reg, CriteriosPoPs *NovosValores);

#endif
