#include <stdio.h>
#include "funcionalidades.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"
#include "indice.h"

// opcao 12 - remove os pops selecionados e retira as chaves do indice
// ao fim do lote, salva as alteracoes e mostra as somas dos dados e do indice
void remover_registros(void)
{
    ArquivoIndexado arquivo;
    int quantidade_remocoes;
    if (scanf("%99s %99s %d", arquivo.nome_dados, arquivo.nome_indice, &quantidade_remocoes) != 3)
    {
        puts("Falha no processamento do arquivo.");
        return;
    }
    // as remocoes so reduzem o numero de chaves, por isso o vetor dispensa espaco extra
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
            // com a chave primaria, no maximo um pop pode atender a esta busca
            int posicao_indice = buscar_registro_indexado(arquivo.dados, arquivo.indice, arquivo.quantidade, &criterios, &registro);
            if (posicao_indice != -1)
            {
                // guarda o endereco antes de deslocar as entradas seguintes do indice
                int64_t posicao = arquivo.indice[posicao_indice].byteoffset;
                remover_registro(arquivo.dados, &arquivo.cabecalho, &registro, posicao);
                retirar_do_indice(arquivo.indice, &arquivo.quantidade, posicao_indice);
                liberar_registro(&registro);
            }
        }
        else
        {
            // sem id, a busca pode atingir varios pops e precisa percorrer o cadastro inteiro
            int64_t posicao = TAM_CABECALHO;
            fseek(arquivo.dados, posicao, SEEK_SET);

            while (ler_registro(arquivo.dados, &registro))
            {
                if (registro.removido == '0' && verificar_criterios(&criterios, &registro))
                {
                    // a remocao deixa o cursor apos o bloco e conserva o id na copia em memoria
                    remover_registro(arquivo.dados, &arquivo.cabecalho, &registro, posicao);
                    int posicao_indice = buscar_no_indice(arquivo.indice, arquivo.quantidade, registro.idPoPs);
                    retirar_do_indice(arquivo.indice, &arquivo.quantidade, posicao_indice);
                }

                liberar_registro(&registro);
                // o tamanho inclui a sobra de um bloco reaproveitado e vale tambem para removidos
                posicao += registro.tamanhoRegistro;
            }
        }
        // uma busca sem resultado tambem pode ter alocado textos nos criterios
        liberar_criterios(&criterios);
    }

    finalizar_alteracao_pops(&arquivo, 0);
}
