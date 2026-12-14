#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "busca.h"
#include "escrita.h"
#include "indice.h"
#include "leitura.h"

// aplica os valores e ajusta a entrada do indice se mudar a chave ou o offset.
// devolve 1 com o cursor apos o registro escrito ou 0 para chave invalida ou
// falha de acesso. o chamador libera os nomes do registro.
static int atualizar_pop(ArquivoIndexado *arquivo, RegistroPoP *registro,
                         int posicao_indice, CriteriosPoPs *valores)
{
    if (posicao_indice < 0)
        return 0;

    // manter a propria chave e permitido, mas ocupar a de outro pop nao.
    int id_antigo = registro->idPoPs;
    if (valores->buscar_id && (valores->idPoPs == -1 ||
        (valores->idPoPs != id_antigo &&
         buscar_no_indice(arquivo->indice, arquivo->quantidade, valores->idPoPs) != -1)))
        return 0;

    modifica_registro(registro, valores);
    int tamanho = TAM_MINIMO_REGISTRO + strlen(registro->nomePoPs) + strlen(registro->nomePais);
    int64_t posicao = arquivo->indice[posicao_indice].byteoffset;
    if (tamanho <= registro->tamanhoRegistro)
    {
        // conserva o tamanho do espaco. o escritor completa a sobra com lixo.
        if (fseek(arquivo->dados, posicao, SEEK_SET) != 0)
            return 0;
        escrever_registro(arquivo->dados, registro);
    }
    else
    {
        // libera o bloco antigo antes de escolher o maior espaco disponivel.
        remover_registro(arquivo->dados, &arquivo->cabecalho, registro, posicao);
        registro->tamanhoRegistro = tamanho;
        posicao = inserir_pop(arquivo->dados, &arquivo->cabecalho, registro);
    }

    if (id_antigo != registro->idPoPs || posicao != arquivo->indice[posicao_indice].byteoffset)
    {
        retirar_do_indice(arquivo->indice, &arquivo->quantidade, posicao_indice);
        inserir_no_indice(arquivo->indice, &arquivo->quantidade, registro->idPoPs, posicao);
    }
    return !ferror(arquivo->dados);
}

// sem id, guarda os offsets antes de mover registros para nao atualizar uma
// copia outra vez. libera o vetor e os nomes. devolve 0 em falha ou 1 com o
// cursor no fim da busca ou apos o ultimo registro atualizado.
static int atualizar_por_varredura(ArquivoIndexado *arquivo, CriteriosPoPs *criterios,
                                   CriteriosPoPs *valores)
{
    int64_t *posicoes = calloc((size_t)arquivo->quantidade + 1, sizeof(*posicoes));
    if (posicoes == NULL)
        return 0;

    RegistroPoP registro;
    int quantidade = 0;
    int64_t offset = TAM_CABECALHO;
    int sucesso = fseek(arquivo->dados, offset, SEEK_SET) == 0;
    while (sucesso && offset < arquivo->cabecalho.proxByteOffset)
    {
        if (!ler_registro(arquivo->dados, &registro))
        {
            sucesso = 0;
            break;
        }
        if (registro.removido == '0' && verificar_criterios(criterios, &registro))
        {
            // nao se pode atribuir uma unica chave a varios registros.
            if (quantidade == arquivo->quantidade || (valores->buscar_id && quantidade > 0))
                sucesso = 0;
            else
                posicoes[quantidade++] = offset;
        }
        offset += registro.tamanhoRegistro;
        liberar_registro(&registro);
    }

    for (int i = 0; sucesso && i < quantidade; i++)
    {
        if (fseek(arquivo->dados, posicoes[i], SEEK_SET) != 0 ||
            !ler_registro(arquivo->dados, &registro))
        {
            sucesso = 0;
            break;
        }

        int posicao = buscar_no_indice(arquivo->indice, arquivo->quantidade, registro.idPoPs);
        sucesso = atualizar_pop(arquivo, &registro, posicao, valores);
        liberar_registro(&registro);
    }
    free(posicoes);
    return sucesso;
}

// func 14
// seleciona os pops por indice ou varredura e atualiza cada um uma vez.
// salva os dados e o indice, liberando os criterios de cada solicitacao.
void atualiza_registro(void)
{
    ArquivoIndexado arquivo;
    int n;
    if (scanf("%99s %99s %d", arquivo.nome_dados, arquivo.nome_indice, &n) != 3)
    {
        puts("Falha no processamento do arquivo.");
        return;
    }
    if (!iniciar_alteracao_pops(&arquivo, 0))
        return;

    int sucesso = 1;
    for (int i = 0; i < n && sucesso; i++)
    {
        int m, p;
        if (scanf("%d", &m) != 1)
        {
            sucesso = 0;
            break;
        }
        CriteriosPoPs criterios = ler_criterios(m);
        if (scanf("%d", &p) != 1)
        {
            liberar_criterios(&criterios);
            sucesso = 0;
            break;
        }
        CriteriosPoPs valores = ler_criterios(p);

        if (criterios.buscar_id)
        {
            RegistroPoP registro;
            int posicao = buscar_registro_indexado(arquivo.dados, arquivo.indice, arquivo.quantidade,
                                                   &criterios, &registro);
            if (posicao != -1)
            {
                sucesso = atualizar_pop(&arquivo, &registro, posicao, &valores);
                liberar_registro(&registro);
            }
        }
        else
            sucesso = atualizar_por_varredura(&arquivo, &criterios, &valores);

        liberar_criterios(&criterios);
        liberar_criterios(&valores);
    }

    finalizar_alteracao_pops(&arquivo, !sucesso);
}
