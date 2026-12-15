#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "arquivos.h"
#include "grafo.h"
#include "leitura.h"

#define MBPS_POR_GBPS 1024.0

// cada aresta guarda a posicao do vizinho, pois os ids dos pops podem ter lacunas
typedef struct Aresta
{
    int vizinho; // posicao do vizinho no vetor de vertices
    double velocidade_gbps; // -1 quando falta a velocidade ou a unidade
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

// a ordem crescente dos ids permite fazer busca binaria no vetor de vertices
struct Grafo
{
    Vertice *vertices;
    int quantidade;
};

// libera as listas de vizinhos, os nomes, o vetor de vertices e o proprio grafo
// aceita um ponteiro nulo ou uma carga interrompida antes do fim
void liberar_grafo(Grafo *grafo)
{
    if (grafo == NULL)
        return;

    // a quantidade inclui apenas os vertices que ja receberam os nomes do cadastro
    for (int i = 0; i < grafo->quantidade; i++)
    {
        Vertice *vertice = &grafo->vertices[i];
        Aresta *aresta = vertice->vizinhos;
        while (aresta != NULL)
        {
            // guarda o elo seguinte enquanto o no atual ainda e valido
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

// confere se o arquivo alcanca o fim previsto em bytes depois de ler o cabecalho
// devolve 1 com o cursor no primeiro registro ou 0 se faltar algum byte ou o salto falhar
static int conferir_tamanho(FILE *arquivo, int cabecalho, int64_t fim)
{
    // um arquivo sem registros termina onde a leitura do cabecalho parou
    if (fim == cabecalho)
        return 1;
    // um salto sobre um removido pode ultrapassar o fim sem erro em fseek
    // a leitura do ultimo byte previsto confirma que os dados chegam ate essa posicao
    return fim > cabecalho && fim - 1 <= LONG_MAX &&
           fseek(arquivo, (long)(fim - 1), SEEK_SET) == 0 && fgetc(arquivo) != EOF &&
           fseek(arquivo, cabecalho, SEEK_SET) == 0;
}

// carrega no grafo os pops ativos do arquivo e exige ids em ordem crescente
// devolve 1 se atingir o fim indicado pelo cabecalho com o total de ativos esperado
// em falha, devolve 0 e o chamador libera o grafo parcial
static int carregar_vertices(FILE *arquivo, Grafo *grafo)
{
    CabecalhoPoPs cab = ler_cabecalho(arquivo);
    // o espaco depois do cabecalho precisa comportar ao menos o tamanho minimo de cada ativo
    if (ferror(arquivo) || feof(arquivo) || cab.status != '1' ||
        cab.nroPoPs < 0 || cab.proxByteOffset < TAM_CABECALHO ||
        cab.nroPoPs > (cab.proxByteOffset - TAM_CABECALHO) / TAM_MINIMO_REGISTRO ||
        !conferir_tamanho(arquivo, TAM_CABECALHO, cab.proxByteOffset))
        return 0;

    if (cab.nroPoPs > 0)
    {
        // a alocacao zerada inicia cada lista de vizinhos vazia, inclusive nos pops isolados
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
        // confere o tamanho antes de avancar para que o bloco nao ultrapasse o fim dos dados
        if (registro.tamanhoRegistro < TAM_MINIMO_REGISTRO ||
            registro.tamanhoRegistro > cab.proxByteOffset - posicao)
        {
            liberar_registro(&registro);
            return 0;
        }
        posicao += registro.tamanhoRegistro;
        if (registro.removido == '1')
            continue;
        // rejeita ids repetidos ou fora de ordem para manter a busca binaria valida
        if (registro.removido != '0' || grafo->quantidade == cab.nroPoPs ||
            (grafo->quantidade > 0 && grafo->vertices[grafo->quantidade - 1].idPoPs >= registro.idPoPs))
        {
            liberar_registro(&registro);
            return 0;
        }

        // o vertice assume os nomes alocados pelo leitor sem copiar o texto
        // a partir daqui eles serao liberados junto com o grafo
        Vertice *vertice = &grafo->vertices[grafo->quantidade++];
        vertice->idPoPs = registro.idPoPs;
        vertice->nomePoPs = registro.nomePoPs;
        vertice->nomePais = registro.nomePais;
        memcpy(vertice->siglaPais, registro.siglaPais, sizeof(vertice->siglaPais));
    }
    return grafo->quantidade == cab.nroPoPs;
}

// procura o id do pop por busca binaria no vetor do grafo
// devolve a posicao do vertice ou -1 se o pop nao estiver no cadastro ativo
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

// insere a posicao do vizinho e a velocidade em gbps na lista ordenada do vertice
// a lista fica responsavel pelo novo no e preserva o primeiro peso de cada par
// retorna 1 se o vizinho foi inserido ou ja existia e 0 se faltar memoria
static int inserir_vizinho(Vertice *vertice, int vizinho, double velocidade_gbps)
{
    // o ponteiro para o elo permite alterar tanto o inicio da lista quanto o meio
    Aresta **lugar = &vertice->vizinhos;
    while (*lugar != NULL && (*lugar)->vizinho < vizinho)
        lugar = &(*lugar)->proxima;
    // a mesma ligacao pode aparecer de novo com as extremidades invertidas
    if (*lugar != NULL && (*lugar)->vizinho == vizinho)
        return 1;

    Aresta *nova = malloc(sizeof(*nova));
    if (nova == NULL)
        return 0;
    nova->vizinho = vizinho;
    nova->velocidade_gbps = velocidade_gbps;
    // liga o novo no ao restante da lista antes de substituir o elo encontrado
    nova->proxima = *lugar;
    *lugar = nova;
    return 1;
}

// le o arquivo de conexoes e acrescenta ao grafo as ligacoes entre pops ativos
// devolve 1 com o cursor apos o ultimo rrn ou 0 em falha de leitura, formato ou alocacao
// o chamador libera o grafo se a carga ficar incompleta
static int carregar_arestas(FILE *arquivo, Grafo *grafo)
{
    CabecalhoConexoes cab = ler_cabecalho_conexoes(arquivo);
    if (ferror(arquivo) || feof(arquivo) || cab.status != '1' || cab.proxRRN < 0)
        return 0;
    // o tamanho fisico inclui os rrns removidos e o calculo usa 64 bits antes da multiplicacao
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
        // uma conexao so gera aresta quando as duas extremidades existem no vetor
        int origem = buscar_vertice(grafo, registro.idPoPs);
        int destino = buscar_vertice(grafo, registro.idPoPsConectado);
        if (origem < 0 || destino < 0)
            continue;

        // um peso desconhecido ainda permite contar ciclos e exibir a ligacao
        // os demais pesos ficam em gbps, com 1024 mbps por gbps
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
        // cada ponta recebe a outra como vizinha porque a rede nao tem direcao
        // para um laco as duas pontas coincidem e basta uma unica entrada
        if (!inserir_vizinho(&grafo->vertices[origem], destino, peso) ||
            (origem != destino && !inserir_vizinho(&grafo->vertices[destino], origem, peso)))
            return 0;
    }
    return 1;
}

// monta o grafo a partir dos binarios de pops e conexoes sem modificar os arquivos
// no sucesso, os cursores ficam apos os registros e o chamador libera o grafo
// em falha, descarta a carga parcial e retorna null, deixando os arquivos para o chamador fechar
Grafo *carregar_grafo(FILE *pops, FILE *conexoes)
{
    Grafo *grafo = calloc(1, sizeof(*grafo));
    // as extremidades das arestas dependem de todos os vertices ja estarem no vetor
    if (grafo != NULL && carregar_vertices(pops, grafo) && carregar_arestas(conexoes, grafo))
        return grafo;
    liberar_grafo(grafo);
    return NULL;
}

// imprime os dados de cada pop com vizinhos e os pesos das ligacoes em mbps
// percorre as listas em ordem de id sem alterar o grafo
void imprimir_adjacencias(const Grafo *grafo)
{
    for (int i = 0; i < grafo->quantidade; i++)
    {
        const Vertice *vertice = &grafo->vertices[i];
        // um pop isolado fica disponivel para as consultas mesmo sem gerar uma linha
        if (vertice->vizinhos == NULL)
            continue;
        printf("%d %s %s %s", vertice->idPoPs,
               vertice->nomePoPs[0] ? vertice->nomePoPs : "NULO",
               vertice->nomePais[0] ? vertice->nomePais : "NULO",
               vertice->siglaPais[0] == '$' ? "NULO" : vertice->siglaPais);
        for (const Aresta *a = vertice->vizinhos; a != NULL; a = a->proxima)
        {
            // a saida usa o id original do pop e nao sua posicao interna no vetor
            printf(" %d ", grafo->vertices[a->vizinho].idPoPs);
            if (a->velocidade_gbps == -1)
                printf("NULO");
            else
                printf("%.0f Mbps", a->velocidade_gbps * MBPS_POR_GBPS);
        }
        putchar('\n');
    }
}

// cada nivel da pilha guarda o vertice e a proxima aresta a tentar na volta da busca
typedef struct
{
    int vertice;
    const Aresta *proxima;
} Passo;

// conta os ciclos simples de todas as componentes por busca em profundidade
// devolve 1 com o total em quantidade ou 0 se faltar memoria ou o total exceder 64 bits
// a propria funcao libera a pilha e as marcas usadas na busca
int contar_ciclos(const Grafo *grafo, uint64_t *quantidade)
{
    *quantidade = 0;
    if (grafo->quantidade == 0)
        return 1;
    // um caminho simples ocupa no maximo uma posicao por vertice
    char *no_caminho = calloc(grafo->quantidade, sizeof(*no_caminho));
    Passo *caminho = calloc(grafo->quantidade, sizeof(*caminho));
    int sucesso = no_caminho != NULL && caminho != NULL;

    // cada ciclo parte do seu menor id para evitar contagens com outras origens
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
                // a marca vale so para o caminho atual e deve sair ao retroceder
                // outro ramo pode usar o mesmo vertice em um ciclo diferente
                no_caminho[atual->vertice] = 0;
                nivel--;
                continue;
            }

            // guarda onde retomar a lista antes de descer para o vizinho
            atual->proxima = aresta->proxima;
            int vizinho = aresta->vizinho;
            // um laco volta a origem no nivel zero e conta uma vez
            // nos demais ciclos, aceita so o sentido em que o primeiro vizinho e menor que o ultimo
            // voltar pela mesma aresta nao conta porque os dois vizinhos seriam iguais
            if (vizinho == origem && (nivel == 0 || caminho[1].vertice < atual->vertice))
            {
                if (*quantidade == UINT64_MAX)
                {
                    sucesso = 0;
                    break;
                }
                (*quantidade)++;
            }
            // exclui vertices do caminho atual para nao repetir um pop no ciclo
            // na origem, partir pelo ultimo vizinho nao deixaria um vizinho maior para fechar a volta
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

// cada arco aponta para o inverso para permitir ajustes nos dois sentidos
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

// devolve quantas ligacoes do grafo precisam de espaco na rede residual
// uma ligacao de capacidade zero ainda pode conectar dois pops
static size_t contar_ligacoes_conhecidas(const Grafo *grafo)
{
    size_t quantidade = 0;
    for (int i = 0; i < grafo->quantidade; i++)
        for (const Aresta *a = grafo->vertices[i].vizinhos; a != NULL; a = a->proxima)
            // a ordem das pontas evita contar os dois sentidos e descarta lacos
            if (i < a->vizinho && a->velocidade_gbps >= 0)
                quantidade++;
    return quantidade;
}

// monta a rede residual nas areas de vertices e arcos reservadas pelo chamador
// cada ligacao conhecida entre pops distintos usa dois arcos com capacidade inicial igual
static void montar_rede_residual(const Grafo *grafo, VerticeResidual *rede, ArcoResidual *arcos)
{
    for (int i = 0; i < grafo->quantidade; i++)
    {
        for (const Aresta *a = grafo->vertices[i].vizinhos; a != NULL; a = a->proxima)
        {
            int j = a->vizinho;
            // usa o mesmo criterio da contagem para ocupar apenas os pares de arcos reservados
            if (i >= j || a->velocidade_gbps < 0)
                continue;

            // a conversao para mbps permite trabalhar com capacidades inteiras de 64 bits
            int64_t capacidade = (int64_t)(a->velocidade_gbps * MBPS_POR_GBPS);
            ArcoResidual *ida = arcos++;
            ArcoResidual *volta = arcos++;
            *ida = (ArcoResidual){j, capacidade, volta, rede[i].vizinhos};
            *volta = (ArcoResidual){i, capacidade, ida, rede[j].vizinhos};
            // cada arco entra na lista de sua origem e aponta para o inverso na lista da outra ponta
            rede[i].vizinhos = ida;
            rede[j].vizinhos = volta;
        }
    }
}

// busca em largura um caminho da origem ao destino com a capacidade minima pedida
// usa a fila do chamador com espaco para os n vertices da rede residual
// devolve 1 com o caminho registrado nos arcos de entrada ou 0 se a fila se esgotar
static int buscar_caminho_residual(VerticeResidual *rede, int n, int *fila,
                                  int origem, int destino, int minimo)
{
    // cada busca precisa de novas marcas porque as capacidades podem ter mudado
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
            // o arco de entrada tambem marca quem ja entrou na fila
            // a origem nao tem arco de entrada e precisa ser excluida separadamente
            if (a->capacidade < minimo || vizinho == origem || rede[vizinho].entrada != NULL)
                continue;
            // na busca em largura, o primeiro caminho encontrado usa o menor numero de arcos
            rede[vizinho].entrada = a;
            if (vizinho == destino)
                return 1;
            fila[fim++] = vizinho;
        }
    }
    return 0;
}

// aplica edmonds-karp na rede de n vertices usando a fila reservada pelo chamador
// altera as capacidades residuais e grava o fluxo maximo em mbps ou -1 sem caminho conhecido
// devolve 1 ao terminar e 0 se o total exceder o limite do inteiro de 64 bits
static int edmonds_karp(VerticeResidual *rede, int n, int *fila,
                        int origem, int destino, int64_t *fluxo)
{
    *fluxo = 0;
    // com capacidades inteiras, exigir ao menos 1 mbps seleciona os caminhos que aumentam o fluxo
    while (buscar_caminho_residual(rede, n, fila, origem, destino, 1))
    {
        // percorre o caminho de tras para frente usando o destino do arco inverso como antecessor
        // a menor capacidade disponivel limita o aumento em todo o caminho
        int64_t aumento = INT64_MAX;
        for (int v = destino; v != origem; v = rede[v].entrada->inverso->destino)
            if (rede[v].entrada->capacidade < aumento)
                aumento = rede[v].entrada->capacidade;

        // testa o limite antes da soma para evitar estouro do acumulador
        if (*fluxo > INT64_MAX - aumento)
            return 0;
        *fluxo += aumento;

        // desconta o aumento na ida e devolve essa capacidade ao arco inverso
        // isso permite desfazer parte do envio e redirecionar o fluxo em buscas posteriores
        for (int v = destino; v != origem; )
        {
            ArcoResidual *a = rede[v].entrada;
            a->capacidade -= aumento;
            a->inverso->capacidade += aumento;
            v = a->inverso->destino;
        }
    }

    // se nenhum aumento foi possivel, aceita tambem arcos com capacidade zero
    // assim distingue um caminho com fluxo zero da ausencia de caminho conhecido
    if (*fluxo == 0 && !buscar_caminho_residual(rede, n, fila, origem, destino, 0))
        *fluxo = -1;
    return 1;
}

// calcula o fluxo maximo entre os ids de origem e destino sem alterar o grafo
// grava em fluxo o valor em mbps ou -1 para ids iguais, pops ausentes ou sem caminho conhecido
// devolve 1 mesmo nesses casos e 0 em falha de memoria ou estouro da soma
int calcular_fluxo_maximo(const Grafo *grafo, int id_origem, int id_destino, int64_t *fluxo)
{
    int origem = buscar_vertice(grafo, id_origem);
    int destino = buscar_vertice(grafo, id_destino);
    *fluxo = -1;
    if (origem < 0 || destino < 0 || origem == destino)
        return 1;

    // sem ligacoes entre vertices distintos nao ha rede residual a percorrer
    size_t ligacoes = contar_ligacoes_conhecidas(grafo);
    if (ligacoes == 0)
        return 1;

    // cada consulta parte das capacidades originais e reserva dois arcos por ligacao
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
    // os vetores sao independentes e podem ser liberados mesmo se alguma alocacao falhou
    free(fila);
    free(arcos);
    free(rede);
    return sucesso;
}

// executa dijkstra a partir da posicao inicial e grava em dist a menor soma de pesos em gbps
// o chamador reserva uma distancia por vertice e libera esse vetor ao final da consulta
// a funcao libera as marcas de visita e retorna 1 em sucesso ou 0 se faltar memoria
static int dijkstra(const Grafo *grafo, int inicio, double *dist)
{
    int n = grafo->quantidade;
    char *visitado = calloc(n, sizeof(char));
    if (visitado == NULL)
        return 0;

    // o valor -1 indica um vertice ainda inalcancavel e distingue esse caso da distancia zero
    for (int i = 0; i < n; i++)
        dist[i] = -1.0;
    dist[inicio] = 0.0;

    for (int passo = 0; passo < n; passo++)
    {
        // escolhe por varredura a menor distancia conhecida entre os vertices ainda nao visitados
        int atual = -1;
        for (int i = 0; i < n; i++)
        {
            if (!visitado[i] && dist[i] >= 0.0 &&
                (atual == -1 || dist[i] < dist[atual]))
                atual = i;
        }
        // sem novo vertice alcancavel, as distancias restantes continuam com o marcador -1
        if (atual == -1)
            break;

        // os pesos conhecidos sao nao negativos, por isso a menor distancia escolhida e definitiva
        visitado[atual] = 1;
        for (const Aresta *a = grafo->vertices[atual].vizinhos; a != NULL; a = a->proxima)
        {
            // pesos desconhecidos nao entram na soma e vertices ja fechados nao precisam de revisao
            if (a->velocidade_gbps < 0.0 || visitado[a->vizinho])
                continue;
            // guarda a primeira rota conhecida ou substitui a anterior se a nova soma for menor
            double nova_dist = dist[atual] + a->velocidade_gbps;
            if (dist[a->vizinho] < 0.0 || nova_dist < dist[a->vizinho])
                dist[a->vizinho] = nova_dist;
        }
    }

    free(visitado);
    return 1;
}

// calcula a menor soma de pesos entre os ids de origem e destino passando pela parada
// grava em comprimento o resultado em mbps ou -1 se faltar um pop ou algum trecho
// libera as distancias e retorna 1 ao concluir ou 0 se faltar memoria
int caminho_minimo_com_parada(const Grafo *grafo, int id_origem, int id_destino,
                              int id_parada, double *comprimento)
{
    int origem = buscar_vertice(grafo, id_origem);
    int destino = buscar_vertice(grafo, id_destino);
    int parada = buscar_vertice(grafo, id_parada);
    // a falta de um dos tres pontos impede o percurso, mas nao interrompe as outras consultas
    if (origem < 0 || destino < 0 || parada < 0)
    {
        *comprimento = -1.0;
        return 1;
    }

    double *dist = malloc(grafo->quantidade * sizeof(double));
    if (dist == NULL)
        return 0;

    // como o grafo nao e direcionado, ir da parada a origem custa o mesmo que fazer o inverso
    // uma busca a partir da parada fornece as duas distancias da consulta
    int sucesso = dijkstra(grafo, parada, dist);
    if (sucesso)
    {
        // uma distancia negativa indica que nao foi possivel completar um dos trechos
        if (dist[origem] < 0.0 || dist[destino] < 0.0)
            *comprimento = -1.0;
        // as distancias estao em gbps e so a soma final precisa ser convertida para mbps
        else
            *comprimento = (dist[origem] + dist[destino]) * MBPS_POR_GBPS;
    }

    free(dist);
    return sucesso;
}
