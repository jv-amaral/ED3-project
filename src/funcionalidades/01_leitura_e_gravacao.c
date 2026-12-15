#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// opcao 1 - cria ou substitui o binario de conexoes a partir do csv
// fecha os arquivos e exibe a soma dos bytes dividida por 100 se a importacao terminar sem erro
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

    // reserva os 17 bytes do cabecalho com a pilha vazia e o arquivo ainda inconsistente
    CabecalhoConexoes cabecalho = {'0', -1, 0, 0, 0};
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    char *linha = NULL;
    size_t capacidade = 0;
    // a ordem das quatro colunas e fixa, por isso basta descartar a linha de titulos
    int sucesso = ler_linha_csv(csv, &linha, &capacidade) == 1;
    int leitura = 0;

    while (sucesso && (leitura = ler_linha_csv(csv, &linha, &capacidade)) == 1)
    {
        char *campos[4];
        // manter as colunas vazias evita deslocar a unidade quando falta a velocidade
        if (separar_campos_csv(linha, campos, 4) != 4)
        {
            sucesso = 0;
            break;
        }

        RegistroConexao registro;
        registro.removido = '0';
        registro.encadeamento = -1;
        // os dois identificadores sao obrigatorios
        registro.idPoPs = atoi(campos[0]);
        registro.idPoPsConectado = atoi(campos[1]);
        // a velocidade nula fica com -1 e a unidade nula fica com o caractere de preenchimento
        registro.velocidade = campos[2][0] == '\0' || campos[2][0] == ' ' ? -1 : atoi(campos[2]);
        registro.unidade_medida = campos[3][0] == '\0' || campos[3][0] == ' ' ? '$' : campos[3][0];
        escrever_conexao(arquivo, &registro);
        // cada linha importada ocupa um rrn, a partir de zero
        cabecalho.proxRRN++;
        cabecalho.nroPares++;
    }

    // todos os campos apontam para a mesma linha reutilizada durante a importacao
    free(linha);
    fclose(csv);
    if (leitura == -1)
        sucesso = 0;
    // uma linha invalida ou uma falha de alocacao deixa o status em zero
    // no sucesso, grava os contadores e o status juntos no inicio do arquivo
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
