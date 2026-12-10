#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "escrita.h"
#include "leitura.h"
#include "ordenacao.h"

// devolve negativo se o primeiro inteiro vem antes; nulo (-1) fica depois dos validos.
static int comparar_inteiros(int primeiro, int segundo)
{
    int primeiro_nulo = (primeiro == -1);
    int segundo_nulo = (segundo == -1);
    if (primeiro_nulo != segundo_nulo)
        return primeiro_nulo ? 1 : -1;
    if (primeiro_nulo)
        return 0;
    return (primeiro > segundo) - (primeiro < segundo);
}

// compara a unidade de medida; o marcador de nulo ($) fica depois dos valores preenchidos.
static int comparar_unidade(char primeiro, char segundo)
{
    int primeiro_nulo = (primeiro == '$');
    int segundo_nulo = (segundo == '$');
    if (primeiro_nulo != segundo_nulo)
        return primeiro_nulo ? 1 : -1;
    if (primeiro_nulo)
        return 0;
    unsigned char a = (unsigned char)primeiro;
    unsigned char b = (unsigned char)segundo;
    return (a > b) - (a < b);
}

// compara campos de texto variavel; texto vazio representa nulo e fica por ultimo.
static int comparar_strings(const char *primeiro, const char *segundo)
{
    int primeiro_nulo = (primeiro[0] == '\0');
    int segundo_nulo = (segundo[0] == '\0');
    if (primeiro_nulo != segundo_nulo)
        return primeiro_nulo ? 1 : -1;
    if (primeiro_nulo)
        return 0;
    return strcmp(primeiro, segundo);
}

// compara siglas de dois caracteres; a marca de lixo ($) representa nulo e vai para o fim.
static int comparar_siglas(const char *primeiro, const char *segundo)
{
    int primeiro_nulo = (primeiro[0] == '$');
    int segundo_nulo = (segundo[0] == '$');
    if (primeiro_nulo != segundo_nulo)
        return primeiro_nulo ? 1 : -1;
    if (primeiro_nulo)
        return 0;
    return strcmp(primeiro, segundo);
}

// identifica qual campo de ordenacao corresponde ao nome informado para o tipo de arquivo.
// devolve CAMPO_ORDENACAO_INVALIDO se o campo nao existir naquele formato.
static CampoOrdenacao identificar_campo_ordenacao(int tipo_arquivo, const char *nome_campo)
{
    if (tipo_arquivo == 1)
    {
        if (strcmp(nome_campo, "idPoPs") == 0)
            return CAMPO_ORDENACAO_ID_POPS;
        if (strcmp(nome_campo, "idPoPsConectado") == 0)
            return CAMPO_ORDENACAO_ID_POPS_CONECTADO;
        if (strcmp(nome_campo, "velocidade") == 0)
            return CAMPO_ORDENACAO_VELOCIDADE;
        if (strcmp(nome_campo, "unidadeMedida") == 0)
            return CAMPO_ORDENACAO_UNIDADE_MEDIDA;
    }
    else if (tipo_arquivo == 2)
    {
        if (strcmp(nome_campo, "idPoPs") == 0)
            return CAMPO_ORDENACAO_ID_POPS;
        if (strcmp(nome_campo, "nomePoPs") == 0)
            return CAMPO_ORDENACAO_NOME_POPS;
        if (strcmp(nome_campo, "nomePais") == 0)
            return CAMPO_ORDENACAO_NOME_PAIS;
        if (strcmp(nome_campo, "siglaPais") == 0)
            return CAMPO_ORDENACAO_SIGLA_PAIS;
    }
    return CAMPO_ORDENACAO_INVALIDO;
}

// le os pares ordem/campo da entrada e monta o vetor na prioridade de ordenacao.
// devolve o vetor alocado (o chamador libera) ou null se algum parametro for invalido.
CampoOrdenacao *ler_campos_ordenacao(int tipo_arquivo, int qtd_campos)
{
    if ((tipo_arquivo != 1 && tipo_arquivo != 2) || qtd_campos <= 0)
        return NULL;

    CampoOrdenacao *campos = malloc(qtd_campos * sizeof(CampoOrdenacao));
    if (campos == NULL)
        return NULL;

    for (int i = 0; i < qtd_campos; i++)
        campos[i] = CAMPO_ORDENACAO_INVALIDO;

    for (int i = 0; i < qtd_campos; i++)
    {
        int ordem;
        char nome_campo[32];
        if (scanf("%d %31s", &ordem, nome_campo) != 2)
        {
            free(campos);
            return NULL;
        }
        CampoOrdenacao campo = identificar_campo_ordenacao(tipo_arquivo, nome_campo);
        // cada posicao de 1 a n deve receber exatamente um campo valido do formato
        if (ordem < 1 || ordem > qtd_campos || campo == CAMPO_ORDENACAO_INVALIDO ||
            campos[ordem - 1] != CAMPO_ORDENACAO_INVALIDO)
        {
            free(campos);
            return NULL;
        }
        campos[ordem - 1] = campo;
    }

    return campos;
}

