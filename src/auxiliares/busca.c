#include <stdlib.h>
#include <string.h>
#include "busca.h"
#include "leitura.h"
#include "indice.h"

// le a quantidade indicada de pares de campo e valor para conexoes
// devolve os criterios da busca ou as alteracoes sem reter textos alocados
CriteriosConexoes ler_criterios_conexoes(int quantidade)
{
    // o valor -2 distingue um campo omitido de um inteiro nulo, representado por -1
    CriteriosConexoes criterios = {-2, -2, -2, -2};

    for (int i = 0; i < quantidade; i++)
    {
        char campo[30];
        scanf("%29s", campo);
        char *valor = ler_valor();
        int numero = valor[0] == '\0' ? -1 : atoi(valor);

        if (strcmp(campo, "idPoPs") == 0)
            criterios.idPoPs = numero;
        else if (strcmp(campo, "idPoPsConectado") == 0)
            criterios.idPoPsConectado = numero;
        else if (strcmp(campo, "velocidade") == 0)
            criterios.velocidade = numero;
        // a unidade nula precisa coincidir com o caractere de preenchimento usado em disco
        else if (strcmp(campo, "unidadeMedida") == 0)
            criterios.unidadeMedida = valor[0] == '\0' ? '$' : valor[0];
        // apos a conversao, o criterio ja contem o numero ou o caractere da unidade
        free(valor);
    }
    return criterios;
}

// compara os criterios com uma conexao ativa e devolve 1 se todos coincidirem
// ignora campos com -2 e retorna 0 na primeira diferenca
int verificar_conexao(CriteriosConexoes *criterios, RegistroConexao *registro)
{
    if (criterios->idPoPs != -2 && criterios->idPoPs != registro->idPoPs)
        return 0;
    if (criterios->idPoPsConectado != -2 && criterios->idPoPsConectado != registro->idPoPsConectado)
        return 0;
    if (criterios->velocidade != -2 && criterios->velocidade != registro->velocidade)
        return 0;
    if (criterios->unidadeMedida != -2 && criterios->unidadeMedida != registro->unidade_medida)
        return 0;
    return 1;
}

// le os pares de campo e valor de uma busca ou atualizacao de pops
// a quantidade indica quantos pares consumir da entrada padrao
// devolve os criterios com os textos que o chamador libera com liberar_criterios
CriteriosPoPs ler_criterios(int quantidade)
{
    CriteriosPoPs criterios;
    // o indicador separa um id omitido de um id informado com valor nulo
    criterios.buscar_id = 0;
    criterios.idPoPs = -1;
    // um ponteiro nulo omite o campo e uma string vazia representa o valor nulo
    criterios.nomePoPs = NULL;
    criterios.nomePais = NULL;
    criterios.siglaPais = NULL;

    for (int i = 0; i < quantidade; i++)
    {
        char campo[30];
        scanf("%29s", campo);
        char *valor = ler_valor();
        if (valor == NULL)
            break;

        // o id e convertido para inteiro, mas os textos ficam nos criterios ate o fim da busca
        if (strcmp(campo, "idPoPs") == 0)
        {
            criterios.buscar_id = 1;
            criterios.idPoPs = valor[0] == '\0' ? -1 : atoi(valor);
            free(valor);
        }
        else if (strcmp(campo, "nomePoPs") == 0)
        {
            // se o campo se repetir, libera o texto anterior e conserva o ultimo valor
            free(criterios.nomePoPs);
            criterios.nomePoPs = valor;
        }
        else if (strcmp(campo, "nomePais") == 0)
        {
            free(criterios.nomePais);
            criterios.nomePais = valor;
        }
        else if (strcmp(campo, "siglaPais") == 0)
        {
            free(criterios.siglaPais);
            criterios.siglaPais = valor;
        }
        else
            free(valor);
    }
    return criterios;
}

// confere os campos informados nos criterios de um pop ativo
// retorna 1 quando todos coincidem com o registro e 0 na primeira diferenca
int verificar_criterios(CriteriosPoPs *criterios, RegistroPoP *registro)
{
    if (criterios->buscar_id && criterios->idPoPs != registro->idPoPs)
        return 0;
    if (criterios->nomePoPs != NULL && strcmp(criterios->nomePoPs, registro->nomePoPs) != 0)
        return 0;
    if (criterios->nomePais != NULL && strcmp(criterios->nomePais, registro->nomePais) != 0)
        return 0;
    if (criterios->siglaPais != NULL)
    {
        // a sigla nula vem do disco com dois caracteres de preenchimento
        // para comparar com o valor da entrada, usa a string vazia
        char *sigla = registro->siglaPais[0] == '$' ? "" : registro->siglaPais;
        if (strcmp(criterios->siglaPais, sigla) != 0)
            return 0;
    }
    return 1;
}

// busca o id dos criterios entre as entradas validas do indice e le o pop nos dados
// devolve a posicao no vetor ou -1 se a leitura falhar ou o registro nao atender a busca
// no sucesso, o cursor fica apos o bloco e o chamador libera os nomes do registro
int buscar_registro_indexado(FILE *arquivo, IndicePoPs *indice, int quantidade,
                            CriteriosPoPs *criterios, RegistroPoP *registro)
{
    int posicao = buscar_no_indice(indice, quantidade, criterios->idPoPs);
    if (posicao == -1)
        return -1;

    // o indice fornece o endereco absoluto da marca de remocao do candidato
    fseek(arquivo, indice[posicao].byteoffset, SEEK_SET);
    if (!ler_registro(arquivo, registro))
        return -1;
    // mesmo que o id exista, o registro precisa atender aos demais filtros
    if (registro->removido == '0' && verificar_criterios(criterios, registro))
        return posicao;

    // o chamador so recebe os nomes quando a selecao tem sucesso
    liberar_registro(registro);
    return -1;
}

// libera os textos alocados na leitura dos criterios, sem liberar a estrutura do chamador
void liberar_criterios(CriteriosPoPs *criterios)
{
    free(criterios->nomePoPs);
    free(criterios->nomePais);
    free(criterios->siglaPais);
}
