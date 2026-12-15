#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "escrita.h"
#include "leitura.h"
#include "ordenacao.h"

/**
 * O qsort_r ordena posições. O contexto permite que cada comparador consulte
 * os registros e a prioridade dos campos sem depender de variáveis globais.
 */
typedef struct
{
    const void *registros;
    const int *campos;
    int quantidade;
} CriteriosOrdenacao;

/** Compara números ou unidades de medida, colocando o marcador nulo no fim. */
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

/** Compara nomes e siglas com strcmp, deixando os textos nulos por último. */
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

    // As prioridades vão de 1 a n e podem vir em qualquer ordem na entrada.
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

/**
 * Compara os campos das conexões por prioridade e desempata pela posição
 * original. A velocidade e a unidade são chaves independentes.
 */
static int comparar_conexoes(const void *p1, const void *p2, void *contexto)
{
    const CriteriosOrdenacao *criterios = contexto;
    const RegistroConexao *registros = criterios->registros;
    const int *campos = criterios->campos;
    int ia = *(const int *)p1, ib = *(const int *)p2;
    const RegistroConexao *a = &registros[ia];
    const RegistroConexao *b = &registros[ib];

    for (int i = 0; i < criterios->quantidade; i++)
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
    // A posição original torna a ordem dos empates independente da estabilidade de qsort_r.
    return (ia > ib) - (ia < ib);
}

/**
 * Compara os PoPs por prioridade. Um nome nulo é vazio e uma sigla nula
 * começa com o caractere de preenchimento.
 */
static int comparar_pops(const void *p1, const void *p2, void *contexto)
{
    const CriteriosOrdenacao *criterios = contexto;
    const RegistroPoP *registros = criterios->registros;
    const int *campos = criterios->campos;
    int ia = *(const int *)p1, ib = *(const int *)p2;
    const RegistroPoP *a = &registros[ia];
    const RegistroPoP *b = &registros[ib];

    for (int i = 0; i < criterios->quantidade; i++)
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
    // Para chaves iguais, mantém a ordem de leitura dos registros.
    return (ia > ib) - (ia < ib);
}

/**
 * Retorna uma permutação dos índices do vetor, sem mover os registros.
 * O chamador libera a permutação. Retorna NULL se faltar memória.
 */
static int *ordenar_posicoes(const void *registros, int quantidade, const int *campos,
                             int qtd_campos, int (*comparar)(const void *, const void *, void *))
{
    int *ordem = malloc((quantidade > 0 ? quantidade : 1) * sizeof(*ordem));
    if (ordem == NULL)
        return NULL;

    for (int i = 0; i < quantidade; i++)
        ordem[i] = i;

    CriteriosOrdenacao criterios = {registros, campos, qtd_campos};
    qsort_r(ordem, quantidade, sizeof(*ordem), comparar, &criterios);
    return ordem;
}

int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const int *campos, int qtd_campos)
{
    CabecalhoConexoes cab_entrada = ler_cabecalho_conexoes(entrada);
    if (ferror(entrada) || feof(entrada) || cab_entrada.proxRRN < 0)
        return 0;

    // proxRRN inclui posições removidas e limita o tamanho do vetor de ativos.
    int limite = cab_entrada.proxRRN > 0 ? cab_entrada.proxRRN : 1;
    RegistroConexao *registros = malloc(limite * sizeof(RegistroConexao));
    if (registros == NULL)
        return 0;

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

    int *ordem = NULL;
    if (sucesso)
        ordem = ordenar_posicoes(registros, qtd, campos, qtd_campos, comparar_conexoes);

    // A saída só pode ser sobrescrita depois da leitura e da ordenação.
    FILE *saida = ordem != NULL ? fopen(nome_saida, "wb") : NULL;
    if (saida != NULL)
    {
        CabecalhoConexoes cab_saida = {'0', -1, 0, 0, 0};
        escrever_cabecalho_conexoes(saida, &cab_saida);
        for (int i = 0; i < qtd; i++)
        {
            escrever_conexao(saida, &registros[ordem[i]]);
            cab_saida.proxRRN++;
            cab_saida.nroPares++;
        }
        cab_saida.status = '1';
        escrever_cabecalho_conexoes(saida, &cab_saida);
        sucesso = !ferror(saida);
        if (fclose(saida) != 0)
            sucesso = 0;
    }
    else
        sucesso = 0;

    free(ordem);
    free(registros);
    return sucesso;
}

int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const int *campos, int qtd_campos)
{
    CabecalhoPoPs cab_entrada = ler_cabecalho(entrada);
    if (ferror(entrada) || feof(entrada) || cab_entrada.nroPoPs < 0 ||
        cab_entrada.proxByteOffset < TAM_CABECALHO)
        return 0;

    int limite = cab_entrada.nroPoPs > 0 ? cab_entrada.nroPoPs : 1;
    RegistroPoP *registros = malloc(limite * sizeof(RegistroPoP));
    if (registros == NULL)
        return 0;

    // O endereço de leitura avança pelo tamanho original, mesmo que o bloco
    // seja compactado antes da gravação.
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

        // A cópia ordenada precisa apenas dos campos e dos dois delimitadores.
        reg.encadeamentoLista = -1;
        reg.tamanhoRegistro = TAM_MINIMO_REGISTRO + strlen(reg.nomePoPs) + strlen(reg.nomePais);
        registros[qtd++] = reg;
    }

    int *ordem = NULL;
    if (sucesso)
        ordem = ordenar_posicoes(registros, qtd, campos, qtd_campos, comparar_pops);

    FILE *saida = ordem != NULL ? fopen(nome_saida, "wb") : NULL;
    if (saida != NULL)
    {
        CabecalhoPoPs cab_saida = {'0', -1, 0, 0, 0};
        escrever_cabecalho(saida, &cab_saida);
        cab_saida.proxByteOffset = TAM_CABECALHO;
        for (int i = 0; i < qtd; i++)
        {
            const RegistroPoP *atual = &registros[ordem[i]];
            escrever_registro(saida, atual);
            cab_saida.proxByteOffset += atual->tamanhoRegistro;
            cab_saida.nroPoPs++;
        }
        cab_saida.status = '1';
        escrever_cabecalho(saida, &cab_saida);
        sucesso = !ferror(saida);
        if (fclose(saida) != 0)
            sucesso = 0;
    }
    else
        sucesso = 0;

    for (int i = 0; i < qtd; i++)
        liberar_registro(&registros[i]);
    free(ordem);
    free(registros);
    return sucesso;
}
