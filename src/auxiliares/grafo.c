#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "grafo.h"
#include "leitura.h"

#define MBPS_POR_GBPS 1024.0

// As posições no vetor seguem a ordem dos IDs, que podem não ser consecutivos.
typedef struct Aresta
{
    int vizinho; // Posição do vizinho no vetor de vértices.
    double velocidade_gbps; // -1 quando falta a velocidade ou a unidade.
    struct Aresta *proxima;
} Aresta;

typedef struct
{
    int idPoPs;
    char *nomePoPs;
    char *nomePais;
    char siglaPais[3];
    Aresta *vizinhos;
} Vertice;

struct Grafo
{
    Vertice *vertices;
    int quantidade;
};

// Se a carga falhar no meio do arquivo, grafo->quantidade só inclui
// os vértices que já receberam os nomes lidos do cadastro.
void liberar_grafo(Grafo *grafo)
{
    if (grafo == NULL)
        return;

    for (int i = 0; i < grafo->quantidade; i++)
    {
        Vertice *vertice = &grafo->vertices[i];
        Aresta *aresta = vertice->vizinhos;
        while (aresta != NULL)
        {
            Aresta *proxima = aresta->proxima;
            free(aresta);
            aresta = proxima;
        }
        free(vertice->nomePoPs);
        free(vertice->nomePais);
    }
    free(grafo->vertices);
    free(grafo);
}

/**
 * Confere se o último byte previsto no cabeçalho existe. Um fseek sobre um
 * registro removido pode passar do fim do arquivo sem indicar erro. Em caso
 * de sucesso, o cursor fica no início dos dados.
 */
static int conferir_tamanho(FILE *arquivo, int cabecalho, int64_t fim)
{
    if (fim == cabecalho)
        return 1;
    return fim > cabecalho && fim - 1 <= LONG_MAX &&
           fseek(arquivo, (long)(fim - 1), SEEK_SET) == 0 && fgetc(arquivo) != EOF &&
           fseek(arquivo, cabecalho, SEEK_SET) == 0;
}

/**
 * Carrega os PoPs ativos em ordem estritamente crescente de ID. Essa ordem
 * permite buscar vértices por ID e ordenar vizinhos pela posição no vetor.
 * Em caso de erro, retorna 0 e deixa o grafo parcial para liberar_grafo().
 */
static int carregar_vertices(FILE *arquivo, Grafo *grafo)
{
    CabecalhoPoPs cab = ler_cabecalho(arquivo);
    if (ferror(arquivo) || feof(arquivo) || cab.status != '1' ||
        cab.nroPoPs < 0 || cab.proxByteOffset < TAM_CABECALHO ||
        cab.nroPoPs > (cab.proxByteOffset - TAM_CABECALHO) / TAM_MINIMO_REGISTRO ||
        !conferir_tamanho(arquivo, TAM_CABECALHO, cab.proxByteOffset))
        return 0;

    if (cab.nroPoPs > 0)
    {
        grafo->vertices = calloc(cab.nroPoPs, sizeof(Vertice));
        if (grafo->vertices == NULL)
            return 0;
    }

    int64_t posicao = TAM_CABECALHO;
    while (posicao < cab.proxByteOffset)
    {
        RegistroPoP registro;
        if (!ler_registro(arquivo, &registro))
            return 0;
        if (registro.tamanhoRegistro < TAM_MINIMO_REGISTRO ||
            registro.tamanhoRegistro > cab.proxByteOffset - posicao)
        {
            liberar_registro(&registro);
            return 0;
        }
        posicao += registro.tamanhoRegistro;
        if (registro.removido == '1')
            continue;
        if (registro.removido != '0' || grafo->quantidade == cab.nroPoPs ||
            (grafo->quantidade > 0 && grafo->vertices[grafo->quantidade - 1].idPoPs >= registro.idPoPs))
        {
            liberar_registro(&registro);
            return 0;
        }

        // Os nomes passam a pertencer ao vértice, inclusive se a carga falhar adiante.
        Vertice *vertice = &grafo->vertices[grafo->quantidade++];
        vertice->idPoPs = registro.idPoPs;
        vertice->nomePoPs = registro.nomePoPs;
        vertice->nomePais = registro.nomePais;
        memcpy(vertice->siglaPais, registro.siglaPais, sizeof(vertice->siglaPais));
    }
    return grafo->quantidade == cab.nroPoPs;
}

