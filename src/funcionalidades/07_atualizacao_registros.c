#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

/**
 * Opção 7. Lê, para cada atualização, os critérios de busca e os novos valores.
 * Como o tamanho é fixo, a conexão mantém o RRN mesmo que os IDs mudem.
 */
void atualizacao_registros(void)
{
    char nome[100];
    int quantidade_atualizacoes;
    scanf("%99s %d", nome, &quantidade_atualizacoes);
    FILE *arquivo = abrir_arquivo(nome, "rb+");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    alterar_status(arquivo, '0');
    for (int i = 0; i < quantidade_atualizacoes; i++)
    {
        int quantidade_busca;
        int quantidade_campos;
        scanf("%d", &quantidade_busca);
        CriteriosConexoes criterios = ler_criterios_conexoes(quantidade_busca);
        scanf("%d", &quantidade_campos);
        CriteriosConexoes valores = ler_criterios_conexoes(quantidade_campos);

        RegistroConexao registro;
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);
        while (ler_conexao(arquivo, &registro))
        {
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
            {
                aplicar_atualizacoes_conexao(&registro, &valores);
                // A leitura já avançou até o início do próximo registro.
                fseek(arquivo, -TAM_REGISTRO_CONEXAO, SEEK_CUR);
                escrever_conexao(arquivo, &registro);
                // O reposicionamento permite voltar à leitura depois da escrita em rb+.
                fseek(arquivo, 0, SEEK_CUR);
            }
        }
    }

    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
