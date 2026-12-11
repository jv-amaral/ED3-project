#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "grafo.h"
#include "leitura.h"

#define MBPS_POR_GBPS 1024.0

typedef struct Aresta
{
    int vizinho; // posicao do vertice que contem o idPoPsConectado
    double velocidade_gbps; // -1 se a velocidade ou a unidade for nula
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

// descarta tambem grafos parcialmente construidos. quantidade inclui apenas os
// vertices que ja receberam os nomes e a lista de adjacencia.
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

// percorre os pops do cabecalho ate proxByteOffset. devolve 1 se carregou todos
// os ativos em ordem. em falha, os vertices ja incluidos continuam no grafo.
static int carregar_vertices(FILE *arquivo, Grafo *grafo)
{
    CabecalhoPoPs cab = ler_cabecalho(arquivo);
    if (ferror(arquivo) || feof(arquivo) || cab.status != '1' ||
        cab.nroPoPs < 0 || cab.proxByteOffset < TAM_CABECALHO)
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

        // cada leitura aloca dois nomes novos. a partir daqui eles pertencem
        // ao vertice e serao liberados por liberar_grafo, inclusive em falha.
        Vertice *vertice = &grafo->vertices[grafo->quantidade++];
        vertice->idPoPs = registro.idPoPs;
        vertice->nomePoPs = registro.nomePoPs;
        vertice->nomePais = registro.nomePais;
        memcpy(vertice->siglaPais, registro.siglaPais, sizeof(vertice->siglaPais));
    }
    return grafo->quantidade == cab.nroPoPs;
}

// procura um id no vetor ordenado em memoria. devolve a posicao ou -1 se ausente.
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

// insere o vizinho na ordem dos ids. o vertice passa a ser dono do novo no.
// o mesmo par de pops representa uma unica ligacao. devolve 0 se faltar memoria.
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

// le do cabecalho ate o ultimo rrn e liga os pares com dois pops ativos.
// devolve 0 em falha de leitura ou insercao. o chamador descarta o grafo parcial.
static int carregar_arestas(FILE *arquivo, Grafo *grafo)
{
    CabecalhoConexoes cab = ler_cabecalho_conexoes(arquivo);
    if (ferror(arquivo) || feof(arquivo) || cab.status != '1' || cab.proxRRN < 0)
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
        // cada extremidade guarda a referencia para a outra. a insercao ordenada
        // vale tambem para o sentido inverso, que pode chegar fora de ordem.
        if (!inserir_vizinho(&grafo->vertices[origem], destino, peso) ||
            (origem != destino && !inserir_vizinho(&grafo->vertices[destino], origem, peso)))
            return 0;
    }
    return 1;
}

// constroi vertices e listas sem reter os arquivos. em sucesso, os cursores
// ficam apos os registros e o chamador recebe a propriedade do grafo.
Grafo *carregar_grafo(FILE *pops, FILE *conexoes)
{
    Grafo *grafo = calloc(1, sizeof(*grafo));
    if (grafo != NULL && carregar_vertices(pops, grafo) && carregar_arestas(conexoes, grafo))
        return grafo;
    liberar_grafo(grafo);
    return NULL;
}

// escreve uma linha por pop com vizinhos, com a grafia do binario e pesos em Mbps.
// a consulta preserva as listas e os vertices isolados do grafo.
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

// cada nivel da busca guarda o vertice e onde retomar a sua lista ao retroceder.
typedef struct
{
    int vertice;
    const Aresta *proxima;
} Passo;

// conta cada ciclo a partir do menor id, nas listas de todas as componentes.
// entre os dois sentidos, aceita aquele cujo primeiro vizinho tem id menor
// que o ultimo. a volta pela mesma aresta fica excluida, pois os dois sao iguais.
// um laco volta diretamente a origem uma unica vez. as marcas sao locais ao
// caminho atual. devolve 0 em falha e libera a memoria auxiliar em ambos os casos.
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
            // partindo pelo ultimo vizinho, nao haveria id maior para fechar o ciclo.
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

// executa dijkstra a partir de inicio usando a soma das velocidades em Gbps.
// dist[i] guarda a menor soma ate o vertice i (-1 indica nao alcancado); devolve 0 se faltar memoria.
static int dijkstra(const Grafo *grafo, int inicio, double *dist)
{
    int n = grafo->quantidade;
    char *visitado = calloc(n, sizeof(char)); // marca vertices ja fechados
    if (visitado == NULL)
        return 0;

    for (int i = 0; i < n; i++)
        dist[i] = -1.0;
    dist[inicio] = 0.0;

    for (int passo = 0; passo < n; passo++)
    {
        // escolhe o vertice nao visitado com menor distancia conhecida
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
        // relaxa todas as arestas com velocidade valida saindo do vertice atual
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

// calcula o menor caminho em Mbps de origem ate destino passando por parada.
// como o grafo e nao direcionado, basta rodar dijkstra uma vez saindo da parada.
int caminho_minimo_com_parada(const Grafo *grafo, int id_origem, int id_destino,
                              int id_parada, double *comprimento)
{
    int origem = buscar_vertice(grafo, id_origem);
    int destino = buscar_vertice(grafo, id_destino);
    int parada = buscar_vertice(grafo, id_parada);
    // se algum dos tres pops nao existir no grafo, nao ha caminho possivel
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
        // soma dist(parada -> origem) + dist(parada -> destino) e converte para Mbps
        if (dist[origem] < 0.0 || dist[destino] < 0.0)
            *comprimento = -1.0;
        else
            *comprimento = (dist[origem] + dist[destino]) * MBPS_POR_GBPS;
    }

    free(dist);
    return sucesso;
}
