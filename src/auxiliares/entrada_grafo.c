#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entrada_grafo.h"
#include "leitura.h"

// le o nome do binario e o campo de juncao e aceita somente o identificador do pop
// libera o nome e devolve o arquivo aberto no inicio ou null em falha
// o chamador fecha o arquivo e a funcionalidade informa o erro
static FILE *ler_arquivo_de_juncao(void)
{
    char *nome = ler_valor();
    char campo[32];
    FILE *arquivo = NULL;
    // a abertura direta permite usar a mensagem de falha especifica das operacoes de grafo
    if (nome != NULL && scanf("%31s", campo) == 1 && strcmp(campo, "idPoPs") == 0)
        arquivo = fopen(nome, "rb");
    free(nome);
    return arquivo;
}

// le o cadastro e as conexoes e, se consultas nao for nulo, le tambem o tamanho do lote
// fecha os dois arquivos e retorna o grafo para o chamador liberar ou null em caso de erro
Grafo *ler_grafo_da_entrada(int *consultas)
{
    FILE *pops = ler_arquivo_de_juncao();
    if (pops == NULL)
        return NULL;
    FILE *conexoes = ler_arquivo_de_juncao();
    Grafo *grafo = NULL;
    if (conexoes != NULL)
    {
        // as opcoes 17 e 18 terminam a entrada nos nomes dos campos
        // nas opcoes 19 e 20 a quantidade pode ser zero, mas nao negativa
        if (consultas == NULL || (scanf("%d", consultas) == 1 && *consultas >= 0))
            grafo = carregar_grafo(pops, conexoes);
        // os nomes e as listas do grafo ja estao em memoria e independem dos binarios
        fclose(conexoes);
    }
    fclose(pops);
    return grafo;
}

// le o numero da consulta, preenche origem e destino e le a parada se for solicitada
// retorna 1 se obteve todos os valores esperados e 0 se faltar algum inteiro
int ler_consulta_grafo(int *origem, int *destino, int *parada)
{
    // o numero identifica a consulta na entrada, mas as respostas seguem a ordem de leitura
    int vez;
    if (scanf("%d %d %d", &vez, origem, destino) != 3)
        return 0;
    return parada == NULL || scanf("%d", parada) == 1;
}
