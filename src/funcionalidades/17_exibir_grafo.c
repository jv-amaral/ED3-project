#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

// opcao 17 - monta o grafo dos dois binarios e imprime os vizinhos em ordem de id
// os pops isolados ficam no grafo, mas nao geram linhas na saida
void exibir_grafo(void)
{
    // a exibicao usa a rede inteira e dispensa a leitura de uma quantidade de consultas
    Grafo *grafo = ler_grafo_da_entrada(NULL);
    if (grafo == NULL)
        puts(FALHA_GRAFO);
    else
        imprimir_adjacencias(grafo);
    // a liberacao aceita o ponteiro nulo devolvido em caso de falha
    liberar_grafo(grafo);
}
