#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

/**
 * Opção 8. Importa os PoPs em registros de tamanho variável. Os títulos
 * identificam as quatro colunas de dados, mesmo se o CSV tiver numeração extra.
 */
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
    char *campos[5];

    const char *nomes_campos[] = {"idPoPs", "nomePoPs", "nomePais", "siglaPais"};
    // colunas[i] guarda a posição de nomes_campos[i] no CSV.
    int colunas[4] = {-1, -1, -1, -1};
    int qtd_colunas = 0;
    int sucesso = ler_linha_csv(arq_csv, &linha_csv, &capacidade) == 1;

    if (sucesso)
    {
        qtd_colunas = separar_campos_csv(linha_csv, campos, 5);
        for (int i = 0; i < qtd_colunas; i++)
        {
            for (int j = 0; j < 4; j++)
            {
                if (strcmp(campos[i], nomes_campos[j]) == 0)
                    colunas[j] = i;
            }
        }
        // Verifica todos os títulos antes de abrir a saída para escrita.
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

    // Reserva o cabeçalho. O primeiro registro começa logo depois dele.
    escrever_cabecalho(arq_binario, &cabecalho);

    cabecalho.proxByteOffset = TAM_CABECALHO;

    int leitura = 0;
    while (sucesso && (leitura = ler_linha_csv(arq_csv, &linha_csv, &capacidade)) == 1)
    {
        if (separar_campos_csv(linha_csv, campos, 5) != qtd_colunas)
        {
            sucesso = 0;
            break;
        }
        RegistroPoP registro;
        registro.removido = '0';
        registro.encadeamentoLista = -1;

        registro.idPoPs = atoi(campos[colunas[0]]);

        // Os nomes apontam para a própria linha e só valem até a próxima leitura.
        registro.nomePoPs = campos[colunas[1]];
        registro.nomePais = campos[colunas[2]];
        char *sigla = campos[colunas[3]];
        // A sigla ocupa dois bytes em disco, inclusive quando vale "$$".
        memcpy(registro.siglaPais, sigla[0] == '\0' ? "$$" : sigla, 2);
        registro.siglaPais[2] = '\0';

        // O tamanho mínimo já inclui os dois delimitadores dos nomes.
        registro.tamanhoRegistro = TAM_MINIMO_REGISTRO + strlen(registro.nomePoPs) + strlen(registro.nomePais);

        escrever_registro(arq_binario, &registro);

        cabecalho.proxByteOffset += registro.tamanhoRegistro;
        cabecalho.nroPoPs++;
    }

    if (leitura == -1)
        sucesso = 0;
    fclose(arq_csv);
    free(linha_csv);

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
