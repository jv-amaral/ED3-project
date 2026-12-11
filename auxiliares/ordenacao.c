#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "escrita.h"
#include "leitura.h"
#include "ordenacao.h"

typedef int (*Comparador)(const void *a, const void *b, const int *campos, int qtd_campos);

// compara inteiros ou caracteres; o marcador de nulo sempre vai para o fim.
static int comparar_valor(int a, int b, int nulo)
{
    if (a == b)
        return 0;
    if (a == nulo)
        return 1;
    if (b == nulo)
        return -1;
    return a < b ? -1 : 1;
}

// compara strings variaveis (nulo '\0') ou siglas (nulo '$'), mantendo nulos por ultimo.
static int comparar_texto(const char *a, const char *b, char nulo)
{
    if (a[0] == nulo && b[0] == nulo)
        return 0;
    if (a[0] == nulo)
        return 1;
    if (b[0] == nulo)
        return -1;
    return strcmp(a, b);
}

// le os n pares (ordem, nome_campo) e monta o vetor com o indice de cada campo.
// devolve null se o tipo, a ordem ou algum nome de campo for invalido.
int *ler_campos_ordenacao(int tipo_arquivo, int qtd_campos)
{
    if ((tipo_arquivo != 1 && tipo_arquivo != 2) || qtd_campos <= 0)
        return NULL;

    const char *nomes_con[4] = {"idPoPs", "idPoPsConectado", "velocidade", "unidadeMedida"};
    const char *nomes_pop[4] = {"idPoPs", "nomePoPs", "nomePais", "siglaPais"};
    const char **nomes = tipo_arquivo == 1 ? nomes_con : nomes_pop;

    int *campos = malloc(qtd_campos * sizeof(int));
    if (campos == NULL)
        return NULL;

    for (int i = 0; i < qtd_campos; i++)
        campos[i] = -1;

    // posiciona cada campo na prioridade informada por ordem (1 ate n)
    for (int i = 0; i < qtd_campos; i++)
    {
        int ordem;
        char nome_campo[32];
        int indice = -1;
        if (scanf("%d %31s", &ordem, nome_campo) != 2)
        {
            free(campos);
            return NULL;
        }
        for (int j = 0; j < 4; j++)
        {
            if (strcmp(nome_campo, nomes[j]) == 0)
                indice = j;
        }
        if (ordem < 1 || ordem > qtd_campos || indice == -1 || campos[ordem - 1] != -1)
        {
            free(campos);
            return NULL;
        }
        campos[ordem - 1] = indice;
    }
    return campos;
}

// compara duas conexoes na ordem dos campos escolhidos; so desempata no proximo campo.
static int comparar_conexoes(const void *p1, const void *p2, const int *campos, int qtd_campos)
{
    const RegistroConexao *a = p1;
    const RegistroConexao *b = p2;

    for (int i = 0; i < qtd_campos; i++)
    {
        int res = 0;
        if (campos[i] == 0)
            res = comparar_valor(a->idPoPs, b->idPoPs, -1);
        else if (campos[i] == 1)
            res = comparar_valor(a->idPoPsConectado, b->idPoPsConectado, -1);
        else if (campos[i] == 2)
            res = comparar_valor(a->velocidade, b->velocidade, -1);
        else if (campos[i] == 3)
            res = comparar_valor((unsigned char)a->unidade_medida, (unsigned char)b->unidade_medida, '$');
        if (res != 0)
            return res;
    }
    return 0;
}

// compara dois pops na ordem dos campos escolhidos; so desempata no proximo campo.
static int comparar_pops(const void *p1, const void *p2, const int *campos, int qtd_campos)
{
    const RegistroPoP *a = p1;
    const RegistroPoP *b = p2;

    for (int i = 0; i < qtd_campos; i++)
    {
        int res = 0;
        if (campos[i] == 0)
            res = comparar_valor(a->idPoPs, b->idPoPs, -1);
        else if (campos[i] == 1)
            res = comparar_texto(a->nomePoPs, b->nomePoPs, '\0');
        else if (campos[i] == 2)
            res = comparar_texto(a->nomePais, b->nomePais, '\0');
        else if (campos[i] == 3)
            res = comparar_texto(a->siglaPais, b->siglaPais, '$');
        if (res != 0)
            return res;
    }
    return 0;
}

