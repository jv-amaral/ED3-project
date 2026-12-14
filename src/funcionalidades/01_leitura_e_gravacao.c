#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// func 1
// cria o binario de conexoes com as linhas do csv.
// o cabecalho acompanha a quantidade de registros importados.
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

    // a criacao comeca sem removidos. o primeiro rrn disponivel e zero
    CabecalhoConexoes cabecalho = {'0', -1, 0, 0, 0};
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    char *linha = NULL;
    size_t capacidade = 0;
    // le os titulos antes do laco, pois somente as linhas seguintes viram registros
    int sucesso = ler_linha_csv(csv, &linha, &capacidade) == 1;
    int leitura = 0;

    // descarta os titulos e importa as linhas de dados, preservando campos vazios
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
        // os dois identificadores sao obrigatorios. velocidade e unidade podem ser nulos
        registro.idPoPs = atoi(campos[0]);
        registro.idPoPsConectado = atoi(campos[1]);
        registro.velocidade = campos[2][0] == '\0' || campos[2][0] == ' ' ? -1 : atoi(campos[2]);
        registro.unidade_medida = campos[3][0] == '\0' || campos[3][0] == ' ' ? '$' : campos[3][0];
        escrever_conexao(arquivo, &registro);
        // cada linha importada ocupa mais um registro de tamanho fixo
        cabecalho.proxRRN++;
        cabecalho.nroPares++;
    }

    free(linha);
    fclose(csv);
    if (leitura == -1)
        sucesso = 0;
    // o cabecalho final ja e escrito com o status consistente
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
