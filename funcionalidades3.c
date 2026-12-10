#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "auxiliares/arquivos.h"
#include "auxiliares/grafo.h"
#include "auxiliares/leitura.h"
#include "auxiliares/ordenacao.h"

static const char mensagem_falha[] = "Falha na execução da funcionalidade.";

// func 15: ordena em memoria um binario do trabalho 1 ou 2 e gera um novo arquivo sem removidos.
void ordenar_arquivo(void)
{
    char *nome_entrada = ler_valor();
    int tipo_arquivo = 0;
    char *nome_saida = NULL;
    int qtd_campos = 0;

    if (nome_entrada == NULL || scanf("%d", &tipo_arquivo) != 1 ||
        (nome_saida = ler_valor()) == NULL || scanf("%d", &qtd_campos) != 1)
    {
        free(nome_entrada);
        free(nome_saida);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    CampoOrdenacao *campos = ler_campos_ordenacao(tipo_arquivo, qtd_campos);
    if (campos == NULL)
    {
        free(nome_entrada);
        free(nome_saida);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    // abrir_arquivo ja exibe a mensagem de falha se nao abrir ou se o status nao for 1
    FILE *entrada = abrir_arquivo(nome_entrada, "rb");
    if (entrada == NULL)
    {
        free(campos);
        free(nome_entrada);
        free(nome_saida);
        return;
    }

    int sucesso;
    if (tipo_arquivo == 1)
        sucesso = ordenar_arquivo_conexoes(entrada, nome_saida, campos, qtd_campos);
    else
        sucesso = ordenar_arquivo_pops(entrada, nome_saida, campos, qtd_campos);

    fclose(entrada);
    free(campos);

    if (sucesso)
        BinarioNaTela(nome_saida);
    else
        printf("Falha no processamento do arquivo.\n");

    free(nome_entrada);
    free(nome_saida);
}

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

// consome os dois pares arquivo/campo e fecha os binarios apos a construcao.
// devolve null em falha. o chamador libera o grafo depois da consulta.
static Grafo *ler_grafo_da_entrada(void)
{
    FILE *pops = ler_arquivo_de_juncao();
    if (pops == NULL)
        return NULL;
    FILE *conexoes = ler_arquivo_de_juncao();
    Grafo *grafo = NULL;
    if (conexoes != NULL)
    {
        grafo = carregar_grafo(pops, conexoes);
        fclose(conexoes);
    }
    fclose(pops);
    return grafo;
}

// func 17: carrega o grafo, imprime as adjacencias e libera a memoria da consulta.
void exibir_grafo(void)
{
    Grafo *grafo = ler_grafo_da_entrada();
    if (grafo == NULL)
        puts(mensagem_falha);
    else
        imprimir_adjacencias(grafo);
    liberar_grafo(grafo);
}

// func 18: usa a mesma construcao e imprime apenas o total de ciclos ou a falha.
void quantidade_de_ciclos(void)
{
    Grafo *grafo = ler_grafo_da_entrada();
    uint64_t quantidade;
    if (grafo == NULL || !contar_ciclos(grafo, &quantidade))
        puts(mensagem_falha);
    else
        printf("Quantidade de ciclos: %" PRIu64 "\n", quantidade);
    liberar_grafo(grafo);
}
