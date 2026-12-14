#include <limits.h>
#include <stdlib.h>
#include "indice.h"
#include "arquivos.h"

// le um par por pop ativo e reserva espaco para as insercoes do lote.
// em sucesso, deixa o cursor no fim e o chamador libera o vetor, mesmo vazio.
// devolve null em falha de leitura, quantidade invalida ou falta de memoria.
static IndicePoPs *carregar_indice_com_reserva(FILE *arquivo, int quantidade, int insercoes)
{
    if (quantidade < 0 || insercoes < 0 || insercoes > INT_MAX - quantidade ||
        fseek(arquivo, TAM_CABECALHO_INDICE, SEEK_SET) != 0)
        return NULL;

    // um indice so com o status tambem precisa de um ponteiro valido.
    int capacidade = quantidade + insercoes;
    IndicePoPs *indice = calloc(capacidade > 0 ? capacidade : 1, sizeof(*indice));
    if (indice == NULL)
        return NULL;

    // a estrutura em memoria pode ter preenchimento entre a chave e o offset.
    for (int i = 0; i < quantidade; i++)
    {
        if (fread(&indice[i].idPoPs, sizeof(int), 1, arquivo) != 1 ||
            fread(&indice[i].byteoffset, sizeof(int64_t), 1, arquivo) != 1)
        {
            free(indice);
            return NULL;
        }
    }

    // apos o ultimo par esperado, qualquer byte indica sobra no indice.
    if (fgetc(arquivo) != EOF || ferror(arquivo))
    {
        free(indice);
        return NULL;
    }
    return indice;
}

// carrega o indice para consulta, sem reservar novas entradas. o chamador
// informa o total de pops ativos e libera o vetor. devolve null em falha.
IndicePoPs *carregar_indice(FILE *arquivo, int *quantidade)
{
    return carregar_indice_com_reserva(arquivo, *quantidade, 0);
}

// abre os dois nomes preenchidos pelo chamador e reserva as entradas do lote.
// devolve 0 em falha. em sucesso, devolve 1 com o cursor dos dados apos o status
// e o indice em memoria. finalizar_alteracao_pops fecha os dados e libera o vetor.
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
        // o cabecalho ja contabiliza apenas ativos. a reserva da opcao 13
        // aumenta a capacidade do vetor sem mudar a quantidade de pares lidos.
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

    // so marca os arquivos depois de obter toda a memoria necessaria ao indice.
    alterar_status(arquivo->dados, '0');
    alterar_status(indice, '0');
    fclose(indice);
    return 1;
}

// salva tambem as alteracoes validas anteriores a uma chave rejeitada.
// fecha os dados e libera o indice antes de exibir os binarios ou a falha.
void finalizar_alteracao_pops(ArquivoIndexado *arquivo, int erro)
{
    if (salvar_indice(arquivo->nome_indice, arquivo->indice, arquivo->quantidade))
    {
        // o cabecalho completo so fica consistente depois de salvar o indice.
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

// procura o id por busca binaria no vetor ja ordenado.
// o resultado e a posicao encontrada, ou -1 se a chave nao estiver no indice.
int buscar_no_indice(IndicePoPs *indice, int quantidade, int id)
{
    int inicio = 0;
    int fim = quantidade - 1;

    while (inicio <= fim)
    {
        // a ordem crescente permite descartar metade do intervalo a cada comparacao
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

// compara os ids em ordem crescente para o qsort.
int comparar_indices(const void *primeiro, const void *segundo)
{
    const IndicePoPs *indice_a = primeiro;
    const IndicePoPs *indice_b = segundo;
    // chave menor resulta em valor negativo, chaves iguais em zero e maior em positivo
    return (indice_a->idPoPs > indice_b->idPoPs) - (indice_a->idPoPs < indice_b->idPoPs);
}

// fecha o espaco da entrada retirada, deslocando as seguintes para a esquerda.
// a quantidade diminui, mas a ordem do vetor continua a mesma.
void retirar_do_indice(IndicePoPs *indice, int *quantidade, int posicao)
{
    if (posicao == -1)
        return;

    // a ultima posicao deixa de contar, sem precisar realocar o vetor
    for (int i = posicao; i < *quantidade - 1; i++)
        indice[i] = indice[i + 1];
    (*quantidade)--;
}

// recria o arquivo com as entradas que ficaram no vetor e o fecha ao terminar.
// devolve 1 se gravou e fechou com sucesso, ou 0 em falha de abertura ou escrita.
int salvar_indice(char *nome, IndicePoPs *indice, int quantidade)
{
    // wb elimina a versao anterior, incluindo entradas que foram removidas do vetor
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

    // so marca consistente depois de enviar as entradas ao arquivo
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

// inclui a chave no vetor mantendo a ordem crescente, sem acessar arquivos.
// o vetor ja deve ter espaco reservado. a quantidade aumenta depois da inclusao.
void inserir_no_indice(IndicePoPs *indice, int *quantidade, int id, int64_t posicao)
{
    int i = *quantidade;
    // desloca as chaves maiores para abrir a posicao da nova entrada
    while (i > 0 && indice[i - 1].idPoPs > id)
    {
        indice[i] = indice[i - 1];
        i--;
    }
    indice[i].idPoPs = id;
    indice[i].byteoffset = posicao;
    (*quantidade)++;
}
