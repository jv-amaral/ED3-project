#include <stdio.h>
#include "funcionalidades.h"
#include "leitura.h"
#include "escrita.h"
#include "indice.h"

// opcao 13 - insere os pops por worst fit e inclui as novas chaves no indice
// uma chave invalida interrompe o lote, mas as insercoes anteriores sao mantidas
void inserir_registros(void)
{
    ArquivoIndexado arquivo;
    int quantidade_insercoes;
    if (scanf("%99s %99s %d", arquivo.nome_dados, arquivo.nome_indice, &quantidade_insercoes) != 3)
    {
        puts("Falha no processamento do arquivo.");
        return;
    }
    // reserva todas as novas entradas ao carregar o indice para evitar realocacoes
    if (!iniciar_alteracao_pops(&arquivo, quantidade_insercoes))
        return;

    int erro_insercao = 0;
    for (int i = 0; i < quantidade_insercoes; i++)
    {
        RegistroPoP registro = ler_pop_terminal();
        // a busca tambem detecta ids repetidos entre as insercoes deste lote
        if (registro.idPoPs == -1 ||
            buscar_no_indice(arquivo.indice, arquivo.quantidade, registro.idPoPs) != -1)
        {
            liberar_registro(&registro);
            erro_insercao = 1;
            break;
        }
        // a posicao escolhida pode ser a de um removido ou o fim do arquivo
        // o indice precisa do endereco efetivo devolvido pela insercao
        int64_t posicao = inserir_pop(arquivo.dados, &arquivo.cabecalho, &registro);
        inserir_no_indice(arquivo.indice, &arquivo.quantidade, registro.idPoPs, posicao);
        // o indice guarda apenas o id e o endereco, entao os nomes ja podem ser liberados
        liberar_registro(&registro);
    }

    // a finalizacao salva o que foi inserido e libera o vetor mesmo em caso de erro
    finalizar_alteracao_pops(&arquivo, erro_insercao);
}
