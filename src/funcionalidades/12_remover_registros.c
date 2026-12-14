#include <stdio.h>
#include "funcionalidades.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"
#include "indice.h"

// func 12
// remove os pops selecionados e suas chaves, encadeando os espacos livres no topo.
// salva dados e indice e exibe os dois arquivos depois de fecha-los.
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
        // os criterios valem so para esta solicitacao, que pode remover mais de um pop
        CriteriosPoPs criterios = ler_criterios(quantidade_campos);
        RegistroPoP registro;

        if (criterios.buscar_id)
        {
            // com id unico, no maximo um registro pode satisfazer esta solicitacao
            int posicao_indice = buscar_registro_indexado(arquivo.dados, arquivo.indice, arquivo.quantidade, &criterios, &registro);
            if (posicao_indice != -1)
            {
                // guarda o offset antes de retirar a entrada e deslocar o vetor
                int64_t posicao = arquivo.indice[posicao_indice].byteoffset;
                // primeiro libera o espaco nos dados. depois elimina a chave do vetor
                remover_registro(arquivo.dados, &arquivo.cabecalho, &registro, posicao);
                retirar_do_indice(arquivo.indice, &arquivo.quantidade, posicao_indice);
                liberar_registro(&registro);
            }
        }
        else
        {
            // sem id, percorre os registros na ordem fisica e pode remover varios
            int64_t posicao = TAM_CABECALHO;
            fseek(arquivo.dados, posicao, SEEK_SET);

            while (ler_registro(arquivo.dados, &registro))
            {
                // removidos anteriores ja foram pulados pelo leitor e nao devem entrar na lista outra vez
                if (registro.removido == '0' && verificar_criterios(&criterios, &registro))
                {
                    // o auxiliar preenche com lixo, liga ao topo e atualiza os contadores
                    remover_registro(arquivo.dados, &arquivo.cabecalho, &registro, posicao);
                    // busca a chave para retirar a entrada correspondente do indice
                    int posicao_indice = buscar_no_indice(arquivo.indice, arquivo.quantidade, registro.idPoPs);
                    retirar_do_indice(arquivo.indice, &arquivo.quantidade, posicao_indice);
                }

                liberar_registro(&registro);
                // o tamanho inclui a sobra do bloco, mesmo quando foi reaproveitado
                posicao += registro.tamanhoRegistro;
            }
        }
        // nenhuma mensagem e necessaria se nada foi removido. segue para a proxima busca
        liberar_criterios(&criterios);
    }

    finalizar_alteracao_pops(&arquivo, 0);
}
