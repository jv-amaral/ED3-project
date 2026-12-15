#include <inttypes.h>
#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

/**
 * Opção 18. Conta os ciclos simples de todas as componentes da rede.
 * A contagem depende das ligações, inclusive das que têm velocidade desconhecida.
 */
void quantidade_de_ciclos(void)
{
    Grafo *grafo = ler_grafo_da_entrada(NULL);
    uint64_t quantidade;
    if (grafo == NULL || !contar_ciclos(grafo, &quantidade))
        puts(FALHA_GRAFO);
    else
        printf("Quantidade de ciclos: %" PRIu64 "\n", quantidade);
    liberar_grafo(grafo);
}
