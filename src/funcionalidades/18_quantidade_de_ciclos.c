#include <inttypes.h>
#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

// opcao 18 - conta os ciclos simples em todas as componentes do grafo
// inclui as ligacoes de peso desconhecido e libera o grafo apos a contagem
void quantidade_de_ciclos(void)
{
    Grafo *grafo = ler_grafo_da_entrada(NULL);
    uint64_t quantidade;
    // so exibe o total se a busca terminar sem falta de memoria nem estouro do contador
    if (grafo == NULL || !contar_ciclos(grafo, &quantidade))
        puts(FALHA_GRAFO);
    else
        printf("Quantidade de ciclos: %" PRIu64 "\n", quantidade);
    liberar_grafo(grafo);
}
