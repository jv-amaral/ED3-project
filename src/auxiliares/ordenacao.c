#define _GNU_SOURCE
#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "escrita.h"
#include "leitura.h"
#include "ordenacao.h"

// o comparador recebe os registros e as prioridades da ordenacao atual
// o vetor ordenado contem apenas as posicoes desses registros
typedef struct
{
    const void *registros;
    const int *campos;
    int quantidade;
} CriteriosOrdenacao;

// compara dois numeros ou caracteres e coloca o marcador nulo depois dos demais valores
// devolve -1 se o primeiro vem antes, 0 se houver empate ou 1 se vem depois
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

// compara dois textos e reconhece valores nulos pelo primeiro caractere
// o retorno e negativo se o primeiro vier antes, positivo se vier depois e zero no empate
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

// le os pares de prioridade e campo para conexoes do tipo 1 ou pops do tipo 2
// devolve os codigos dos campos na ordem de comparacao ou null em falha
// o chamador libera o vetor ao terminar a ordenacao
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

    // o marcador -1 identifica prioridades que ainda nao receberam um campo
    for (int i = 0; i < qtd_campos; i++)
        campos[i] = -1;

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
        // o codigo de cada campo corresponde a sua posicao na lista do tipo escolhido
        for (int j = 0; j < 4; j++)
        {
            if (strcmp(nome_campo, nomes[j]) == 0)
                indice = j;
        }
        // cada prioridade deve ocupar uma unica posicao entre 1 e a quantidade de campos
        if (ordem < 1 || ordem > qtd_campos || indice == -1 || campos[ordem - 1] != -1)
        {
            free(campos);
            return NULL;
        }
        // a ordem dos pares na entrada pode ser diferente da prioridade de comparacao
        campos[ordem - 1] = indice;
    }
    return campos;
}

// compara as conexoes nas posicoes apontadas por p1 e p2 usando os campos do contexto
// o sinal da primeira diferenca define a ordem e o indice original desempata
static int comparar_conexoes(const void *p1, const void *p2, void *contexto)
{
    const CriteriosOrdenacao *criterios = contexto;
    const RegistroConexao *registros = criterios->registros;
    const int *campos = criterios->campos;
    int ia = *(const int *)p1, ib = *(const int *)p2;
    const RegistroConexao *a = &registros[ia];
    const RegistroConexao *b = &registros[ib];

    // velocidade e unidade sao campos independentes e nao ha conversao de unidade na ordenacao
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
    // o desempate pela posicao preserva a ordem de leitura mesmo que o qsort_r nao seja estavel
    return (ia > ib) - (ia < ib);
}

// compara os pops nas posicoes apontadas por p1 e p2 seguindo as prioridades do contexto
// devolve o sinal da primeira diferenca ou compara as posicoes originais em caso de empate
static int comparar_pops(const void *p1, const void *p2, void *contexto)
{
    const CriteriosOrdenacao *criterios = contexto;
    const RegistroPoP *registros = criterios->registros;
    const int *campos = criterios->campos;
    int ia = *(const int *)p1, ib = *(const int *)p2;
    const RegistroPoP *a = &registros[ia];
    const RegistroPoP *b = &registros[ib];

    // um nome nulo comeca com o terminador da string e uma sigla nula comeca com $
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
        // so consulta o campo seguinte se o atual nao decidir a ordem
        if (res != 0)
            return res;
    }
    return (ia > ib) - (ia < ib);
}

// ordena as posicoes dos registros pelo comparador do formato e pelos campos recebidos
// devolve o vetor de posicoes que o chamador deve liberar ou null se faltar memoria
static int *ordenar_posicoes(const void *registros, int quantidade, const int *campos,
                             int qtd_campos, int (*comparar)(const void *, const void *, void *))
{
    int *ordem = malloc((quantidade > 0 ? quantidade : 1) * sizeof(*ordem));
    if (ordem == NULL)
        return NULL;

    // a sequencia inicial preserva o indice de leitura de cada registro para o desempate
    for (int i = 0; i < quantidade; i++)
        ordem[i] = i;

    // o contexto permite ordenar inteiros sem mover as estruturas nem copiar seus ponteiros
    CriteriosOrdenacao criterios = {registros, campos, qtd_campos};
    qsort_r(ordem, quantidade, sizeof(*ordem), comparar, &criterios);
    return ordem;
}

