#include <stdio.h>
#include "funcionalidades.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"
#include "indice.h"

/**
 * Opção 12. Retira os PoPs selecionados do índice e encadeia os espaços
 * liberados no cadastro. Cada busca já enxerga as remoções anteriores.
 */
void remover_registros(void)
{
    ArquivoIndexado arquivo;
    int quantidade_remocoes;
    if (scanf("%99s %99s %d", arquivo.nome_dados, arquivo.nome_indice, &quantidade_remocoes) != 3)
    {
        puts("Falha no processamento do arquivo.");
        return;
    }
    if (!iniciar_alteracao_pops(&arquivo, 0))
        return;

    for (int i = 0; i < quantidade_remocoes; i++)
    {
        int quantidade_campos;
        scanf("%d", &quantidade_campos);
        CriteriosPoPs criterios = ler_criterios(quantidade_campos);
        RegistroPoP registro;

        if (criterios.buscar_id)
        {
            int posicao_indice = buscar_registro_indexado(arquivo.dados, arquivo.indice, arquivo.quantidade, &criterios, &registro);
            if (posicao_indice != -1)
            {
                // A remoção da chave desloca as entradas seguintes no vetor.
                int64_t posicao = arquivo.indice[posicao_indice].byteoffset;
                remover_registro(arquivo.dados, &arquivo.cabecalho, &registro, posicao);
                retirar_do_indice(arquivo.indice, &arquivo.quantidade, posicao_indice);
                liberar_registro(&registro);
            }
        }
        else
        {
            // Sem a chave, a mesma busca pode remover vários PoPs.
            int64_t posicao = TAM_CABECALHO;
            fseek(arquivo.dados, posicao, SEEK_SET);

            while (ler_registro(arquivo.dados, &registro))
            {
                if (registro.removido == '0' && verificar_criterios(&criterios, &registro))
                {
                    remover_registro(arquivo.dados, &arquivo.cabecalho, &registro, posicao);
                    int posicao_indice = buscar_no_indice(arquivo.indice, arquivo.quantidade, registro.idPoPs);
                    retirar_do_indice(arquivo.indice, &arquivo.quantidade, posicao_indice);
                }

                liberar_registro(&registro);
                // O tamanho inclui qualquer sobra de uma inserção anterior.
                posicao += registro.tamanhoRegistro;
            }
        }
        liberar_criterios(&criterios);
    }

    finalizar_alteracao_pops(&arquivo, 0);
}
