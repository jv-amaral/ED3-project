#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "auxiliares/arquivos.h"
#include "auxiliares/grafo.h"
#include "auxiliares/leitura.h"
#include "auxiliares/ordenacao.h"

static const char mensagem_falha[] = "Falha na execução da funcionalidade.";

// func 15: ordena em memoria um binario do trabalho 1 ou 2 e gera um novo arquivo sem removidos.
void ordenar_arquivo(void)
{
    char nome_entrada[100];
    char nome_saida[100];
    int tipo_arquivo;
    int qtd_campos;

    if (scanf("%99s %d %99s %d", nome_entrada, &tipo_arquivo, nome_saida, &qtd_campos) != 4)
    {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    int *campos = ler_campos_ordenacao(tipo_arquivo, qtd_campos);
    if (campos == NULL)
    {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    // abrir_arquivo ja exibe a mensagem de falha se nao abrir ou se o status nao for 1
    FILE *entrada = abrir_arquivo(nome_entrada, "rb");
    if (entrada == NULL)
    {
        free(campos);
        return;
    }

    int sucesso;
    if (tipo_arquivo == 1)
        sucesso = ordenar_arquivo_conexoes(entrada, nome_saida, campos, qtd_campos);
    else
        sucesso = ordenar_arquivo_pops(entrada, nome_saida, campos, qtd_campos);

    fclose(entrada);
    free(campos);

    if (sucesso)
        BinarioNaTela(nome_saida);
    else
        printf("Falha no processamento do arquivo.\n");
}

// func 16: faz a juncao dos arquivos ordenados de pops e conexoes por idPoPs.
void juncao_arquivos(void)
{
    char nome_pops[100], campo_pops[32];
    char nome_con[100], campo_con[32];

    if (scanf("%99s %31s %99s %31s", nome_pops, campo_pops, nome_con, campo_con) != 4 ||
        strcmp(campo_pops, "idPoPs") != 0 || strcmp(campo_con, "idPoPs") != 0)
    {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    FILE *arq_pops = abrir_arquivo(nome_pops, "rb");
    if (arq_pops == NULL)
        return;
    FILE *arq_con = abrir_arquivo(nome_con, "rb");
    if (arq_con == NULL)
    {
        fclose(arq_pops);
        return;
    }

    CabecalhoPoPs cab_pops = ler_cabecalho(arq_pops);
    CabecalhoConexoes cab_con = ler_cabecalho_conexoes(arq_con);
    if (ferror(arq_pops) || ferror(arq_con) || cab_pops.nroPoPs < 0 || cab_con.proxRRN < 0)
    {
        fclose(arq_pops);
        fclose(arq_con);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    RegistroPoP pop;
    RegistroConexao con;
    int tem_pop = ler_registro(arq_pops, &pop);
    int tem_con = ler_conexao(arq_con, &con);
    int encontrados = 0;

    // percorre os dois arquivos ordenados em paralelo (merge join)
    while (tem_pop && tem_con)
    {
        // ignora eventuais registros removidos antes de comparar os ids
        if (pop.removido == '1')
        {
            tem_pop = ler_registro(arq_pops, &pop);
            continue;
        }
        if (con.removido == '1')
        {
            tem_con = ler_conexao(arq_con, &con);
            continue;
        }

        if (pop.idPoPs < con.idPoPs)
        {
            // pop sem conexao correspondente: avanca no arquivo de pops
            liberar_registro(&pop);
            tem_pop = ler_registro(arq_pops, &pop);
        }
        else if (pop.idPoPs > con.idPoPs)
        {
            // conexao sem pop correspondente: avanca no arquivo de conexoes
            tem_con = ler_conexao(arq_con, &con);
        }
        else
        {
            // imprime o pop uma vez seguido de todas as conexoes com o mesmo idPoPs
            printf("%d %s %s %s", pop.idPoPs,
                   pop.nomePoPs[0] == '\0' ? "NULO" : pop.nomePoPs,
                   pop.nomePais[0] == '\0' ? "NULO" : pop.nomePais,
                   pop.siglaPais[0] == '$' ? "NULO" : pop.siglaPais);

            while (tem_con && (con.removido == '1' || con.idPoPs == pop.idPoPs))
            {
                if (con.removido == '0')
                {
                    printf(" %d ", con.idPoPsConectado);
                    if (con.velocidade == -1)
                        printf("NULO ");
                    else
                        printf("%d ", con.velocidade);

                    if (con.unidade_medida == '$')
                        printf("NULO");
                    else
                        printf("%c", con.unidade_medida);
                }
                tem_con = ler_conexao(arq_con, &con);
            }
            printf("\n");
            encontrados++;

            liberar_registro(&pop);
            tem_pop = ler_registro(arq_pops, &pop);
        }
    }

    if (tem_pop)
        liberar_registro(&pop);
    if (encontrados == 0)
        printf("Registro inexistente.\n");

    fclose(arq_pops);
    fclose(arq_con);
}

// le o nome e o campo de juncao. devolve o binario no inicio ou null em falha.
// quem chama fecha o arquivo e decide a mensagem da funcionalidade.
static FILE *ler_arquivo_de_juncao(void)
{
    char *nome = ler_valor();
    char campo[32];
    FILE *arquivo = NULL;
    if (nome != NULL && scanf("%31s", campo) == 1 && strcmp(campo, "idPoPs") == 0)
        arquivo = fopen(nome, "rb");
    free(nome);
    return arquivo;
}

// consome os dois pares arquivo/campo e fecha os binarios apos a construcao.
// devolve null em falha. o chamador libera o grafo depois da consulta.
static Grafo *ler_grafo_da_entrada(void)
{
    FILE *pops = ler_arquivo_de_juncao();
    if (pops == NULL)
        return NULL;
    FILE *conexoes = ler_arquivo_de_juncao();
    Grafo *grafo = NULL;
    if (conexoes != NULL)
    {
        grafo = carregar_grafo(pops, conexoes);
        fclose(conexoes);
    }
    fclose(pops);
    return grafo;
}

// func 17: carrega o grafo, imprime as adjacencias e libera a memoria da consulta.
void exibir_grafo(void)
{
    Grafo *grafo = ler_grafo_da_entrada();
    if (grafo == NULL)
        puts(mensagem_falha);
    else
        imprimir_adjacencias(grafo);
    liberar_grafo(grafo);
}

// func 18: usa a mesma construcao e imprime apenas o total de ciclos ou a falha.
void quantidade_de_ciclos(void)
{
    Grafo *grafo = ler_grafo_da_entrada();
    uint64_t quantidade;
    if (grafo == NULL || !contar_ciclos(grafo, &quantidade))
        puts(mensagem_falha);
    else
        printf("Quantidade de ciclos: %" PRIu64 "\n", quantidade);
    liberar_grafo(grafo);
}

// func 20: carrega o grafo da 17 e calcula n caminhos minimos com parada obrigatoria.
void caminho_minimo(void)
{
    Grafo *grafo = ler_grafo_da_entrada();
    int n; // quantidade de consultas de caminho minimo
    if (grafo == NULL || scanf("%d", &n) != 1 || n < 0)
    {
        printf("Falha na execução da funcionalidade.\n");
        liberar_grafo(grafo);
        return;
    }

    for (int i = 0; i < n; i++)
    {
        int vez, origem, destino, parada;
        if (scanf("%d %d %d %d", &vez, &origem, &destino, &parada) != 4)
        {
            printf("Falha na execução da funcionalidade.\n");
            break;
        }

        double comprimento;
        if (!caminho_minimo_com_parada(grafo, origem, destino, parada, &comprimento))
        {
            printf("Falha na execução da funcionalidade.\n");
            break;
        }

        // comprimento negativo indica ausencia de caminho ou pop inexistente no grafo
        if (comprimento < 0.0)
            printf("Comprimento do caminho entre %d e %d parando em %d: -1\n",
                   origem, destino, parada);
        else
            printf("Comprimento do caminho entre %d e %d parando em %d: %.0f Mbps\n",
                   origem, destino, parada, comprimento);
    }

    liberar_grafo(grafo);
}
