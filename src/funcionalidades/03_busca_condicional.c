#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

/**
 * Opção 3. Busca conexões que atendam a todos os critérios da consulta.
 * Cada consulta é independente e pode retornar várias conexões.
 */
void busca_condicional(void)
{
    char nome[100];
    int quantidade_buscas;
    scanf("%99s %d", nome, &quantidade_buscas);
    FILE *arquivo = abrir_arquivo(nome, "rb");
    if (arquivo == NULL)
        return;

    for (int i = 0; i < quantidade_buscas; i++)
    {
        int quantidade_campos;
        scanf("%d", &quantidade_campos);
        CriteriosConexoes criterios = ler_criterios_conexoes(quantidade_campos);
        RegistroConexao registro;
        int encontrados = 0;
        // A consulta anterior pode ter deixado o cursor no fim do arquivo.
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);

        while (ler_conexao(arquivo, &registro))
        {
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
            {
                imprimir_conexao(&registro);
                encontrados++;
            }
        }
        if (encontrados == 0)
            printf("Registro inexistente.\n");
        printf("\n");
    }
    fclose(arquivo);
}
