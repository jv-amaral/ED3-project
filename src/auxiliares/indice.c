#include <limits.h>
#include <stdlib.h>
#include "indice.h"
#include "arquivos.h"

// le do indice um par por pop ativo e reserva espaco para as insercoes do lote
// a quantidade indica quantos pares ler, sem incluir as posicoes reservadas
// devolve o vetor com o cursor no fim do arquivo ou null em caso de erro
// o chamador libera o vetor mesmo quando o indice estiver vazio
static IndicePoPs *carregar_indice_com_reserva(FILE *arquivo, int quantidade, int insercoes)
{
    // confere se a soma cabe em um inteiro e pula o byte de status ja verificado
    if (quantidade < 0 || insercoes < 0 || insercoes > INT_MAX - quantidade ||
        fseek(arquivo, TAM_CABECALHO_INDICE, SEEK_SET) != 0)
        return NULL;

    // uma posicao minima distingue o indice vazio de uma falha de alocacao
    int capacidade = quantidade + insercoes;
    IndicePoPs *indice = calloc(capacidade > 0 ? capacidade : 1, sizeof(*indice));
    if (indice == NULL)
        return NULL;

    // cada par ocupa 12 bytes em disco, sem o espaco que pode existir entre campos na memoria
    for (int i = 0; i < quantidade; i++)
    {
        if (fread(&indice[i].idPoPs, sizeof(int), 1, arquivo) != 1 ||
            fread(&indice[i].byteoffset, sizeof(int64_t), 1, arquivo) != 1)
        {
            free(indice);
            return NULL;
        }
    }

    // qualquer byte apos o ultimo par indica que o indice excede o total informado nos dados
    if (fgetc(arquivo) != EOF || ferror(arquivo))
    {
        free(indice);
        return NULL;
    }
    return indice;
}

// le a quantidade de pares indicada pelo chamador sem reservar novas entradas
// devolve o vetor para o chamador liberar ou null em falha
// a leitura completa deixa o arquivo aberto no fim do indice
IndicePoPs *carregar_indice(FILE *arquivo, int *quantidade)
{
    return carregar_indice_com_reserva(arquivo, *quantidade, 0);
}

// abre os arquivos pelos nomes da estrutura e reserva as insercoes previstas no indice
// retorna 0 se falhar ou 1 com os dados abertos apos o status e o indice em memoria
// em caso de sucesso, finalizar_alteracao_pops fecha os dados e libera o vetor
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

    // o cabecalho dos dados informa quantas chaves devem existir antes de iniciar o lote
    arquivo->cabecalho = ler_cabecalho(arquivo->dados);
    arquivo->indice = NULL;
    if (!ferror(arquivo->dados) && !feof(arquivo->dados))
    {
        arquivo->quantidade = arquivo->cabecalho.nroPoPs;
        arquivo->indice = carregar_indice_com_reserva(indice, arquivo->quantidade, insercoes);
    }

    // se o indice estiver incompleto, fecha os dois arquivos sem modificar os status
    if (arquivo->indice == NULL)
    {
        fclose(indice);
        fclose(arquivo->dados);
        puts("Falha no processamento do arquivo.");
        return 0;
    }

    // marca os dois arquivos so depois de conferir a leitura e reservar todo o vetor
    alterar_status(arquivo->dados, '0');
    alterar_status(indice, '0');
    fclose(indice);
    return 1;
}

// grava o indice e o cabecalho, fecha os dados e libera o vetor da alteracao
// o parametro erro indica uma falha no lote e substitui as somas pela mensagem de erro
// as alteracoes feitas antes de uma chave rejeitada tambem precisam ser salvas
void finalizar_alteracao_pops(ArquivoIndexado *arquivo, int erro)
{
    if (salvar_indice(arquivo->nome_indice, arquivo->indice, arquivo->quantidade))
    {
        // o arquivo de dados so volta ao estado consistente depois de salvar o indice
        arquivo->cabecalho.status = '1';
        escrever_cabecalho(arquivo->dados, &arquivo->cabecalho);
    }
    else
        erro = 1;

    // uma falha na escrita pode aparecer apenas ao descarregar os dados no fechamento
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

// busca o id nas primeiras entradas do vetor ordenado, ate o limite dado por quantidade
// devolve a posicao da chave no vetor ou -1 se ela nao existir
int buscar_no_indice(IndicePoPs *indice, int quantidade, int id)
{
    int inicio = 0;
    int fim = quantidade - 1;

    while (inicio <= fim)
    {
        // a diferenca entre os limites permite calcular o meio sem somar dois indices grandes
        int meio = inicio + (fim - inicio) / 2;
        if (indice[meio].idPoPs == id)
            return meio;
        // a ordem crescente permite descartar a metade que nao pode conter a chave
        if (indice[meio].idPoPs < id)
            inicio = meio + 1;
        else
            fim = meio - 1;
    }
    return -1;
}

// compara as duas entradas pelo id para ordenar o indice em ordem crescente
// devolve -1 se a primeira chave for menor, 0 se forem iguais ou 1 se for maior
int comparar_indices(const void *primeiro, const void *segundo)
{
    const IndicePoPs *indice_a = primeiro;
    const IndicePoPs *indice_b = segundo;
    // combina os resultados das comparacoes para evitar estouro ao subtrair ids
    return (indice_a->idPoPs > indice_b->idPoPs) - (indice_a->idPoPs < indice_b->idPoPs);
}

// retira do vetor a entrada da posicao indicada e reduz a quantidade em uso
// ignora a posicao -1 de uma busca sem resultado e nao altera o arquivo em disco
void retirar_do_indice(IndicePoPs *indice, int *quantidade, int posicao)
{
    if (posicao == -1)
        return;

    // fecha o espaco sem trocar a ordem das chaves nem reduzir a capacidade do vetor
    for (int i = posicao; i < *quantidade - 1; i++)
        indice[i] = indice[i + 1];
    (*quantidade)--;
}

// recria o arquivo indicado pelo nome com as entradas em uso do vetor ordenado
// devolve 1 se a gravacao e o fechamento terminarem sem erro ou 0 em falha
// o vetor continua sob responsabilidade do chamador
int salvar_indice(char *nome, IndicePoPs *indice, int quantidade)
{
    // a abertura para escrita elimina pares antigos que sobrariam depois de remocoes
    FILE *arquivo = fopen(nome, "wb");
    if (arquivo == NULL)
        return 0;

    // um indice sem chaves ainda precisa do byte de status
    char status = '0';
    fwrite(&status, sizeof(char), 1, arquivo);
    for (int i = 0; i < quantidade; i++)
    {
        fwrite(&indice[i].idPoPs, sizeof(int), 1, arquivo);
        fwrite(&indice[i].byteoffset, sizeof(int64_t), 1, arquivo);
    }

    // confirma que os pares foram enviados ao arquivo antes de marcar o indice como consistente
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

// insere o id e a posicao em bytes no vetor e incrementa a quantidade de chaves
// o chamador garante que o id esteja livre e que haja espaco para outra entrada
void inserir_no_indice(IndicePoPs *indice, int *quantidade, int id, int64_t posicao)
{
    int i = *quantidade;
    // desloca as chaves maiores a partir do fim para nao sobrescrever uma entrada ainda em uso
    while (i > 0 && indice[i - 1].idPoPs > id)
    {
        indice[i] = indice[i - 1];
        i--;
    }
    indice[i].idPoPs = id;
    indice[i].byteoffset = posicao;
    (*quantidade)++;
}
