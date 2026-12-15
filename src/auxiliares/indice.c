#include <limits.h>
#include <stdlib.h>
#include "indice.h"
#include "arquivos.h"

/**
 * Lê uma entrada por PoP ativo e já reserva espaço para as inserções do lote.
 * O número de pares vem do arquivo de dados. Um índice mais curto ou mais
 * longo que o esperado, ou uma falha de alocação, faz a função retornar NULL.
 */
static IndicePoPs *carregar_indice_com_reserva(FILE *arquivo, int quantidade, int insercoes)
{
    if (quantidade < 0 || insercoes < 0 || insercoes > INT_MAX - quantidade ||
        fseek(arquivo, TAM_CABECALHO_INDICE, SEEK_SET) != 0)
        return NULL;

    // Um índice vazio ainda precisa de um ponteiro válido para indicar sucesso.
    int capacidade = quantidade + insercoes;
    IndicePoPs *indice = calloc(capacidade > 0 ? capacidade : 1, sizeof(*indice));
    if (indice == NULL)
        return NULL;

    // Em disco, o ID e o endereço ocupam 12 bytes sem preenchimento entre eles.
    for (int i = 0; i < quantidade; i++)
    {
        if (fread(&indice[i].idPoPs, sizeof(int), 1, arquivo) != 1 ||
            fread(&indice[i].byteoffset, sizeof(int64_t), 1, arquivo) != 1)
        {
            free(indice);
            return NULL;
        }
    }

    if (fgetc(arquivo) != EOF || ferror(arquivo))
    {
        free(indice);
        return NULL;
    }
    return indice;
}

IndicePoPs *carregar_indice(FILE *arquivo, int *quantidade)
{
    return carregar_indice_com_reserva(arquivo, *quantidade, 0);
}

int iniciar_alteracao_pops(ArquivoIndexado *arquivo, int insercoes)
{
    arquivo->dados = abrir_arquivo(arquivo->nome_dados, "rb+");
    if (arquivo->dados == NULL)
        return 0;
    FILE *indice = abrir_arquivo(arquivo->nome_indice, "rb+");
    if (indice == NULL)
    {
        fclose(arquivo->dados);
        return 0;
    }

    arquivo->cabecalho = ler_cabecalho(arquivo->dados);
    arquivo->indice = NULL;
    if (!ferror(arquivo->dados) && !feof(arquivo->dados))
    {
        // A reserva da opção 13 aumenta a capacidade do vetor, sem alterar o
        // número de entradas que devem ser lidas.
        arquivo->quantidade = arquivo->cabecalho.nroPoPs;
        arquivo->indice = carregar_indice_com_reserva(indice, arquivo->quantidade, insercoes);
    }

    if (arquivo->indice == NULL)
    {
        fclose(indice);
        fclose(arquivo->dados);
        puts("Falha no processamento do arquivo.");
        return 0;
    }

    // A verificação do tamanho do índice termina antes da primeira alteração.
    alterar_status(arquivo->dados, '0');
    alterar_status(indice, '0');
    fclose(indice);
    return 1;
}

// Uma chave rejeitada interrompe o lote. As operações anteriores já alteraram
// os dados e precisam aparecer também no índice salvo.
void finalizar_alteracao_pops(ArquivoIndexado *arquivo, int erro)
{
    if (salvar_indice(arquivo->nome_indice, arquivo->indice, arquivo->quantidade))
    {
        // Só marcamos os dados como consistentes depois de salvar o índice.
        arquivo->cabecalho.status = '1';
        escrever_cabecalho(arquivo->dados, &arquivo->cabecalho);
    }
    else
        erro = 1;

    if (ferror(arquivo->dados))
        erro = 1;
    if (fclose(arquivo->dados) != 0)
        erro = 1;
    free(arquivo->indice);

    if (erro)
        puts("Falha no processamento do arquivo.");
    else
    {
        BinarioNaTela(arquivo->nome_dados);
        BinarioNaTela(arquivo->nome_indice);
    }
}

int buscar_no_indice(IndicePoPs *indice, int quantidade, int id)
{
    int inicio = 0;
    int fim = quantidade - 1;

    while (inicio <= fim)
    {
        int meio = inicio + (fim - inicio) / 2;
        if (indice[meio].idPoPs == id)
            return meio;
        if (indice[meio].idPoPs < id)
            inicio = meio + 1;
        else
            fim = meio - 1;
    }
    return -1;
}

// A comparação evita a subtração direta de IDs, que pode exceder o intervalo de int.
int comparar_indices(const void *primeiro, const void *segundo)
{
    const IndicePoPs *indice_a = primeiro;
    const IndicePoPs *indice_b = segundo;
    return (indice_a->idPoPs > indice_b->idPoPs) - (indice_a->idPoPs < indice_b->idPoPs);
}

void retirar_do_indice(IndicePoPs *indice, int *quantidade, int posicao)
{
    if (posicao == -1)
        return;

    // O vetor conserva a capacidade inicial, inclusive para uma reinserção na opção 14.
    for (int i = posicao; i < *quantidade - 1; i++)
        indice[i] = indice[i + 1];
    (*quantidade)--;
}

int salvar_indice(char *nome, IndicePoPs *indice, int quantidade)
{
    // A recriação descarta as entradas que saíram do fim do vetor após remoções.
    FILE *arquivo = fopen(nome, "wb");
    if (arquivo == NULL)
        return 0;

    char status = '0';
    fwrite(&status, sizeof(char), 1, arquivo);
    for (int i = 0; i < quantidade; i++)
    {
        fwrite(&indice[i].idPoPs, sizeof(int), 1, arquivo);
        fwrite(&indice[i].byteoffset, sizeof(int64_t), 1, arquivo);
    }

    // O status muda para 1 depois que todos os pares saem do buffer de escrita.
    int sucesso = !ferror(arquivo) && fflush(arquivo) == 0;
    if (sucesso)
    {
        alterar_status(arquivo, '1');
        sucesso = !ferror(arquivo);
    }
    if (fclose(arquivo) != 0)
        sucesso = 0;
    return sucesso;
}

void inserir_no_indice(IndicePoPs *indice, int *quantidade, int id, int64_t posicao)
{
    int i = *quantidade;
    // Abre uma posição sem perder a ordem usada pela busca binária.
    while (i > 0 && indice[i - 1].idPoPs > id)
    {
        indice[i] = indice[i - 1];
        i--;
    }
    indice[i].idPoPs = id;
    indice[i].byteoffset = posicao;
    (*quantidade)++;
}