/** Localiza o ID por busca binária e retorna sua posição no vetor ou -1. */
static int buscar_vertice(const Grafo *grafo, int id)
{
    int inicio = 0, fim = grafo->quantidade - 1;
    while (inicio <= fim)
    {
        int meio = inicio + (fim - inicio) / 2;
        int atual = grafo->vertices[meio].idPoPs;
        if (atual == id)
            return meio;
        if (atual < id)
            inicio = meio + 1;
        else
            fim = meio - 1;
    }
    return -1;
}

/**
 * Insere o vizinho em ordem crescente. Se o par já existe, preserva o peso
 * da primeira ocorrência. Só retorna 0 se faltar memória.
 */
static int inserir_vizinho(Vertice *vertice, int vizinho, double velocidade_gbps)
{
    Aresta **lugar = &vertice->vizinhos;
    while (*lugar != NULL && (*lugar)->vizinho < vizinho)
        lugar = &(*lugar)->proxima;
    if (*lugar != NULL && (*lugar)->vizinho == vizinho)
        return 1;

    Aresta *nova = malloc(sizeof(*nova));
    if (nova == NULL)
        return 0;
    nova->vizinho = vizinho;
    nova->velocidade_gbps = velocidade_gbps;
    nova->proxima = *lugar;
    *lugar = nova;
    return 1;
}

/**
 * Inclui as ligações entre PoPs ativos. Uma conexão sem peso ainda participa
 * da contagem de ciclos. Retorna 0 em caso de arquivo inválido, falha de
 * leitura ou falta de memória.
 */
static int carregar_arestas(FILE *arquivo, Grafo *grafo)
{
    CabecalhoConexoes cab = ler_cabecalho_conexoes(arquivo);
    if (ferror(arquivo) || feof(arquivo) || cab.status != '1' || cab.proxRRN < 0)
        return 0;
    int64_t fim = TAM_CABECALHO_CONEXOES + (int64_t)cab.proxRRN * TAM_REGISTRO_CONEXAO;
    if (!conferir_tamanho(arquivo, TAM_CABECALHO_CONEXOES, fim))
        return 0;

    for (int rrn = 0; rrn < cab.proxRRN; rrn++)
    {
        RegistroConexao registro;
        if (!ler_conexao(arquivo, &registro) || ferror(arquivo) || feof(arquivo))
            return 0;
        if (registro.removido == '1')
            continue;
        if (registro.removido != '0')
            return 0;
        int origem = buscar_vertice(grafo, registro.idPoPs);
        int destino = buscar_vertice(grafo, registro.idPoPsConectado);
        if (origem < 0 || destino < 0)
            continue;

        double peso = -1;
        if (registro.velocidade != -1 && registro.unidade_medida != '$')
        {
            if (registro.unidade_medida == 'M')
                peso = registro.velocidade / MBPS_POR_GBPS;
            else if (registro.unidade_medida == 'G')
                peso = registro.velocidade;
            else
                return 0;
        }
        // Uma ligação pertence às duas listas. Para um laço, basta uma entrada.
        if (!inserir_vizinho(&grafo->vertices[origem], destino, peso) ||
            (origem != destino && !inserir_vizinho(&grafo->vertices[destino], origem, peso)))
            return 0;
    }
    return 1;
}

// Os dois arquivos podem ser fechados assim que a carga termina.
Grafo *carregar_grafo(FILE *pops, FILE *conexoes)
{
    Grafo *grafo = calloc(1, sizeof(*grafo));
    if (grafo != NULL && carregar_vertices(pops, grafo) && carregar_arestas(conexoes, grafo))
        return grafo;
    liberar_grafo(grafo);
    return NULL;
}