// compara duas conexoes de acordo com um unico campo selecionado.
static int comparar_campo_conexao(const RegistroConexao *a, const RegistroConexao *b,
                                  CampoOrdenacao campo)
{
    switch (campo)
    {
        case CAMPO_ORDENACAO_ID_POPS:
            return comparar_inteiros(a->idPoPs, b->idPoPs);
        case CAMPO_ORDENACAO_ID_POPS_CONECTADO:
            return comparar_inteiros(a->idPoPsConectado, b->idPoPsConectado);
        case CAMPO_ORDENACAO_VELOCIDADE:
            return comparar_inteiros(a->velocidade, b->velocidade);
        case CAMPO_ORDENACAO_UNIDADE_MEDIDA:
            return comparar_unidade(a->unidade_medida, b->unidade_medida);
        default:
            return 0;
    }
}

// compara duas conexoes percorrendo os criterios na ordem de prioridade.
// passa ao proximo campo somente quando o anterior empatar.
static int comparar_conexoes(const RegistroConexao *a, const RegistroConexao *b,
                             const CampoOrdenacao *campos, int qtd_campos)
{
    for (int i = 0; i < qtd_campos; i++)
    {
        int resultado = comparar_campo_conexao(a, b, campos[i]);
        if (resultado != 0)
            return resultado;
    }
    return 0;
}

// intercala as duas metades ja ordenadas de conexoes e copia o trecho de volta ao vetor.
static void intercalar_conexoes(RegistroConexao *registros, RegistroConexao *auxiliar,
                                int inicio, int meio, int fim,
                                const CampoOrdenacao *campos, int qtd_campos)
{
    int esquerda = inicio;
    int direita = meio + 1;
    int destino = inicio;

    while (esquerda <= meio && direita <= fim)
    {
        // em empate, escolhe a metade esquerda para preservar a ordem original
        if (comparar_conexoes(&registros[esquerda], &registros[direita], campos, qtd_campos) <= 0)
            auxiliar[destino++] = registros[esquerda++];
        else
            auxiliar[destino++] = registros[direita++];
    }

    while (esquerda <= meio)
        auxiliar[destino++] = registros[esquerda++];
    while (direita <= fim)
        auxiliar[destino++] = registros[direita++];

    for (int i = inicio; i <= fim; i++)
        registros[i] = auxiliar[i];
}

// divide o intervalo ao meio recursivamente e intercala as metades ordenadas de conexoes.
static void merge_sort_conexoes(RegistroConexao *registros, RegistroConexao *auxiliar,
                                int inicio, int fim,
                                const CampoOrdenacao *campos, int qtd_campos)
{
    if (inicio >= fim)
        return;

    int meio = inicio + (fim - inicio) / 2;
    merge_sort_conexoes(registros, auxiliar, inicio, meio, campos, qtd_campos);
    merge_sort_conexoes(registros, auxiliar, meio + 1, fim, campos, qtd_campos);
    intercalar_conexoes(registros, auxiliar, inicio, meio, fim, campos, qtd_campos);
}

// compara dois pops de acordo com um unico campo selecionado.
static int comparar_campo_pop(const RegistroPoP *a, const RegistroPoP *b,
                              CampoOrdenacao campo)
{
    switch (campo)
    {
        case CAMPO_ORDENACAO_ID_POPS:
            return comparar_inteiros(a->idPoPs, b->idPoPs);
        case CAMPO_ORDENACAO_NOME_POPS:
            return comparar_strings(a->nomePoPs, b->nomePoPs);
        case CAMPO_ORDENACAO_NOME_PAIS:
            return comparar_strings(a->nomePais, b->nomePais);
        case CAMPO_ORDENACAO_SIGLA_PAIS:
            return comparar_siglas(a->siglaPais, b->siglaPais);
        default:
            return 0;
    }
}

