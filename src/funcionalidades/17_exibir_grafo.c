#include <stdio.h>
#include "funcionalidades.h"
#include "entrada_grafo.h"
#include "grafo.h"

// func 17
// carrega o grafo, imprime as adjacencias e libera a memoria da consulta.
void exibir_grafo(void)
{
    Grafo *grafo = ler_grafo_da_entrada(NULL);
    if (grafo == NULL)
        puts(FALHA_GRAFO);
    else
        imprimir_adjacencias(grafo);
    liberar_grafo(grafo);
}
