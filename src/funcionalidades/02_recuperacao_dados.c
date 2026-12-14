#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// func 2
// mostra as conexoes ativas, comecando a leitura depois do cabecalho.
void recuperacao_dados(void)
{
    char nome[100];
    scanf("%99s", nome);
    FILE *arquivo = abrir_arquivo(nome, "rb");
    if (arquivo == NULL)
        return;

    // salta o cabecalho para comecar a leitura no primeiro registro de dados
    fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);
    RegistroConexao registro;
    int encontrados = 0;
    while (ler_conexao(arquivo, &registro))
    {
        // o leitor pula os dados dos removidos e so os ativos sao impressos
        if (registro.removido == '0')
        {
            imprimir_conexao(&registro);
            encontrados++;
        }
    }

    if (encontrados == 0)
        printf("Registro inexistente.\n");
    fclose(arquivo);
}
