#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

/**
 * Opção 17. Exibe uma linha por PoP com vizinhos, em ordem de ID.
 * A lista inclui os dois sentidos de cada ligação e mostra os pesos em Mbps.
 */
void exibir_grafo(void)
{
    Grafo *grafo = ler_grafo_da_entrada(NULL);
    if (grafo == NULL)
        puts(FALHA_GRAFO);
    else
        imprimir_adjacencias(grafo);
    liberar_grafo(grafo);
}
