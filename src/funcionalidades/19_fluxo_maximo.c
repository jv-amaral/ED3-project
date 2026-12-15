#include <inttypes.h>
#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

// opcao 19 - le os pares de origem e destino e mostra o fluxo maximo de cada par
// libera o grafo ao fim do lote ou se uma consulta falhar
void fluxo_maximo(void)
{
    int n;
    Grafo *grafo = ler_grafo_da_entrada(&n);
    if (grafo == NULL)
    {
        puts(FALHA_GRAFO);
        return;
    }

    // o grafo e compartilhado, mas a rede residual e reconstruida a cada consulta
    for (int i = 0; i < n; i++)
    {
        int origem, destino;
        int64_t fluxo;
        // o ponteiro nulo indica que a entrada termina no destino, sem parada
        if (!ler_consulta_grafo(&origem, &destino, NULL) ||
            !calcular_fluxo_maximo(grafo, origem, destino, &fluxo))
        {
            puts(FALHA_GRAFO);
            break;
        }

        printf("Fluxo máximo entre %d e %d: ", origem, destino);
        // o resultado -1 sai sem unidade e nao interrompe as demais consultas
        // um fluxo zero e valido quando existe caminho de capacidade conhecida
        if (fluxo < 0)
            puts("-1");
        else
            printf("%" PRId64 " Mbps\n", fluxo);
    }

    liberar_grafo(grafo);
}
