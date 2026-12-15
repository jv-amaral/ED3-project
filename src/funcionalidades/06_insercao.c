#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

/**
 * Opção 6. Insere as conexões na ordem de entrada. Enquanto houver RRNs
 * na pilha de removidos, o arquivo pode receber registros sem crescer.
 */
void insercao(void)
{
    char nome[100];
    int quantidade;
    scanf("%99s %d", nome, &quantidade);
    FILE *arquivo = abrir_arquivo(nome, "rb+");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    alterar_status(arquivo, '0');
    for (int i = 0; i < quantidade; i++)
    {
        RegistroConexao registro = ler_conexao_terminal();
        inserir_conexao(arquivo, &cabecalho, &registro);
    }

    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
