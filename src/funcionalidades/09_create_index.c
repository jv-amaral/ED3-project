#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "indice.h"

/**
 * Opção 9. Gera o índice primário dos PoPs ativos. O vetor é ordenado
 * por ID e cada entrada aponta para o início do registro no arquivo original.
 */
void create_index(void)
{
    char arquivo_binario[50];
    char arquivo_index[50];
    scanf("%49s", arquivo_binario);
    scanf("%49s",arquivo_index);
    RegistroPoP reg;

    FILE *binario = abrir_arquivo(arquivo_binario, "rb");
    if (binario == NULL)
    {
        return;
    }
    CabecalhoPoPs cab = ler_cabecalho(binario);
    int64_t byteOffsetAtual = TAM_CABECALHO;
    // Um cadastro vazio ainda gera um índice com o byte de status.
    int max_registros = cab.nroPoPs > 0 ? cab.nroPoPs : 1;
    IndicePoPs *vetor_indices = (IndicePoPs *) malloc(max_registros * sizeof(IndicePoPs));
    if (vetor_indices == NULL)
    {
        fclose(binario);
        printf("Falha no processamento do arquivo.\n");
        return;
    }
    int i = 0;
    while( fread(&reg.removido, sizeof(char), 1, binario)==1 )
    {
        fread(&reg.tamanhoRegistro,sizeof(int),1,binario);
        // O tamanho permite pular os nomes sem alocá-los.
        if(reg.removido == '0')
        {
            fread(&reg.encadeamentoLista, sizeof(int64_t),1,binario);
            fread(&reg.idPoPs, sizeof(int),1,binario);
            vetor_indices[i].idPoPs = reg.idPoPs;
            vetor_indices[i].byteoffset = byteOffsetAtual;
            i++;
            fseek(binario, byteOffsetAtual + reg.tamanhoRegistro, SEEK_SET);
        } else
        {
            fseek(binario, reg.tamanhoRegistro - TAM_CONTROLE_INICIAL, SEEK_CUR);
        }

        // Um espaço removido também entra no cálculo do próximo endereço.
        byteOffsetAtual = byteOffsetAtual + reg.tamanhoRegistro;
    }

    qsort(vetor_indices, i, sizeof(IndicePoPs), comparar_indices);
    fclose(binario);

    int sucesso = salvar_indice(arquivo_index, vetor_indices, i);
    free(vetor_indices);
    if (sucesso)
        BinarioNaTela(arquivo_index);
    else
        printf("Falha no processamento do arquivo.\n");
}