// compara dois pops percorrendo os criterios na ordem de prioridade.
// passa ao proximo campo somente quando o anterior empatar.
static int comparar_pops(const RegistroPoP *a, const RegistroPoP *b,
                         const CampoOrdenacao *campos, int qtd_campos)
{
    for (int i = 0; i < qtd_campos; i++)
    {
        int resultado = comparar_campo_pop(a, b, campos[i]);
        if (resultado != 0)
            return resultado;
    }
    return 0;
}

// intercala as duas metades ja ordenadas de pops e copia o trecho de volta ao vetor.
// apenas os ponteiros dos nomes mudam de posicao, mantendo a posse de cada string.
static void intercalar_pops(RegistroPoP *registros, RegistroPoP *auxiliar,
                            int inicio, int meio, int fim,
                            const CampoOrdenacao *campos, int qtd_campos)
{
    int esquerda = inicio;
    int direita = meio + 1;
    int destino = inicio;

    while (esquerda <= meio && direita <= fim)
    {
        if (comparar_pops(&registros[esquerda], &registros[direita], campos, qtd_campos) <= 0)
            auxiliar[destino++] = registros[esquerda++];
        else
            auxiliar[destino++] = registros[direita++];
    }

    while (esquerda <= meio)
        auxiliar[destino++] = registros[esquerda++];
    while (direita <= fim)
        auxiliar[destino++] = registros[direita++];

    for (int i = inicio; i <= fim; i++)
        registros[i] = auxiliar[i];
}

// divide o intervalo ao meio recursivamente e intercala as metades ordenadas de pops.
static void merge_sort_pops(RegistroPoP *registros, RegistroPoP *auxiliar,
                            int inicio, int fim,
                            const CampoOrdenacao *campos, int qtd_campos)
{
    if (inicio >= fim)
        return;

    int meio = inicio + (fim - inicio) / 2;
    merge_sort_pops(registros, auxiliar, inicio, meio, campos, qtd_campos);
    merge_sort_pops(registros, auxiliar, meio + 1, fim, campos, qtd_campos);
    intercalar_pops(registros, auxiliar, inicio, meio, fim, campos, qtd_campos);
}

// libera os nomes alocados em todos os pops carregados e descarta o vetor.
static void liberar_vetor_pops(RegistroPoP *registros, int quantidade)
{
    for (int i = 0; i < quantidade; i++)
        liberar_registro(&registros[i]);
    free(registros);
}

// carrega as conexoes ativas em memoria, ordena com merge sort e grava o novo binario sem removidos.
// devolve 1 em sucesso ou 0 em erro de leitura, memoria ou escrita.
int ordenar_arquivo_conexoes(FILE *entrada, const char *nome_saida,
                             const CampoOrdenacao *campos, int qtd_campos)
{
    CabecalhoConexoes cab_entrada = ler_cabecalho_conexoes(entrada);
    if (ferror(entrada) || cab_entrada.proxRRN < 0)
        return 0;

    int capacidade = cab_entrada.proxRRN > 0 ? cab_entrada.proxRRN : 1;
    RegistroConexao *registros = malloc(capacidade * sizeof(RegistroConexao));
    if (registros == NULL)
        return 0;

    int quantidade = 0;
    RegistroConexao registro;
    // ler_cabecalho_conexoes deixa o cursor no primeiro registro de dados
    while (ler_conexao(entrada, &registro))
    {
        if (registro.removido == '1')
            continue;
        if (registro.removido != '0')
        {
            free(registros);
            return 0;
        }
        if (quantidade == capacidade)
        {
            int nova_capacidade = capacidade * 2;
            RegistroConexao *novo = realloc(registros, nova_capacidade * sizeof(RegistroConexao));
            if (novo == NULL)
            {
                free(registros);
                return 0;
            }
            registros = novo;
            capacidade = nova_capacidade;
        }
        registro.removido = '0';
        registro.encadeamento = -1;
        registros[quantidade++] = registro;
    }

    if (ferror(entrada))
    {
        free(registros);
        return 0;
    }

    if (quantidade > 1)
    {
        RegistroConexao *auxiliar = malloc(quantidade * sizeof(RegistroConexao));
        if (auxiliar == NULL)
        {
            free(registros);
            return 0;
        }
        merge_sort_conexoes(registros, auxiliar, 0, quantidade - 1, campos, qtd_campos);
        free(auxiliar);
    }

    FILE *saida = fopen(nome_saida, "wb");
    if (saida == NULL)
    {
        free(registros);
        return 0;
    }

    // o arquivo ordenado nasce sem removidos, com a pilha vazia
    CabecalhoConexoes cab_saida = {'0', -1, 0, 0, 0};
    escrever_cabecalho_conexoes(saida, &cab_saida);

    for (int i = 0; i < quantidade; i++)
    {
        escrever_conexao(saida, &registros[i]);
        cab_saida.proxRRN++;
        cab_saida.nroPares++;
    }

    // altera o status em memoria antes de gravar o cabecalho final uma unica vez
    cab_saida.status = '1';
    escrever_cabecalho_conexoes(saida, &cab_saida);

    int sucesso = !ferror(saida);
    if (fclose(saida) != 0)
        sucesso = 0;
    free(registros);
    return sucesso;
}

