#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entrada_grafo.h"
#include "leitura.h"

// le o nome e o campo de juncao. devolve o binario no inicio ou null em falha.
// quem chama fecha o arquivo e decide a mensagem da funcionalidade.
static FILE *ler_arquivo_de_juncao(void)
{
    char *nome = ler_valor();
    char campo[32];
    FILE *arquivo = NULL;
    if (nome != NULL && scanf("%31s", campo) == 1 && strcmp(campo, "idPoPs") == 0)
        arquivo = fopen(nome, "rb");
    free(nome);
    return arquivo;
}

// le os pares arquivo/campo e, nas opcoes 19 e 20, a quantidade de consultas.
// fecha os binarios e devolve o grafo para o chamador liberar ou null em falha.
Grafo *ler_grafo_da_entrada(int *consultas)
{
    FILE *pops = ler_arquivo_de_juncao();
    if (pops == NULL)
        return NULL;
    FILE *conexoes = ler_arquivo_de_juncao();
    Grafo *grafo = NULL;
    if (conexoes != NULL)
    {
        if (consultas == NULL || (scanf("%d", consultas) == 1 && *consultas >= 0))
            grafo = carregar_grafo(pops, conexoes);
        fclose(conexoes);
    }
    fclose(pops);
    return grafo;
}

// consome o numero da consulta e os ids na ordem de entrada. a opcao 20
// pede tambem a parada. devolve 1 se todos os campos foram lidos ou 0 em falha.
int ler_consulta_grafo(int *origem, int *destino, int *parada)
{
    int vez;
    if (scanf("%d %d %d", &vez, origem, destino) != 3)
        return 0;
    return parada == NULL || scanf("%d", parada) == 1;
}
