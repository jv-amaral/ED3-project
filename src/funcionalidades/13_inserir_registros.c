#include <stdio.h>
#include "funcionalidades.h"
#include "leitura.h"
#include "escrita.h"
#include "indice.h"

/**
 * Opção 13. Insere PoPs por Worst Fit e registra no índice o endereço
 * escolhido para cada um. Uma chave inválida interrompe as inserções restantes.
 */
void inserir_registros(void)
{
    ArquivoIndexado arquivo;
    int quantidade_insercoes;
    if (scanf("%99s %99s %d", arquivo.nome_dados, arquivo.nome_indice, &quantidade_insercoes) != 3)
    {
        puts("Falha no processamento do arquivo.");
        return;
    }
    if (!iniciar_alteracao_pops(&arquivo, quantidade_insercoes))
        return;

    int erro_insercao = 0;
    for (int i = 0; i < quantidade_insercoes; i++)
    {
        RegistroPoP registro = ler_pop_terminal();
        // O índice em memória já contém os IDs inseridos neste lote.
        if (registro.idPoPs == -1 ||
            buscar_no_indice(arquivo.indice, arquivo.quantidade, registro.idPoPs) != -1)
        {
            liberar_registro(&registro);
            erro_insercao = 1;
            break;
        }
        int64_t posicao = inserir_pop(arquivo.dados, &arquivo.cabecalho, &registro);
        inserir_no_indice(arquivo.indice, &arquivo.quantidade, registro.idPoPs, posicao);
        liberar_registro(&registro);
    }

    finalizar_alteracao_pops(&arquivo, erro_insercao);
}
