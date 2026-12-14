#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "grafo.h"
#include "leitura.h"

#define MBPS_POR_GBPS 1024.0

typedef struct Aresta
{
    int vizinho; // posicao do pop conectado no vetor de vertices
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

// testa o ultimo byte previsto pelo cabecalho, pois um salto sobre um removido
// pode passar do fim sem erro. devolve 1 com o cursor no primeiro registro
// ou 0 se o arquivo estiver truncado ou algum posicionamento falhar.
static int conferir_tamanho(FILE *arquivo, int cabecalho, int64_t fim)
{
    if (fim == cabecalho)
        return 1;
    return fim > cabecalho && fim - 1 <= LONG_MAX &&
           fseek(arquivo, (long)(fim - 1), SEEK_SET) == 0 && fgetc(arquivo) != EOF &&
           fseek(arquivo, cabecalho, SEEK_SET) == 0;
}

// percorre os pops do cabecalho ate o proximo offset. devolve 1 se carregou todos
// os ativos em ordem. em falha, os vertices ja incluidos continuam no grafo.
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
        // cada extremidade guarda a referencia para a outra. a insercao ordenada
        // vale tambem para o sentido inverso, que pode chegar fora de ordem.
        if (!inserir_vizinho(&grafo->vertices[origem], destino, peso) ||
            (origem != destino && !inserir_vizinho(&grafo->vertices[destino], origem, peso)))
            return 0;
    }
    return 1;
}

// constroi vertices e listas sem reter os arquivos. devolve null em falha.
// em sucesso, os cursores ficam apos os registros e o chamador libera o grafo.
Grafo *carregar_grafo(FILE *pops, FILE *conexoes)
{
    Grafo *grafo = calloc(1, sizeof(*grafo));
    if (grafo != NULL && carregar_vertices(pops, grafo) && carregar_arestas(conexoes, grafo))
        return grafo;
    liberar_grafo(grafo);
    return NULL;
}

// escreve uma linha por pop com vizinhos, com a grafia do binario e pesos em mbps.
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

// cada arco residual aponta para o arco da mesma ligacao no sentido contrario.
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
    ArcoResidual *entrada; // arco que descobriu o vertice na busca em largura
} VerticeResidual;

// conta cada ligacao uma vez. lacos e velocidades desconhecidas nao contribuem
// para o fluxo. uma velocidade conhecida de zero ainda pode ligar dois pops.
static size_t contar_ligacoes_conhecidas(const Grafo *grafo)
{
    size_t quantidade = 0;
    for (int i = 0; i < grafo->quantidade; i++)
        for (const Aresta *a = grafo->vertices[i].vizinhos; a != NULL; a = a->proxima)
            if (i < a->vizinho && a->velocidade_gbps >= 0)
                quantidade++;
    return quantidade;
}

// monta as listas nos vetores reservados pelo chamador. cada consulta parte
// das capacidades originais em mbps, iguais nos dois sentidos da ligacao.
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

// busca em largura pelos arcos com pelo menos a capacidade minima pedida.
// devolve 1 ao atingir o destino e deixa o caminho nos arcos de entrada,
// ou 0 se a fila acabar. a fila do chamador comporta todos os vertices.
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

// aplica edmonds-karp na rede da consulta. grava -1 quando nao ha caminho
// de capacidade conhecida e devolve 0 apenas se a soma nao couber em int64_t.
static int edmonds_karp(VerticeResidual *rede, int n, int *fila,
                        int origem, int destino, int64_t *fluxo)
{
    *fluxo = 0;
    while (buscar_caminho_residual(rede, n, fila, origem, destino, 1))
    {
        // o menor residual do caminho limita quanto pode ser enviado desta vez.
        int64_t aumento = INT64_MAX;
        for (int v = destino; v != origem; v = rede[v].entrada->inverso->destino)
            if (rede[v].entrada->capacidade < aumento)
                aumento = rede[v].entrada->capacidade;

        if (*fluxo > INT64_MAX - aumento)
            return 0;
        *fluxo += aumento;

        // gastar capacidade na ida permite desfazer o mesmo fluxo na volta
        // e redireciona-lo se outra busca encontrar um caminho melhor.
        for (int v = destino; v != origem; )
        {
            ArcoResidual *a = rede[v].entrada;
            a->capacidade -= aumento;
            a->inverso->capacidade += aumento;
            v = a->inverso->destino;
        }
    }

    // distingue um caminho de capacidade zero da falta de caminho conhecido.
    if (*fluxo == 0 && !buscar_caminho_residual(rede, n, fila, origem, destino, 0))
        *fluxo = -1;
    return 1;
}

// grava o fluxo em mbps ou -1 quando o par nao puder ser avaliado.
// libera os vetores sem alterar o grafo. devolve 1 em sucesso ou 0 em falha.
int calcular_fluxo_maximo(const Grafo *grafo, int id_origem, int id_destino, int64_t *fluxo)
{
    int origem = buscar_vertice(grafo, id_origem);
    int destino = buscar_vertice(grafo, id_destino);
    *fluxo = -1;
    if (origem < 0 || destino < 0)
        return 1;
    if (origem == destino)
    {
        // sem deslocamento nao ha transferencia entre vertices distintos.
        *fluxo = 0;
        return 1;
    }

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

// executa dijkstra a partir de inicio usando a soma das velocidades em gbps.
// dist[i] guarda a menor soma ate o vertice i (-1 indica nao alcancado). devolve 0 se faltar memoria.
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

// calcula o menor caminho em mbps de origem ate destino passando por parada.
// como o grafo e nao direcionado, basta rodar dijkstra uma vez saindo da parada.
// libera o vetor de distancias. devolve 0 em falha ou 1 com o comprimento
// calculado, usando -1 se nao houver caminho ou faltar um dos pops.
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
        // soma dist(parada -> origem) + dist(parada -> destino) e converte para mbps
        if (dist[origem] < 0.0 || dist[destino] < 0.0)
            *comprimento = -1.0;
        else
            *comprimento = (dist[origem] + dist[destino]) * MBPS_POR_GBPS;
    }

    free(dist);
    return sucesso;
}