// Um PoP isolado continua disponível para as consultas, mas não gera uma linha.
void imprimir_adjacencias(const Grafo *grafo)
{
    for (int i = 0; i < grafo->quantidade; i++)
    {
        const Vertice *vertice = &grafo->vertices[i];
        if (vertice->vizinhos == NULL)
            continue;
        printf("%d %s %s %s", vertice->idPoPs,
               vertice->nomePoPs[0] ? vertice->nomePoPs : "NULO",
               vertice->nomePais[0] ? vertice->nomePais : "NULO",
               vertice->siglaPais[0] == '$' ? "NULO" : vertice->siglaPais);
        for (const Aresta *a = vertice->vizinhos; a != NULL; a = a->proxima)
        {
            printf(" %d ", grafo->vertices[a->vizinho].idPoPs);
            if (a->velocidade_gbps == -1)
                printf("NULO");
            else
                printf("%.0f Mbps", a->velocidade_gbps * MBPS_POR_GBPS);
        }
        putchar('\n');
    }
}

/**
 * Uma posição da pilha de busca. Ao voltar de um vizinho, a busca continua
 * na próxima aresta do vértice atual.
 */
typedef struct
{
    int vertice;
    const Aresta *proxima;
} Passo;

/**
 * Enumera ciclos simples por busca em profundidade. Um vértice só fica marcado
 * enquanto pertence ao caminho atual, pois pode fazer parte de outros ciclos.
 *
 * Para não contar rotações do mesmo ciclo, a origem deve ser o menor ID do
 * percurso. Dos dois sentidos, só conta aquele em que o primeiro vizinho é
 * menor que o último. A volta pela mesma aresta falha nesse teste. Um laço
 * fecha o ciclo na própria origem e conta uma vez.
 */
int contar_ciclos(const Grafo *grafo, uint64_t *quantidade)
{
    *quantidade = 0;
    if (grafo->quantidade == 0)
        return 1;
    char *no_caminho = calloc(grafo->quantidade, sizeof(*no_caminho));
    Passo *caminho = calloc(grafo->quantidade, sizeof(*caminho));
    int sucesso = no_caminho != NULL && caminho != NULL;

    for (int origem = 0; sucesso && origem < grafo->quantidade; origem++)
    {
        int nivel = 0;
        caminho[0] = (Passo){origem, grafo->vertices[origem].vizinhos};
        no_caminho[origem] = 1;
        while (nivel >= 0)
        {
            Passo *atual = &caminho[nivel];
            const Aresta *aresta = atual->proxima;
            if (aresta == NULL)
            {
                no_caminho[atual->vertice] = 0;
                nivel--;
                continue;
            }

            atual->proxima = aresta->proxima;
            int vizinho = aresta->vizinho;
            if (vizinho == origem && (nivel == 0 || caminho[1].vertice < atual->vertice))
            {
                if (*quantidade == UINT64_MAX)
                {
                    sucesso = 0;
                    break;
                }
                (*quantidade)++;
            }
            // Começar pelo último vizinho não deixaria um vizinho maior para fechar o ciclo.
            else if (vizinho > origem && !no_caminho[vizinho] && (nivel > 0 || aresta->proxima != NULL))
            {
                no_caminho[vizinho] = 1;
                caminho[++nivel] = (Passo){vizinho, grafo->vertices[vizinho].vizinhos};
            }
        }
    }
    free(caminho);
    free(no_caminho);
    return sucesso;
}

/**
 * O arco inverso permite devolver capacidade ao sentido oposto durante
 * uma atualização de fluxo. As capacidades residuais estão em Mbps.
 */
typedef struct ArcoResidual
{
    int destino;
    int64_t capacidade;
    struct ArcoResidual *inverso;
    struct ArcoResidual *proximo;
} ArcoResidual;

typedef struct
{
    ArcoResidual *vizinhos;
    ArcoResidual *entrada; // Arco que descobriu o vértice na busca em largura.
} VerticeResidual;

