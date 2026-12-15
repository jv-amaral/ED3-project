#include <stdlib.h>
#include <string.h>
#include "busca.h"
#include "leitura.h"
#include "indice.h"

/**
 * @file
 * Buscas e atualizações usam os mesmos pares de campo e valor. Um campo
 * omitido fica fora das comparações e mantém o valor anterior na atualização.
 */

CriteriosConexoes ler_criterios_conexoes(int quantidade)
{
    // Omitido vale -2. NULO vale -1 para números e '$' para a unidade.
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
        else if (strcmp(campo, "unidadeMedida") == 0)
            criterios.unidadeMedida = valor[0] == '\0' ? '$' : valor[0];
        free(valor);
    }
    return criterios;
}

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

// O ID tem um indicador próprio. Para os textos, NULL indica ausência do
// campo nos critérios e a string vazia representa uma busca por NULO.
CriteriosPoPs ler_criterios(int quantidade)
{
    CriteriosPoPs criterios;
    criterios.buscar_id = 0;
    criterios.idPoPs = -1;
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

        if (strcmp(campo, "idPoPs") == 0)
        {
            criterios.buscar_id = 1;
            criterios.idPoPs = valor[0] == '\0' ? -1 : atoi(valor);
            free(valor);
        }
        else if (strcmp(campo, "nomePoPs") == 0)
        {
            // Quando o campo se repete, vale a última ocorrência.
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
        // A sigla nula vem do arquivo como "$$" e da entrada como texto vazio.
        char *sigla = registro->siglaPais[0] == '$' ? "" : registro->siglaPais;
        if (strcmp(criterios->siglaPais, sigla) != 0)
            return 0;
    }
    return 1;
}

// Uma chave no índice aponta para um único candidato. A leitura do cadastro
// confirma se o registro está ativo e se atende aos demais critérios.
int buscar_registro_indexado(FILE *arquivo, IndicePoPs *indice, int quantidade,
                            CriteriosPoPs *criterios, RegistroPoP *registro)
{
    int posicao = buscar_no_indice(indice, quantidade, criterios->idPoPs);
    if (posicao == -1)
        return -1;

    fseek(arquivo, indice[posicao].byteoffset, SEEK_SET);
    if (!ler_registro(arquivo, registro))
        return -1;
    if (registro->removido == '0' && verificar_criterios(criterios, registro))
        return posicao;

    // Só transferimos os nomes ao chamador quando a seleção tem sucesso.
    liberar_registro(registro);
    return -1;
}

void liberar_criterios(CriteriosPoPs *criterios)
{
    free(criterios->nomePoPs);
    free(criterios->nomePais);
    free(criterios->siglaPais);
}
