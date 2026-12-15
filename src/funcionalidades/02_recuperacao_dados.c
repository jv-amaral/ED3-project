#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

/**
 * Opção 2. Lista as conexões ativas em ordem de RRN.
 * Um arquivo só com registros removidos produz a mesma saída de um arquivo vazio.
 */
void recuperacao_dados(void)
{
    char nome[100];
    scanf("%99s", nome);
    FILE *arquivo = abrir_arquivo(nome, "rb");
    if (arquivo == NULL)
        return;

    fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);
    RegistroConexao registro;
    int encontrados = 0;
    while (ler_conexao(arquivo, &registro))
    {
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
