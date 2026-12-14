#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"
#include "indice.h"

// func 11
// executa as consultas, usando o indice para idpops e varredura nos demais casos.
// exige todos os criterios e libera os dados de cada consulta antes da seguinte.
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
    // cada pop ativo tem uma entrada no indice. o cabecalho dos dados
    // fornece a quantidade sem precisar percorrer o indice para conta-la.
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
            // o auxiliar confere tambem os criterios alem do identificador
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
        // o corretor espera uma linha em branco depois de cada consulta
        printf("\n");
    }

    free(vetor_indices);
    fclose(binario);
}
