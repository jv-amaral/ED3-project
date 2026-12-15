#include <stdio.h>
#include <stdlib.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "indice.h"

// opcao 9 - cria o indice primario dos pops ativos sem alterar o cadastro
// cada entrada associa o id ao primeiro byte do registro no arquivo de dados
// libera o vetor apos salvar o indice e exibe a soma do arquivo criado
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
    // a leitura do cabecalho ja deixou o cursor no inicio do primeiro bloco
    int64_t byteOffsetAtual = TAM_CABECALHO;
    // reserva uma entrada por ativo e evita pedir uma alocacao de tamanho zero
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
        // a marca e o tamanho bastam para decidir se e preciso ler a chave
        fread(&reg.tamanhoRegistro,sizeof(int),1,binario);
        if(reg.removido == '0')
        {
            // o encadeamento vem antes do id mesmo em um registro ativo
            fread(&reg.encadeamentoLista, sizeof(int64_t),1,binario);
            fread(&reg.idPoPs, sizeof(int),1,binario);
            vetor_indices[i].idPoPs = reg.idPoPs;
            vetor_indices[i].byteoffset = byteOffsetAtual;
            i++;
            // salta a sigla, os nomes e a eventual sobra sem alocar os campos variaveis
            fseek(binario, byteOffsetAtual + reg.tamanhoRegistro, SEEK_SET);
        } else
        {
            // no removido, desconta a marca e o tamanho ja lidos do salto relativo
            fseek(binario, reg.tamanhoRegistro - TAM_CONTROLE_INICIAL, SEEK_CUR);
        }

        // o endereco soma o tamanho de todos os blocos, inclusive os removidos
        byteOffsetAtual = byteOffsetAtual + reg.tamanhoRegistro;
    }

    // ordena so os pares preenchidos para permitir a busca binaria por id
    qsort(vetor_indices, i, sizeof(IndicePoPs), comparar_indices);
    fclose(binario);

    int sucesso = salvar_indice(arquivo_index, vetor_indices, i);
    free(vetor_indices);
    if (sucesso)
        BinarioNaTela(arquivo_index);
    else
        printf("Falha no processamento do arquivo.\n");
}
