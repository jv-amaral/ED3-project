#include <inttypes.h>
#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

/**
 * Opção 19. Calcula o fluxo máximo em Mbps para cada par de PoPs.
 * As consultas usam o mesmo grafo, mas cada uma começa com a capacidade
 * original de todas as ligações de velocidade conhecida.
 */
void fluxo_maximo(void)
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
        int origem, destino;
        int64_t fluxo;
        if (!ler_consulta_grafo(&origem, &destino, NULL) ||
            !calcular_fluxo_maximo(grafo, origem, destino, &fluxo))
        {
            puts(FALHA_GRAFO);
            break;
        }

        printf("Fluxo máximo entre %d e %d: ", origem, destino);
        if (fluxo < 0)
            puts("-1");
        else
            printf("%" PRId64 " Mbps\n", fluxo);
    }

    liberar_grafo(grafo);
}
