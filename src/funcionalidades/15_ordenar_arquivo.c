#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "ordenacao.h"

// compara os caminhos de entrada e saida antes de abrir a saida para escrita
// retorna 1 se o destino nao existe ou e outro arquivo e 0 se for o mesmo ou houver erro
static int saida_distinta(const char *entrada, const char *saida)
{
    struct stat origem, destino;
    if (stat(entrada, &origem) != 0)
        return 0;
    if (stat(saida, &destino) != 0)
        return errno == ENOENT;
    // dois caminhos diferentes podem indicar o mesmo dispositivo e inode por meio de links
    return origem.st_dev != destino.st_dev || origem.st_ino != destino.st_ino;
}

// opcao 15 - gera uma copia ordenada e compactada dos registros ativos
// libera as prioridades e fecha a entrada antes de exibir a soma da saida ou a falha
void ordenar_arquivo(void)
{
    char nome_entrada[100];
    char nome_saida[100];
    int tipo_arquivo;
    int qtd_campos;

    if (scanf("%99s %d %99s %d", nome_entrada, &tipo_arquivo, nome_saida, &qtd_campos) != 4)
    {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    // valida as prioridades e o destino antes de qualquer abertura que possa truncar dados
    int *campos = ler_campos_ordenacao(tipo_arquivo, qtd_campos);
    if (campos == NULL || !saida_distinta(nome_entrada, nome_saida))
    {
        free(campos);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    FILE *entrada = abrir_arquivo(nome_entrada, "rb");
    if (entrada == NULL)
    {
        free(campos);
        return;
    }

    int sucesso;
    // o tipo 1 usa registros fixos de conexoes e o tipo 2 usa os blocos variaveis dos pops
    if (tipo_arquivo == 1)
        sucesso = ordenar_arquivo_conexoes(entrada, nome_saida, campos, qtd_campos);
    else
        sucesso = ordenar_arquivo_pops(entrada, nome_saida, campos, qtd_campos);

    // cada rotina de ordenacao fecha sua saida e deixa a entrada com o chamador
    fclose(entrada);
    free(campos);

    if (sucesso)
        BinarioNaTela(nome_saida);
    else
        printf("Falha no processamento do arquivo.\n");
}
