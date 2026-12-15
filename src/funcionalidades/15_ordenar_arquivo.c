#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "ordenacao.h"

/**
 * Permite criar a saída ou sobrescrever outro arquivo. A comparação de
 * dispositivo e inode protege a entrada mesmo se os caminhos forem links
 * para o mesmo arquivo. Falhas de acesso também impedem a gravação.
 */
static int saida_distinta(const char *entrada, const char *saida)
{
    struct stat origem, destino;
    if (stat(entrada, &origem) != 0)
        return 0;
    if (stat(saida, &destino) != 0)
        return errno == ENOENT;
    return origem.st_dev != destino.st_dev || origem.st_ino != destino.st_ino;
}

/**
 * Opção 15. Ordena os registros ativos em uma cópia compactada.
 * O tipo 1 seleciona conexões e o tipo 2 seleciona PoPs. A posição de cada
 * campo na lista de prioridades define em que ordem comparar as chaves.
 */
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
    if (tipo_arquivo == 1)
        sucesso = ordenar_arquivo_conexoes(entrada, nome_saida, campos, qtd_campos);
    else
        sucesso = ordenar_arquivo_pops(entrada, nome_saida, campos, qtd_campos);

    fclose(entrada);
    free(campos);

    if (sucesso)
        BinarioNaTela(nome_saida);
    else
        printf("Falha no processamento do arquivo.\n");
}