// intercala duas metades ordenadas do vetor generico usando o buffer auxiliar.
static void intercalar(char *vetor, char *aux, size_t tam, int inicio, int meio, int fim,
                       Comparador comparar, const int *campos, int qtd_campos)
{
    int esq = inicio;   // cursor da metade esquerda
    int dir = meio + 1; // cursor da metade direita
    int pos = inicio;   // proxima posicao no vetor auxiliar

    while (esq <= meio && dir <= fim)
    {
        // em empate, escolhe a esquerda para manter a ordenacao estavel
        if (comparar(vetor + esq * tam, vetor + dir * tam, campos, qtd_campos) <= 0)
            memcpy(aux + (pos++) * tam, vetor + (esq++) * tam, tam);
        else
            memcpy(aux + (pos++) * tam, vetor + (dir++) * tam, tam);
    }
    while (esq <= meio)
        memcpy(aux + (pos++) * tam, vetor + (esq++) * tam, tam);
    while (dir <= fim)
        memcpy(aux + (pos++) * tam, vetor + (dir++) * tam, tam);

    // devolve o trecho ja ordenado para o vetor original
    memcpy(vetor + inicio * tam, aux + inicio * tam, (fim - inicio + 1) * tam);
}

// divide o vetor recursivamente e intercala as metades com merge sort.
static void merge_sort(char *vetor, char *aux, size_t tam, int inicio, int fim,
                       Comparador comparar, const int *campos, int qtd_campos)
{
    if (inicio >= fim)
        return;

    int meio = inicio + (fim - inicio) / 2;
    merge_sort(vetor, aux, tam, inicio, meio, comparar, campos, qtd_campos);
    merge_sort(vetor, aux, tam, meio + 1, fim, comparar, campos, qtd_campos);
    intercalar(vetor, aux, tam, inicio, meio, fim, comparar, campos, qtd_campos);
}

// aloca o vetor auxiliar uma unica vez e ordena qualquer vetor de registros com merge sort.
static int ordenar_vetor(void *vetor, int qtd, size_t tam, Comparador comparar,
                         const int *campos, int qtd_campos)
{
    if (qtd <= 1)
        return 1;

    char *aux = malloc(qtd * tam);
    if (aux == NULL)
        return 0;

    merge_sort(vetor, aux, tam, 0, qtd - 1, comparar, campos, qtd_campos);
    free(aux);
    return 1;
}

// carrega as conexoes ativas em memoria, ordena e grava o novo binario sem removidos.
int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const int *campos, int qtd_campos)
{
    CabecalhoConexoes cab_entrada = ler_cabecalho_conexoes(entrada);
    if (ferror(entrada) || cab_entrada.proxRRN < 0)
        return 0;

    // reserva espaco para no maximo proxRRN registros (limite de registros no arquivo)
    int limite = cab_entrada.proxRRN > 0 ? cab_entrada.proxRRN : 1;
    RegistroConexao *registros = malloc(limite * sizeof(RegistroConexao));
    if (registros == NULL)
        return 0;

    // carrega apenas as conexoes ativas, descartando as logicamente removidas
    int qtd = 0;
    int sucesso = 1;
    RegistroConexao reg;
    for (int rrn = 0; rrn < cab_entrada.proxRRN; rrn++)
    {
        if (!ler_conexao(entrada, &reg) || (reg.removido != '0' && reg.removido != '1'))
        {
            sucesso = 0;
            break;
        }
        if (reg.removido == '0')
        {
            reg.encadeamento = -1;
            registros[qtd++] = reg;
        }
    }

    if (sucesso)
        sucesso = ordenar_vetor(registros, qtd, sizeof(RegistroConexao),
                                comparar_conexoes, campos, qtd_campos);

    // grava o arquivo ordenado com cabecalho limpo (sem pilha de removidos)
    FILE *saida = sucesso ? fopen(nome_saida, "wb") : NULL;
    if (saida != NULL)
    {
        CabecalhoConexoes cab_saida = {'0', -1, 0, 0, 0};
        escrever_cabecalho_conexoes(saida, &cab_saida);
        for (int i = 0; i < qtd; i++)
        {
            escrever_conexao(saida, &registros[i]);
            cab_saida.proxRRN++;
            cab_saida.nroPares++;
        }
        cab_saida.status = '1';
        escrever_cabecalho_conexoes(saida, &cab_saida);
        sucesso = !ferror(saida) && fclose(saida) == 0;
    }
    else
        sucesso = 0;

    free(registros);
    return sucesso;
}

