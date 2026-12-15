#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// opcao 4 - acessa uma conexao pelo rrn sem percorrer os registros anteriores
// um rrn removido ou fora do arquivo produz a mensagem de registro inexistente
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
    // o proximo rrn do cabecalho e a primeira posicao ainda nao gravada
    if (rrn < 0 || rrn >= cabecalho.proxRRN)
        printf("Registro inexistente.\n");
    else
    {
        // soma os 17 bytes do cabecalho aos 18 bytes de cada posicao anterior
        // a conversao para long ocorre antes da multiplicacao para ampliar o alcance do calculo
        fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO, SEEK_SET);
        if (ler_conexao(arquivo, &registro) && registro.removido == '0')
            imprimir_conexao(&registro);
        else
            printf("Registro inexistente.\n");
    }
    fclose(arquivo);
}
