#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"
#include "indice.h"

/**
 * Opção 11. Procura o PoP no índice quando a consulta contém idPoPs.
 * Sem essa chave, examina todos os registros ativos do cadastro.
 */
void busca(void)
{
    char arquivo_binario[50];
    char arquivo_index[50];

    scanf("%49s", arquivo_binario);
    scanf("%49s", arquivo_index);
    RegistroPoP reg;

    FILE *binario = abrir_arquivo(arquivo_binario, "rb");

    if (binario == NULL)
    {
        return;
    }
    FILE *index = abrir_arquivo(arquivo_index, "rb");
    if (index == NULL)
    {
        fclose(binario);
        return;
    }
    // O índice só guarda o status e os pares. A quantidade vem do cadastro.
    CabecalhoPoPs cabecalho = ler_cabecalho(binario);
    int total_indices = 0;
    IndicePoPs *vetor_indices = NULL;
    if (!ferror(binario) && !feof(binario))
    {
        total_indices = cabecalho.nroPoPs;
        vetor_indices = carregar_indice(index, &total_indices);
    }
    fclose(index);
    if (vetor_indices == NULL)
    {
        fclose(binario);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    int n;
    scanf("%d", &n);

    for (int i = 0; i < n; i++)
    {
        int m;
        scanf("%d", &m);
        CriteriosPoPs C = ler_criterios(m);
        int registro_encontrado = 0;

        if (C.buscar_id)
        {
            // Mesmo uma chave única pode falhar nos demais critérios da consulta.
            int posicao_indice = buscar_registro_indexado(binario, vetor_indices, total_indices, &C, &reg);
            if (posicao_indice != -1)
            {
                imprimir_registro(&reg);
                registro_encontrado = 1;
                liberar_registro(&reg);
            }
        }
        else
        {
            fseek(binario, TAM_CABECALHO, SEEK_SET);

            while (ler_registro(binario, &reg) == 1)
            {
                if (reg.removido == '0')
                {
                    if (verificar_criterios(&C, &reg) == 1)
                    {
                        imprimir_registro(&reg);
                        registro_encontrado = 1;
                    }
                }
                liberar_registro(&reg);
            }

        }
        if (registro_encontrado == 0)
            printf("Registro inexistente.\n");

        liberar_criterios(&C);
        printf("\n");
    }

    free(vetor_indices);
    fclose(binario);
}
