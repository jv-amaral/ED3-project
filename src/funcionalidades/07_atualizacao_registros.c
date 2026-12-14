#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

// func 7
// atualiza os campos pedidos nas conexoes que atendem a busca.
// a escrita e feita sobre o registro, que continua ocupando 18 bytes.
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
        // os novos valores usam o mesmo formato campo e valor dos criterios de busca
        CriteriosConexoes valores = ler_criterios_conexoes(quantidade_campos);

        RegistroConexao registro;
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);
        while (ler_conexao(arquivo, &registro))
        {
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
            {
                // altera apenas a copia em memoria antes de voltar para gravar no arquivo
                aplicar_atualizacoes_conexao(&registro, &valores);
                // a leitura terminou no proximo registro. recua os 18 bytes do registro atual
                fseek(arquivo, -TAM_REGISTRO_CONEXAO, SEEK_CUR);
                escrever_conexao(arquivo, &registro);
                // sincroniza a troca de escrita para leitura no mesmo arquivo
                fseek(arquivo, 0, SEEK_CUR);
            }
        }
    }

    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