/**
 * Conta uma vez cada ligação com peso conhecido entre vértices distintos.
 * Uma ligação de capacidade zero ainda serve para testar se existe caminho.
 */
static size_t contar_ligacoes_conhecidas(const Grafo *grafo)
{
    size_t quantidade = 0;
    for (int i = 0; i < grafo->quantidade; i++)
        for (const Aresta *a = grafo->vertices[i].vizinhos; a != NULL; a = a->proxima)
            if (i < a->vizinho && a->velocidade_gbps >= 0)
                quantidade++;
    return quantidade;
}

/**
 * Monta uma rede residual para uma consulta. Cada ligação ocupa dois arcos
 * nos vetores do chamador, ambos com a capacidade inicial da ligação em Mbps.
 */
static void montar_rede_residual(const Grafo *grafo, VerticeResidual *rede, ArcoResidual *arcos)
{
    for (int i = 0; i < grafo->quantidade; i++)
    {
        for (const Aresta *a = grafo->vertices[i].vizinhos; a != NULL; a = a->proxima)
        {
            int j = a->vizinho;
            if (i >= j || a->velocidade_gbps < 0)
                continue;

            int64_t capacidade = (int64_t)(a->velocidade_gbps * MBPS_POR_GBPS);
            ArcoResidual *ida = arcos++;
            ArcoResidual *volta = arcos++;
            *ida = (ArcoResidual){j, capacidade, volta, rede[i].vizinhos};
            *volta = (ArcoResidual){i, capacidade, ida, rede[j].vizinhos};
            rede[i].vizinhos = ida;
            rede[j].vizinhos = volta;
        }
    }
}

/**
 * Busca em largura pelos arcos com capacidade residual acima ou igual ao
 * limite informado. Com limite 1, só entram arcos de capacidade positiva.
 * Se alcançar o destino, retorna 1 e deixa o caminho nos arcos de entrada.
 * A fila precisa de uma posição por vértice.
 */
static int buscar_caminho_residual(VerticeResidual *rede, int n, int *fila,
                                  int origem, int destino, int minimo)
{
    for (int i = 0; i < n; i++)
        rede[i].entrada = NULL;

    int inicio = 0, fim = 0;
    fila[fim++] = origem;
    while (inicio < fim)
    {
        int atual = fila[inicio++];
        for (ArcoResidual *a = rede[atual].vizinhos; a != NULL; a = a->proximo)
        {
            int vizinho = a->destino;
            if (a->capacidade < minimo || vizinho == origem || rede[vizinho].entrada != NULL)
                continue;
            rede[vizinho].entrada = a;
            if (vizinho == destino)
                return 1;
            fila[fim++] = vizinho;
        }
    }
    return 0;
}

/**
 * Edmonds–Karp. Aumenta o fluxo até esgotar os caminhos com capacidade
 * positiva. Retorna 0 se a soma exceder INT64_MAX.
 */
static int edmonds_karp(VerticeResidual *rede, int n, int *fila,
                        int origem, int destino, int64_t *fluxo)
{
    *fluxo = 0;
    while (buscar_caminho_residual(rede, n, fila, origem, destino, 1))
    {
        // O arco de menor capacidade residual limita o aumento deste caminho.
        int64_t aumento = INT64_MAX;
        for (int v = destino; v != origem; v = rede[v].entrada->inverso->destino)
            if (rede[v].entrada->capacidade < aumento)
                aumento = rede[v].entrada->capacidade;

        if (*fluxo > INT64_MAX - aumento)
            return 0;
        *fluxo += aumento;

        // O arco inverso permite desfazer parte do fluxo e redirecioná-lo
        // se uma busca posterior encontrar outro caminho.
        for (int v = destino; v != origem; )
        {
            ArcoResidual *a = rede[v].entrada;
            a->capacidade -= aumento;
            a->inverso->capacidade += aumento;
            v = a->inverso->destino;
        }
    }

    // Com mínimo zero, a busca distingue fluxo nulo de ausência de caminho.
    if (*fluxo == 0 && !buscar_caminho_residual(rede, n, fila, origem, destino, 0))
        *fluxo = -1;
    return 1;
}