// carrega os pops ativos em memoria, ordena com merge sort e grava o novo binario sem removidos nem sobra.
// devolve 1 em sucesso ou 0 em erro de leitura, memoria ou escrita.
int ordenar_arquivo_pops(FILE *entrada, const char *nome_saida,
                         const CampoOrdenacao *campos, int qtd_campos)
{
    CabecalhoPoPs cab_entrada = ler_cabecalho(entrada);
    if (ferror(entrada) || cab_entrada.nroPoPs < 0 || cab_entrada.proxByteOffset < TAM_CABECALHO)
        return 0;

    int capacidade = cab_entrada.nroPoPs > 0 ? cab_entrada.nroPoPs : 1;
    RegistroPoP *registros = malloc(capacidade * sizeof(RegistroPoP));
    if (registros == NULL)
        return 0;

    int quantidade = 0;
    int64_t posicao = TAM_CABECALHO;
    RegistroPoP registro;
    // ler_cabecalho deixa o cursor no byte 25, onde comecam os registros
    while (posicao < cab_entrada.proxByteOffset)
    {
        if (!ler_registro(entrada, &registro))
        {
            liberar_vetor_pops(registros, quantidade);
            return 0;
        }
        if (registro.tamanhoRegistro < TAM_MINIMO_REGISTRO ||
            registro.tamanhoRegistro > cab_entrada.proxByteOffset - posicao)
        {
            liberar_registro(&registro);
            liberar_vetor_pops(registros, quantidade);
            return 0;
        }
        posicao += registro.tamanhoRegistro;

        if (registro.removido == '1')
            continue;
        if (registro.removido != '0')
        {
            liberar_registro(&registro);
            liberar_vetor_pops(registros, quantidade);
            return 0;
        }
        if (quantidade == capacidade)
        {
            int nova_capacidade = capacidade * 2;
            RegistroPoP *novo = realloc(registros, nova_capacidade * sizeof(RegistroPoP));
            if (novo == NULL)
            {
                liberar_registro(&registro);
                liberar_vetor_pops(registros, quantidade);
                return 0;
            }
            registros = novo;
            capacidade = nova_capacidade;
        }

        // recalcula o tamanho exato, retirando eventual lixo de espacos reaproveitados
        registro.removido = '0';
        registro.encadeamentoLista = -1;
        registro.tamanhoRegistro = TAM_MINIMO_REGISTRO +
                                   (int)strlen(registro.nomePoPs) +
                                   (int)strlen(registro.nomePais);
        registros[quantidade++] = registro;
    }

    if (ferror(entrada))
    {
        liberar_vetor_pops(registros, quantidade);
        return 0;
    }

    if (quantidade > 1)
    {
        RegistroPoP *auxiliar = malloc(quantidade * sizeof(RegistroPoP));
        if (auxiliar == NULL)
        {
            liberar_vetor_pops(registros, quantidade);
            return 0;
        }
        merge_sort_pops(registros, auxiliar, 0, quantidade - 1, campos, qtd_campos);
        free(auxiliar);
    }

    FILE *saida = fopen(nome_saida, "wb");
    if (saida == NULL)
    {
        liberar_vetor_pops(registros, quantidade);
        return 0;
    }

    // reserva os 25 bytes iniciais antes de gravar os registros ordenados
    CabecalhoPoPs cab_saida = {'0', -1, 0, 0, 0};
    escrever_cabecalho(saida, &cab_saida);
    cab_saida.proxByteOffset = TAM_CABECALHO;

    for (int i = 0; i < quantidade; i++)
    {
        escrever_registro(saida, &registros[i]);
        cab_saida.proxByteOffset += registros[i].tamanhoRegistro;
        cab_saida.nroPoPs++;
    }

    cab_saida.status = '1';
    escrever_cabecalho(saida, &cab_saida);

    int sucesso = !ferror(saida);
    if (fclose(saida) != 0)
        sucesso = 0;
    liberar_vetor_pops(registros, quantidade);
    return sucesso;
}
