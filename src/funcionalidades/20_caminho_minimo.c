#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

// opcao 20 - mostra o menor comprimento entre origem e destino com parada obrigatoria
// carrega o grafo uma vez e o libera mesmo quando a leitura de uma consulta falha
void caminho_minimo(void)
{
    int n;
    Grafo *grafo = ler_grafo_da_entrada(&n);
    if (grafo == NULL)
    {
        puts(FALHA_GRAFO);
        return;
    }

    for (int i = 0; i < n; i++)
    {
        int origem, destino, parada;
        double comprimento;
        // o ultimo id lido e a parada que serve de origem para a busca de dijkstra
        if (!ler_consulta_grafo(&origem, &destino, &parada) ||
            !caminho_minimo_com_parada(grafo, origem, destino, parada, &comprimento))
        {
            puts(FALHA_GRAFO);
            break;
        }

        // um pop ausente ou trecho inacessivel gera -1 sem unidade para esta consulta
        if (comprimento < 0.0)
            printf("Comprimento do caminho entre %d e %d parando em %d: -1\n",
                   origem, destino, parada);
        else
            printf("Comprimento do caminho entre %d e %d parando em %d: %.0f Mbps\n",
                   origem, destino, parada, comprimento);
    }

    liberar_grafo(grafo);
}
