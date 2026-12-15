#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"
#include "indice.h"

// opcao 11 - consulta os pops por id ou por varredura do cadastro
// carrega o indice uma vez para o lote e libera o vetor ao terminar as buscas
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
    // se o indice falhar, fecha os dados sem repetir a mensagem da abertura
    if (index == NULL)
    {
        fclose(binario);
        return;
    }
    // a quantidade de pares vem do cadastro, pois o cabecalho do indice so guarda o status
    CabecalhoPoPs cabecalho = ler_cabecalho(binario);
    int total_indices = 0;
    IndicePoPs *vetor_indices = NULL;
    if (!ferror(binario) && !feof(binario))
    {
        total_indices = cabecalho.nroPoPs;
        vetor_indices = carregar_indice(index, &total_indices);
    }
    // as consultas usam o vetor em memoria e so precisam manter os dados abertos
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
        // o resultado de uma consulta nao deve influenciar a mensagem da seguinte
        int registro_encontrado = 0;

        if (C.buscar_id)
        {
            // o id localiza um unico candidato e os demais criterios ainda precisam coincidir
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
            // sem id, volta ao primeiro bloco para incluir todos os pops que atendam a busca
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
                // cada leitura aloca novos nomes, mesmo se o pop nao satisfizer os criterios
                liberar_registro(&reg);
            }

        }
        if (registro_encontrado == 0)
            printf("Registro inexistente.\n");

        // os textos da consulta pertencem aos criterios e sao independentes dos nomes do pop
        liberar_criterios(&C);
        printf("\n");
    }

    free(vetor_indices);
    fclose(binario);
}
