#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// opcao 8 - importa o cadastro de pops do csv para um binario de tamanho variavel
// cria ou substitui a saida e exibe sua soma depois de fechar os arquivos
void create_table(void)
{
    char nome_arq_entrada[100];
    char nome_arq_saida[100];

    scanf("%99s %99s", nome_arq_entrada, nome_arq_saida);

    FILE *arq_csv = fopen(nome_arq_entrada, "r");

    if (arq_csv == NULL)
    {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    char *linha_csv = NULL;
    size_t capacidade = 0;
    // a quinta coluna permite ler tambem o csv que traz uma numeracao extra
    char *campos[5];

    const char *nomes_campos[] = {"idPoPs", "nomePoPs", "nomePais", "siglaPais"};
    // cada posicao guarda a coluna do campo correspondente ou -1 se o titulo faltar
    int colunas[4] = {-1, -1, -1, -1};
    int qtd_colunas = 0;
    int sucesso = ler_linha_csv(arq_csv, &linha_csv, &capacidade) == 1;

    if (sucesso)
    {
        qtd_colunas = separar_campos_csv(linha_csv, campos, 5);
        // os titulos definem a ordem das colunas para todas as linhas de dados
        for (int i = 0; i < qtd_colunas; i++)
        {
            for (int j = 0; j < 4; j++)
            {
                if (strcmp(campos[i], nomes_campos[j]) == 0)
                    colunas[j] = i;
            }
        }
        // confere os quatro campos antes de abrir a saida para nao apagar um arquivo em vao
        for (int i = 0; i < 4; i++)
        {
            if (colunas[i] == -1)
                sucesso = 0;
        }
    }

    if (!sucesso)
    {
        free(linha_csv);
        fclose(arq_csv);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    FILE *arq_binario = fopen(nome_arq_saida, "wb");
    if (arq_binario == NULL)
    {
        free(linha_csv);
        fclose(arq_csv);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    CabecalhoPoPs cabecalho;

    cabecalho.status = '0';
    cabecalho.topoLista = -1;
    cabecalho.proxByteOffset = 0;
    cabecalho.nroRegRem = 0;
    cabecalho.nroPoPs = 0;

    // reserva o cabecalho com status zero e lista de removidos vazia
    escrever_cabecalho(arq_binario, &cabecalho);

    // o primeiro endereco livre e o byte seguinte ao cabecalho de 25 bytes
    cabecalho.proxByteOffset = TAM_CABECALHO;

    int leitura = 0;
    while (sucesso && (leitura = ler_linha_csv(arq_csv, &linha_csv, &capacidade)) == 1)
    {
        // uma linha com outra quantidade de colunas pode invalidar as posicoes mapeadas
        if (separar_campos_csv(linha_csv, campos, 5) != qtd_colunas)
        {
            sucesso = 0;
            break;
        }
        RegistroPoP registro;
        registro.removido = '0';
        registro.encadeamentoLista = -1;

        registro.idPoPs = atoi(campos[colunas[0]]);

        // os nomes apontam para a linha atual e precisam ser gravados antes da proxima leitura
        registro.nomePoPs = campos[colunas[1]];
        registro.nomePais = campos[colunas[2]];
        char *sigla = campos[colunas[3]];
        // a sigla nula usa dois caracteres de preenchimento e o terminador fica so na memoria
        memcpy(registro.siglaPais, sigla[0] == '\0' ? "$$" : sigla, 2);
        registro.siglaPais[2] = '\0';

        // os 21 bytes minimos incluem os controles, o id, a sigla e os dois delimitadores
        // somam-se os bytes dos nomes sem os terminadores usados em memoria
        registro.tamanhoRegistro = TAM_MINIMO_REGISTRO + strlen(registro.nomePoPs) + strlen(registro.nomePais);

        escrever_registro(arq_binario, &registro);

        // o inicio do proximo pop depende do tamanho do bloco que acabou de ser gravado
        cabecalho.proxByteOffset += registro.tamanhoRegistro;
        cabecalho.nroPoPs++;
    }

    if (leitura == -1)
        sucesso = 0;
    fclose(arq_csv);
    // libera apenas a linha, pois os campos nao foram alocados separadamente
    free(linha_csv);

    // so confirma a gravacao do cabecalho se a leitura chegou ao fim sem falhas
    if (sucesso)
    {
        cabecalho.status = '1';
        escrever_cabecalho(arq_binario, &cabecalho);
    }
    fclose(arq_binario);

    if (sucesso)
        BinarioNaTela(nome_arq_saida);
    else
        printf("Falha no processamento do arquivo.\n");
}
