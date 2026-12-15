#ifndef BUSCA_H
#define BUSCA_H

#include <stdio.h>
#include "estruturas.h"

// um ponteiro nulo omite o campo e um texto vazio indica o valor nulo
typedef struct
{
    int buscar_id;
    int idPoPs;
    char *nomePoPs;
    char *nomePais;
    char *siglaPais;
} CriteriosPoPs;

// le os criterios de selecao ou os novos valores para um pop
CriteriosPoPs ler_criterios(int quantidade);

// retorna 1 se todos os criterios coincidirem com o pop ativo
int verificar_criterios(CriteriosPoPs *criterios, RegistroPoP *registro);

// le o pop pelo id e retorna a posicao no indice ou -1 se a busca falhar
int buscar_registro_indexado(FILE *arquivo, IndicePoPs *indice, int quantidade, CriteriosPoPs *criterios, RegistroPoP *registro);

// libera os textos da consulta
void liberar_criterios(CriteriosPoPs *criterios);

// nas conexoes, -2 omite o campo, -1 indica inteiro nulo e $ indica unidade nula
typedef struct
{
    int idPoPs;
    int idPoPsConectado;
    int velocidade;
    int unidadeMedida;
} CriteriosConexoes;

// le os pares de campo e valor de uma conexao
CriteriosConexoes ler_criterios_conexoes(int quantidade);

// retorna 1 se a conexao atender a todos os criterios
int verificar_conexao(CriteriosConexoes *criterios, RegistroConexao *registro);

#endif
