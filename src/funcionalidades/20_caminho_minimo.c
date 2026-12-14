#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

// func 20
// calcula os caminhos minimos com parada obrigatoria e libera o grafo
// ao terminar ou ao interromper as consultas por falha.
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
        if (!ler_consulta_grafo(&origem, &destino, &parada) ||
            !caminho_minimo_com_parada(grafo, origem, destino, parada, &comprimento))
        {
            puts(FALHA_GRAFO);
            break;
        }

        // comprimento negativo indica ausencia de caminho ou pop inexistente no grafo
        if (comprimento < 0.0)
            printf("Comprimento do caminho entre %d e %d parando em %d: -1\n",
                   origem, destino, parada);
        else
            printf("Comprimento do caminho entre %d e %d parando em %d: %.0f Mbps\n",
                   origem, destino, parada, comprimento);
    }

    liberar_grafo(grafo);
}
