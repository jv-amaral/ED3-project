#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

/**
 * Opção 4. Lê uma conexão pelo RRN, contando as posições a partir de zero.
 * Uma posição removida continua ocupando espaço, mas não produz uma conexão.
 */
void busca_RRN(void)
{
    char nome[100];
    int rrn;
    scanf("%99s %d", nome, &rrn);
    FILE *arquivo = abrir_arquivo(nome, "rb");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    RegistroConexao registro;
    // proxRRN aponta para a primeira posição depois do último registro.
    if (rrn < 0 || rrn >= cabecalho.proxRRN)
        printf("Registro inexistente.\n");
    else
    {
        fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO, SEEK_SET);
        if (ler_conexao(arquivo, &registro) && registro.removido == '0')
            imprimir_conexao(&registro);
        else
            printf("Registro inexistente.\n");
    }
    fclose(arquivo);
}
