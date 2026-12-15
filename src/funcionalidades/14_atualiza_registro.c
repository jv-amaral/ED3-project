#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "funcionalidades.h"
#include "busca.h"
#include "escrita.h"
#include "indice.h"
#include "leitura.h"

// aplica os valores ao pop indicado pela posicao no indice do arquivo
// retorna 1 com o cursor apos o bloco gravado ou 0 se a chave ou o acesso falhar
// o chamador libera os nomes do registro, inclusive quando forem substituidos
static int atualizar_pop(ArquivoIndexado *arquivo, RegistroPoP *registro,
                         int posicao_indice, CriteriosPoPs *valores)
{
    if (posicao_indice < 0)
        return 0;

    // manter o id atual e permitido, mas o id de outro pop nao pode ser reutilizado
    int id_antigo = registro->idPoPs;
    if (valores->buscar_id && (valores->idPoPs == -1 ||
        (valores->idPoPs != id_antigo &&
         buscar_no_indice(arquivo->indice, arquivo->quantidade, valores->idPoPs) != -1)))
        return 0;

    modifica_registro(registro, valores);
    // compara o espaco exigido pelos novos nomes com a capacidade do bloco original
    int tamanho = TAM_MINIMO_REGISTRO + strlen(registro->nomePoPs) + strlen(registro->nomePais);
    int64_t posicao = arquivo->indice[posicao_indice].byteoffset;
    if (tamanho <= registro->tamanhoRegistro)
    {
        // volta ao inicio do bloco e preserva seu tamanho para nao deslocar o proximo pop
        if (fseek(arquivo->dados, posicao, SEEK_SET) != 0)
            return 0;
        escrever_registro(arquivo->dados, registro);
    }
    else
    {
        // remove usando o tamanho antigo antes de pedir um bloco maior por worst fit
        remover_registro(arquivo->dados, &arquivo->cabecalho, registro, posicao);
        registro->tamanhoRegistro = tamanho;
        posicao = inserir_pop(arquivo->dados, &arquivo->cabecalho, registro);
    }

    // a mudanca de id pode alterar a ordem do vetor e a mudanca de bloco altera o endereco
    if (id_antigo != registro->idPoPs || posicao != arquivo->indice[posicao_indice].byteoffset)
    {
        retirar_do_indice(arquivo->indice, &arquivo->quantidade, posicao_indice);
        inserir_no_indice(arquivo->indice, &arquivo->quantidade, registro->idPoPs, posicao);
    }
    return !ferror(arquivo->dados);
}

// seleciona pelos criterios e aplica os valores uma vez por pop, sem exigir o id
// libera o vetor de posicoes e os nomes lidos, inclusive se houver erro
// retorna 0 em falha ou 1 com o cursor no fim da busca ou apos a ultima atualizacao
static int atualizar_por_varredura(ArquivoIndexado *arquivo, CriteriosPoPs *criterios,
                                   CriteriosPoPs *valores)
{
    // guarda apenas os enderecos para nao manter todos os nomes em memoria
    int64_t *posicoes = calloc((size_t)arquivo->quantidade + 1, sizeof(*posicoes));
    if (posicoes == NULL)
        return 0;

    RegistroPoP registro;
    int quantidade = 0;
    int64_t offset = TAM_CABECALHO;
    int sucesso = fseek(arquivo->dados, offset, SEEK_SET) == 0;
    // termina a selecao antes de escrever para nao atualizar duas vezes um pop movido adiante
    while (sucesso && offset < arquivo->cabecalho.proxByteOffset)
    {
        if (!ler_registro(arquivo->dados, &registro))
        {
            sucesso = 0;
            break;
        }
        if (registro.removido == '0' && verificar_criterios(criterios, &registro))
        {
            // a selecao nao pode exceder o total de ativos nem atribuir um mesmo id a dois pops
            if (quantidade == arquivo->quantidade || (valores->buscar_id && quantidade > 0))
                sucesso = 0;
            else
                posicoes[quantidade++] = offset;
        }
        // o tamanho fisico inclui os bytes de preenchimento e os blocos removidos tambem contam
        offset += registro.tamanhoRegistro;
        liberar_registro(&registro);
    }

    for (int i = 0; sucesso && i < quantidade; i++)
    {
        // cada escrita pode mover o cursor para outro bloco, por isso retoma pelo endereco salvo
        if (fseek(arquivo->dados, posicoes[i], SEEK_SET) != 0 ||
            !ler_registro(arquivo->dados, &registro))
        {
            sucesso = 0;
            break;
        }

        // a atualizacao anterior pode ter mudado a ordem das chaves no vetor
        int posicao = buscar_no_indice(arquivo->indice, arquivo->quantidade, registro.idPoPs);
        sucesso = atualizar_pop(arquivo, &registro, posicao, valores);
        liberar_registro(&registro);
    }
    free(posicoes);
    return sucesso;
}

// opcao 14 - atualiza os pops em lotes de buscas e novos valores
// mantem o indice de acordo com os ids e enderecos e grava os dois arquivos ao final
void atualiza_registro(void)
{
    ArquivoIndexado arquivo;
    int n;
    if (scanf("%99s %99s %d", arquivo.nome_dados, arquivo.nome_indice, &n) != 3)
    {
        puts("Falha no processamento do arquivo.");
        return;
    }
    // uma reinsercao substitui a entrada antiga e nao aumenta o numero de chaves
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
        // se faltar a segunda lista, os textos da busca ainda precisam ser liberados
        if (scanf("%d", &p) != 1)
        {
            liberar_criterios(&criterios);
            sucesso = 0;
            break;
        }
        CriteriosPoPs valores = ler_criterios(p);

        // a busca por id pode atualizar o unico candidato assim que os filtros forem conferidos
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

        // os valores e os criterios tem alocacoes independentes e valem so para esta solicitacao
        liberar_criterios(&criterios);
        liberar_criterios(&valores);
    }

    finalizar_alteracao_pops(&arquivo, !sucesso);
}
