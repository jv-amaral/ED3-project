#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

/**
 * Opção 1. Importa as conexões na ordem do CSV. A primeira linha de dados
 * recebe o RRN 0 e cada linha seguinte ocupa mais uma posição de 18 bytes.
 */
void leitura_e_gravacao(void)
{
    char nome_entrada[100];
    char nome_saida[100];
    scanf("%99s %99s", nome_entrada, nome_saida);

    FILE *csv = fopen(nome_entrada, "r");
    if (csv == NULL)
    {
        printf("Falha no processamento do arquivo.\n");
        return;
    }
    FILE *arquivo = fopen(nome_saida, "wb");
    if (arquivo == NULL)
    {
        fclose(csv);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    // O arquivo fica com status 0 até a leitura completa do CSV.
    CabecalhoConexoes cabecalho = {'0', -1, 0, 0, 0};
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    char *linha = NULL;
    size_t capacidade = 0;
    // Aqui a ordem das colunas é fixa. A primeira linha serve apenas de cabeçalho.
    int sucesso = ler_linha_csv(csv, &linha, &capacidade) == 1;
    int leitura = 0;

    while (sucesso && (leitura = ler_linha_csv(csv, &linha, &capacidade)) == 1)
    {
        char *campos[4];
        if (separar_campos_csv(linha, campos, 4) != 4)
        {
            sucesso = 0;
            break;
        }

        RegistroConexao registro;
        registro.removido = '0';
        registro.encadeamento = -1;
        // Os dois IDs são obrigatórios. Velocidade e unidade admitem valores nulos.
        registro.idPoPs = atoi(campos[0]);
        registro.idPoPsConectado = atoi(campos[1]);
        registro.velocidade = campos[2][0] == '\0' || campos[2][0] == ' ' ? -1 : atoi(campos[2]);
        registro.unidade_medida = campos[3][0] == '\0' || campos[3][0] == ' ' ? '$' : campos[3][0];
        escrever_conexao(arquivo, &registro);
        cabecalho.proxRRN++;
        cabecalho.nroPares++;
    }

    free(linha);
    fclose(csv);
    if (leitura == -1)
        sucesso = 0;
    if (sucesso)
    {
        cabecalho.status = '1';
        escrever_cabecalho_conexoes(arquivo, &cabecalho);
    }
    fclose(arquivo);

    if (sucesso)
        BinarioNaTela(nome_saida);
    else
        printf("Falha no processamento do arquivo.\n");
}