// carrega os pops ativos em memoria, ordena e grava o novo binario sem removidos nem sobra.
int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const int *campos, int qtd_campos)
{
    CabecalhoPoPs cab_entrada = ler_cabecalho(entrada);
    if (ferror(entrada) || cab_entrada.nroPoPs < 0 || cab_entrada.proxByteOffset < TAM_CABECALHO)
        return 0;

    // reserva espaco exato para os pops ativos indicados no cabecalho
    int limite = cab_entrada.nroPoPs > 0 ? cab_entrada.nroPoPs : 1;
    RegistroPoP *registros = malloc(limite * sizeof(RegistroPoP));
    if (registros == NULL)
        return 0;

    // percorre os registros ate proxByteOffset, guardando apenas os ativos
    int qtd = 0;
    int sucesso = 1;
    int64_t pos = TAM_CABECALHO;
    RegistroPoP reg;
    while (pos < cab_entrada.proxByteOffset)
    {
        if (!ler_registro(entrada, &reg) || reg.tamanhoRegistro < TAM_MINIMO_REGISTRO ||
            reg.tamanhoRegistro > cab_entrada.proxByteOffset - pos)
        {
            liberar_registro(&reg);
            sucesso = 0;
            break;
        }
        pos += reg.tamanhoRegistro;

        if (reg.removido == '1')
            continue;
        if (reg.removido != '0' || qtd == cab_entrada.nroPoPs)
        {
            liberar_registro(&reg);
            sucesso = 0;
            break;
        }

        // recalcula o tamanho exato, retirando eventual lixo de espacos reaproveitados
        reg.encadeamentoLista = -1;
        reg.tamanhoRegistro = TAM_MINIMO_REGISTRO + strlen(reg.nomePoPs) + strlen(reg.nomePais);
        registros[qtd++] = reg;
    }

    if (sucesso)
        sucesso = ordenar_vetor(registros, qtd, sizeof(RegistroPoP),
                                comparar_pops, campos, qtd_campos);

    // grava o arquivo ordenado com cabecalho limpo (sem lista de removidos)
    FILE *saida = sucesso ? fopen(nome_saida, "wb") : NULL;
    if (saida != NULL)
    {
        CabecalhoPoPs cab_saida = {'0', -1, 0, 0, 0};
        escrever_cabecalho(saida, &cab_saida);
        cab_saida.proxByteOffset = TAM_CABECALHO;
        for (int i = 0; i < qtd; i++)
        {
            escrever_registro(saida, &registros[i]);
            cab_saida.proxByteOffset += registros[i].tamanhoRegistro;
            cab_saida.nroPoPs++;
        }
        cab_saida.status = '1';
        escrever_cabecalho(saida, &cab_saida);
        sucesso = !ferror(saida) && fclose(saida) == 0;
    }
    else
        sucesso = 0;

    for (int i = 0; i < qtd; i++)
        liberar_registro(&registros[i]);
    free(registros);
    return sucesso;
}
