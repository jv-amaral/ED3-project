#include <stdlib.h>
#include "arquivos.h"

/**
 * @file
 * Os arquivos de conexões, de PoPs e de índice usam o primeiro byte para o
 * status. As operações de alteração mudam esse byte antes da primeira escrita
 * e só restauram o status ao concluir a gravação.
 */

FILE *abrir_arquivo(char *nome, char *modo)
{
    FILE *arquivo = fopen(nome, modo);
    char status;

    if (arquivo == NULL)
    {
        printf("Falha no processamento do arquivo.\n");
        return NULL;
    }

    if (fread(&status, sizeof(char), 1, arquivo) != 1 || status != '1')
    {
        printf("Falha no processamento do arquivo.\n");
        fclose(arquivo);
        return NULL;
    }

    // O status também faz parte do cabeçalho que o chamador vai ler.
    rewind(arquivo);
    return arquivo;
}

// O fflush envia a marca de alteração antes que os registros sejam modificados.
void alterar_status(FILE *arquivo, char status)
{
    fseek(arquivo, 0, SEEK_SET);
    fwrite(&status, sizeof(char), 1, arquivo);
    fflush(arquivo);
}

// Rotina da disciplina. Cada byte entra na soma como um valor sem sinal.
void BinarioNaTela(char *arquivo)
{
    FILE *fs;
    if (arquivo == NULL || !(fs = fopen(arquivo, "rb")))
    {
        fprintf(stderr,
                "ERRO AO ESCREVER O BINARIO NA TELA (função binarioNaTela): "
                "não foi possível abrir o arquivo que me passou para leitura. "
                "Ele existe e você tá passando o nome certo? Você lembrou de "
                "fechar ele com fclose depois de usar?\n");
        return;
    }

    fseek(fs, 0, SEEK_END);
    size_t fl = ftell(fs);

    fseek(fs, 0, SEEK_SET);
    unsigned char *mb = (unsigned char *)malloc(fl);
    fread(mb, 1, fl, fs);

    unsigned long cs = 0;
    for (unsigned long i = 0; i < fl; i++)
    {
        cs += (unsigned long)mb[i];
    }

    printf("%lf\n", (cs / (double)100));

    free(mb);
    fclose(fs);
}

// Os campos são gravados separadamente, na mesma ordem em que são lidos.
// Assim, os 17 bytes do cabeçalho independem do alinhamento da estrutura.
CabecalhoConexoes ler_cabecalho_conexoes(FILE *arquivo)
{
    CabecalhoConexoes cabecalho;
    fseek(arquivo, 0, SEEK_SET);
    fread(&cabecalho.status, sizeof(char), 1, arquivo);
    fread(&cabecalho.topo_pilha, sizeof(int), 1, arquivo);
    fread(&cabecalho.proxRRN, sizeof(int), 1, arquivo);
    fread(&cabecalho.nroRegRem, sizeof(int), 1, arquivo);
    fread(&cabecalho.nroPares, sizeof(int), 1, arquivo);
    return cabecalho;
}

void escrever_cabecalho_conexoes(FILE *arquivo, CabecalhoConexoes *cabecalho)
{
    fseek(arquivo, 0, SEEK_SET);
    fwrite(&cabecalho->status, sizeof(char), 1, arquivo);
    fwrite(&cabecalho->topo_pilha, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->proxRRN, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->nroRegRem, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->nroPares, sizeof(int), 1, arquivo);
}

// No cadastro de PoPs, os endereços do topo da lista e do fim dos dados
// são gravados em bytes, com 8 bytes por endereço.
CabecalhoPoPs ler_cabecalho(FILE *arquivo)
{
    CabecalhoPoPs cabecalho;

    fseek(arquivo, 0, SEEK_SET);
    fread(&cabecalho.status, sizeof(char), 1, arquivo);
    fread(&cabecalho.topoLista, sizeof(int64_t), 1, arquivo);
    fread(&cabecalho.proxByteOffset, sizeof(int64_t), 1, arquivo);
    fread(&cabecalho.nroRegRem, sizeof(int), 1, arquivo);
    fread(&cabecalho.nroPoPs, sizeof(int), 1, arquivo);
    return cabecalho;
}

void escrever_cabecalho(FILE *arquivo, CabecalhoPoPs *cabecalho)
{
    fseek(arquivo, 0, SEEK_SET);
    fwrite(&cabecalho->status, sizeof(char), 1, arquivo);
    fwrite(&cabecalho->topoLista, sizeof(int64_t), 1, arquivo);
    fwrite(&cabecalho->proxByteOffset, sizeof(int64_t), 1, arquivo);
    fwrite(&cabecalho->nroRegRem, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->nroPoPs, sizeof(int), 1, arquivo);
}
