#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// func 4
// calcula a posicao pelo rrn e mostra a conexao, se ela estiver ativa.
void busca_RRN(void)
{
    char nome[100];
    int rrn;
    scanf("%99s %d", nome, &rrn);
    FILE *arquivo = abrir_arquivo(nome, "rb");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    RegistroConexao registro;
    // o proximo rrn ainda nao possui registro, portanto ele ja fica fora da consulta
    if (rrn < 0 || rrn >= cabecalho.proxRRN)
        printf("Registro inexistente.\n");
    else
    {
        // a posicao soma o cabecalho com a quantidade de registros que vem antes
        fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO, SEEK_SET);
        if (ler_conexao(arquivo, &registro) && registro.removido == '0')
            imprimir_conexao(&registro);
        else
            printf("Registro inexistente.\n");
    }
    fclose(arquivo);
}
