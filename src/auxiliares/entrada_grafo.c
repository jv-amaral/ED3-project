#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entrada_grafo.h"
#include "leitura.h"

/**
 * Consome um par de nome de arquivo e campo de junção. Só idPoPs é aceito.
 * Devolve o arquivo aberto ou NULL. A opção que iniciou a consulta cuida da
 * mensagem de falha.
 */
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

// As opções 17 e 18 terminam a entrada após os dois pares de arquivo e campo.
// Nas opções 19 e 20, o número de consultas vem logo em seguida.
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

// O número da consulta faz parte da entrada. A ordem de processamento é a
// de leitura, independentemente da numeração.
int ler_consulta_grafo(int *origem, int *destino, int *parada)
{
    int vez;
    if (scanf("%d %d %d", &vez, origem, destino) != 3)
        return 0;
    return parada == NULL || scanf("%d", parada) == 1;
}