// A rede residual é exclusiva desta consulta. Alterá-la preserva o grafo
// original para os próximos pares de origem e destino.
int calcular_fluxo_maximo(const Grafo *grafo, int id_origem, int id_destino, int64_t *fluxo)
{
    int origem = buscar_vertice(grafo, id_origem);
    int destino = buscar_vertice(grafo, id_destino);
    *fluxo = -1;
    if (origem < 0 || destino < 0 || origem == destino)
        return 1;

    size_t ligacoes = contar_ligacoes_conhecidas(grafo);
    if (ligacoes == 0)
        return 1;

    int n = grafo->quantidade;
    VerticeResidual *rede = calloc(n, sizeof(*rede));
    ArcoResidual *arcos = calloc(ligacoes, 2 * sizeof(*arcos));
    int *fila = calloc(n, sizeof(*fila));
    int sucesso = rede != NULL && arcos != NULL && fila != NULL;
    if (sucesso)
    {
        montar_rede_residual(grafo, rede, arcos);
        sucesso = edmonds_karp(rede, n, fila, origem, destino, fluxo);
    }
    free(fila);
    free(arcos);
    free(rede);
    return sucesso;
}

/**
 * Dijkstra com seleção linear do próximo vértice. dist[i] guarda a menor
 * soma de velocidades em Gbps desde o vértice inicial, ou -1 se i for inacessível.
 * Retorna 0 se faltar memória para as marcas de visita.
 */
static int dijkstra(const Grafo *grafo, int inicio, double *dist)
{
    int n = grafo->quantidade;
    char *visitado = calloc(n, sizeof(char));
    if (visitado == NULL)
        return 0;

    for (int i = 0; i < n; i++)
        dist[i] = -1.0;
    dist[inicio] = 0.0;

    for (int passo = 0; passo < n; passo++)
    {
        // O vértice alcançável de menor distância já tem seu custo definitivo.
        int atual = -1;
        for (int i = 0; i < n; i++)
        {
            if (!visitado[i] && dist[i] >= 0.0 &&
                (atual == -1 || dist[i] < dist[atual]))
                atual = i;
        }
        if (atual == -1)
            break;

        visitado[atual] = 1;
        for (const Aresta *a = grafo->vertices[atual].vizinhos; a != NULL; a = a->proxima)
        {
            if (a->velocidade_gbps < 0.0 || visitado[a->vizinho])
                continue;
            double nova_dist = dist[atual] + a->velocidade_gbps;
            if (dist[a->vizinho] < 0.0 || nova_dist < dist[a->vizinho])
                dist[a->vizinho] = nova_dist;
        }
    }

    free(visitado);
    return 1;
}

// Como a rede é não direcionada, a distância da parada até a origem é a mesma
// da origem até a parada. Uma execução de Dijkstra cobre os dois trechos.
int caminho_minimo_com_parada(const Grafo *grafo, int id_origem, int id_destino,
                              int id_parada, double *comprimento)
{
    int origem = buscar_vertice(grafo, id_origem);
    int destino = buscar_vertice(grafo, id_destino);
    int parada = buscar_vertice(grafo, id_parada);
    if (origem < 0 || destino < 0 || parada < 0)
    {
        *comprimento = -1.0;
        return 1;
    }

    double *dist = malloc(grafo->quantidade * sizeof(double));
    if (dist == NULL)
        return 0;

    int sucesso = dijkstra(grafo, parada, dist);
    if (sucesso)
    {
        // A conversão para Mbps ocorre depois da soma dos dois trechos.
        if (dist[origem] < 0.0 || dist[destino] < 0.0)
            *comprimento = -1.0;
        else
            *comprimento = (dist[origem] + dist[destino]) * MBPS_POR_GBPS;
    }

    free(dist);
    return sucesso;
}