// ordena as conexoes ativas da entrada pelos campos informados e grava uma copia compactada
// libera os vetores e fecha a saida indicada pelo nome, mas o chamador fecha a entrada
// retorna 1 com a entrada apos o ultimo rrn ou 0 em falha
int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const int *campos, int qtd_campos)
{
    CabecalhoConexoes cab_entrada = ler_cabecalho_conexoes(entrada);
    if (ferror(entrada) || feof(entrada) || cab_entrada.proxRRN < 0)
        return 0;

    // o proximo rrn inclui os removidos e limita quantas conexoes podem estar ativas
    int limite = cab_entrada.proxRRN > 0 ? cab_entrada.proxRRN : 1;
    RegistroConexao *registros = malloc(limite * sizeof(RegistroConexao));
    if (registros == NULL)
        return 0;

    int qtd = 0;
    int sucesso = 1;
    RegistroConexao reg;
    // percorre todos os rrns mas guarda no vetor apenas os registros ativos
    for (int rrn = 0; rrn < cab_entrada.proxRRN; rrn++)
    {
        if (!ler_conexao(entrada, &reg) || (reg.removido != '0' && reg.removido != '1'))
        {
            sucesso = 0;
            break;
        }
        if (reg.removido == '0')
        {
            // a copia compactada comeca com a pilha vazia e sem elos para os rrns antigos
            reg.encadeamento = -1;
            registros[qtd++] = reg;
        }
    }

    int *ordem = NULL;
    if (sucesso)
        ordem = ordenar_posicoes(registros, qtd, campos, qtd_campos, comparar_conexoes);

    // so abre a saida depois de carregar e ordenar a entrada para evitar perda de dados em erro
    FILE *saida = ordem != NULL ? fopen(nome_saida, "wb") : NULL;
    if (saida != NULL)
    {
        CabecalhoConexoes cab_saida = {'0', -1, 0, 0, 0};
        escrever_cabecalho_conexoes(saida, &cab_saida);
        // a nova sequencia de rrns nao tem lacunas e os contadores acompanham a gravacao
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

// ordena os pops ativos pelos campos informados e grava a saida sem blocos livres nem sobras
// libera os nomes e os vetores e fecha a saida, deixando a entrada para o chamador fechar
// retorna 1 com a entrada no endereco final indicado pelo cabecalho ou 0 em falha
int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const int *campos, int qtd_campos)
{
    CabecalhoPoPs cab_entrada = ler_cabecalho(entrada);
    if (ferror(entrada) || feof(entrada) || cab_entrada.nroPoPs < 0 ||
        cab_entrada.proxByteOffset < TAM_CABECALHO)
        return 0;

    // so os pops ativos precisam de espaco no vetor, mesmo que o arquivo contenha removidos
    int limite = cab_entrada.nroPoPs > 0 ? cab_entrada.nroPoPs : 1;
    RegistroPoP *registros = malloc(limite * sizeof(RegistroPoP));
    if (registros == NULL)
        return 0;

    int qtd = 0;
    int sucesso = 1;
    int64_t pos = TAM_CABECALHO;
    RegistroPoP reg;
    while (pos < cab_entrada.proxByteOffset)
    {
        // verifica se o bloco inteiro cabe entre o cursor e o fim indicado pelo cabecalho
        if (!ler_registro(entrada, &reg) || reg.tamanhoRegistro < TAM_MINIMO_REGISTRO ||
            reg.tamanhoRegistro > cab_entrada.proxByteOffset - pos)
        {
            liberar_registro(&reg);
            sucesso = 0;
            break;
        }
        // avanca pelo tamanho original antes de descontar a sobra ou descartar um removido
        pos += reg.tamanhoRegistro;

        if (reg.removido == '1')
            continue;
        if (reg.removido != '0' || qtd == cab_entrada.nroPoPs)
        {
            liberar_registro(&reg);
            sucesso = 0;
            break;
        }

        // a copia precisa apenas da parte fixa, dos nomes e dos dois delimitadores
        reg.encadeamentoLista = -1;
        reg.tamanhoRegistro = TAM_MINIMO_REGISTRO + strlen(reg.nomePoPs) + strlen(reg.nomePais);
        // o vetor assume os ponteiros dos nomes alocados na leitura deste pop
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
        // o primeiro pop comeca apos o cabecalho e os demais seguem os tamanhos compactados
        cab_saida.proxByteOffset = TAM_CABECALHO;
        for (int i = 0; i < qtd; i++)
        {
            const RegistroPoP *atual = &registros[ordem[i]];
            escrever_registro(saida, atual);
            cab_saida.proxByteOffset += atual->tamanhoRegistro;
            cab_saida.nroPoPs++;
        }
        // o cabecalho final guarda o novo fim do arquivo sem os espacos descartados
        cab_saida.status = '1';
        escrever_cabecalho(saida, &cab_saida);
        sucesso = !ferror(saida);
        if (fclose(saida) != 0)
            sucesso = 0;
    }
    else
        sucesso = 0;

    // se a carga falhou no meio, so as primeiras posicoes preenchidas possuem nomes alocados
    for (int i = 0; i < qtd; i++)
        liberar_registro(&registros[i]);
    free(ordem);
    free(registros);
    return sucesso;
}
