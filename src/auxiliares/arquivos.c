#include <stdlib.h>
#include "arquivos.h"

// abre o binario pelo nome, no modo de leitura ou atualizacao informado
// devolve o arquivo no inicio para o chamador fechar apos o uso
// se nao conseguir abrir ou validar o status, informa a falha e retorna null
FILE *abrir_arquivo(char *nome, char *modo)
{
    FILE *arquivo = fopen(nome, modo);
    char status;

    if (arquivo == NULL)
    {
        printf("Falha no processamento do arquivo.\n");
        return NULL;
    }

    // o primeiro byte vale 1 quando a gravacao anterior foi concluida
    if (fread(&status, sizeof(char), 1, arquivo) != 1 || status != '1')
    {
        printf("Falha no processamento do arquivo.\n");
        fclose(arquivo);
        return NULL;
    }

    // o leitor do cabecalho precisa encontrar o status como primeiro campo
    rewind(arquivo);
    return arquivo;
}

// substitui apenas o status do arquivo e deixa o cursor logo apos esse byte
void alterar_status(FILE *arquivo, char status)
{
    fseek(arquivo, 0, SEEK_SET);
    fwrite(&status, sizeof(char), 1, arquivo);
    // envia a marca de alteracao ao arquivo antes de modificar os registros
    fflush(arquivo);
}

// rotina da disciplina que imprime a soma dos bytes do arquivo dividida por 100
// o chamador fecha a escrita antes da chamada e a rotina reabre pelo nome
// ao terminar, libera a copia em memoria e fecha o arquivo de leitura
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

    // a posicao no fim fornece o tamanho total, incluindo cabecalho e espacos removidos
    fseek(fs, 0, SEEK_END);
    size_t fl = ftell(fs);

    // volta ao primeiro byte para incluir o status na soma
    fseek(fs, 0, SEEK_SET);
    unsigned char *mb = (unsigned char *)malloc(fl);
    fread(mb, 1, fl, fs);

    unsigned long cs = 0;
    // cada byte entra na soma como um valor sem sinal
    for (unsigned long i = 0; i < fl; i++)
    {
        cs += (unsigned long)mb[i];
    }

    printf("%lf\n", (cs / (double)100));

    free(mb);
    fclose(fs);
}

// le e devolve o cabecalho de conexoes a partir do inicio do arquivo
// a leitura completa deixa o cursor no byte 17, correspondente ao rrn zero
CabecalhoConexoes ler_cabecalho_conexoes(FILE *arquivo)
{
    CabecalhoConexoes cabecalho;
    fseek(arquivo, 0, SEEK_SET);
    // os campos seguem a ordem do disco, sem o alinhamento da estrutura em memoria
    fread(&cabecalho.status, sizeof(char), 1, arquivo);
    fread(&cabecalho.topo_pilha, sizeof(int), 1, arquivo);
    fread(&cabecalho.proxRRN, sizeof(int), 1, arquivo);
    fread(&cabecalho.nroRegRem, sizeof(int), 1, arquivo);
    fread(&cabecalho.nroPares, sizeof(int), 1, arquivo);
    return cabecalho;
}

// grava o cabecalho recebido no inicio do arquivo de conexoes
// usa o status definido pelo chamador e termina no inicio do primeiro registro
void escrever_cabecalho_conexoes(FILE *arquivo, CabecalhoConexoes *cabecalho)
{
    // volta ao byte zero para atualizar o cabecalho sem acrescentar outra copia ao fim
    fseek(arquivo, 0, SEEK_SET);
    fwrite(&cabecalho->status, sizeof(char), 1, arquivo);
    fwrite(&cabecalho->topo_pilha, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->proxRRN, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->nroRegRem, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->nroPares, sizeof(int), 1, arquivo);
}

// le e devolve o cabecalho dos pops desde o inicio do arquivo
// depois dos 25 bytes do cabecalho, o cursor fica no primeiro bloco de dados
CabecalhoPoPs ler_cabecalho(FILE *arquivo)
{
    CabecalhoPoPs cabecalho;

    fseek(arquivo, 0, SEEK_SET);
    fread(&cabecalho.status, sizeof(char), 1, arquivo);
    // o topo da lista e o proximo endereco livre sao posicoes em bytes de 64 bits
    fread(&cabecalho.topoLista, sizeof(int64_t), 1, arquivo);
    fread(&cabecalho.proxByteOffset, sizeof(int64_t), 1, arquivo);
    fread(&cabecalho.nroRegRem, sizeof(int), 1, arquivo);
    fread(&cabecalho.nroPoPs, sizeof(int), 1, arquivo);
    return cabecalho;
}

// grava o cabecalho dos pops com o status e os contadores recebidos
// o cursor termina logo depois dos 25 bytes de controle
void escrever_cabecalho(FILE *arquivo, CabecalhoPoPs *cabecalho)
{
    fseek(arquivo, 0, SEEK_SET);
    // cada campo ocupa apenas os bytes previstos no formato do arquivo
    fwrite(&cabecalho->status, sizeof(char), 1, arquivo);
    fwrite(&cabecalho->topoLista, sizeof(int64_t), 1, arquivo);
    fwrite(&cabecalho->proxByteOffset, sizeof(int64_t), 1, arquivo);
    fwrite(&cabecalho->nroRegRem, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->nroPoPs, sizeof(int), 1, arquivo);
}
