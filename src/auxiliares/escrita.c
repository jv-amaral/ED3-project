#include <string.h>
#include <stdlib.h>
#include "escrita.h"

/**
 * @file
 * As operações de inserção e remoção atualizam o cabeçalho em memória.
 * Cada funcionalidade grava o cabeçalho ao concluir o lote. No caso dos
 * PoPs, a mesma operação também precisa atualizar o índice.
 */

void escrever_conexao(FILE *arquivo, RegistroConexao *registro)
{
    fwrite(&registro->removido, sizeof(char), 1, arquivo);
    fwrite(&registro->encadeamento, sizeof(int), 1, arquivo);
    fwrite(&registro->idPoPs, sizeof(int), 1, arquivo);
    fwrite(&registro->idPoPsConectado, sizeof(int), 1, arquivo);
    fwrite(&registro->velocidade, sizeof(int), 1, arquivo);
    fwrite(&registro->unidade_medida, sizeof(char), 1, arquivo);
}

void imprimir_conexao(RegistroConexao *registro)
{
    printf("%d %d ", registro->idPoPs, registro->idPoPsConectado);
    if (registro->velocidade == -1)
        printf("NULO ");
    else
        printf("%d ", registro->velocidade);

    if (registro->unidade_medida == '$')
        printf("NULO\n");
    else
        printf("\"%c\"\n", registro->unidade_medida);
}

// A pilha usa os próprios registros removidos. Cada posição livre guarda o
// RRN da próxima, e o cabeçalho guarda apenas o topo.
void remover_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho,
                     RegistroConexao *registro, int rrn)
{
    // A varredura que pediu a remoção continua no próximo RRN.
    long cursor = TAM_CABECALHO_CONEXOES + ((long)rrn + 1) * TAM_REGISTRO_CONEXAO;
    registro->removido = '1';
    registro->encadeamento = cabecalho->topo_pilha;

    fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO, SEEK_SET);
    fwrite(&registro->removido, sizeof(char), 1, arquivo);
    fwrite(&registro->encadeamento, sizeof(int), 1, arquivo);
    // A marca e o encadeamento precisam sobreviver ao preenchimento.
    for (int i = TAM_CONTROLE_CONEXAO; i < TAM_REGISTRO_CONEXAO; i++)
        fputc('$', arquivo);

    cabecalho->topo_pilha = rrn;
    cabecalho->nroRegRem++;
    fseek(arquivo, cursor, SEEK_SET);
}

void inserir_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho, RegistroConexao *registro)
{
    int rrn;
    if (cabecalho->topo_pilha == -1)
    {
        rrn = cabecalho->proxRRN;
        cabecalho->proxRRN++;
    }
    else
    {
        rrn = cabecalho->topo_pilha;
        fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO + 1, SEEK_SET);
        // Lê o próximo elo antes que a nova conexão sobrescreva o topo.
        fread(&cabecalho->topo_pilha, sizeof(int), 1, arquivo);
        cabecalho->nroRegRem--;
        cabecalho->nroPares++;
    }

    // Um registro ativo fica fora da pilha.
    registro->removido = '0';
    registro->encadeamento = -1;
    fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO, SEEK_SET);
    escrever_conexao(arquivo, registro);
}

void aplicar_atualizacoes_conexao(RegistroConexao *registro, CriteriosConexoes *valores)
{
    if (valores->idPoPs != -2)
        registro->idPoPs = valores->idPoPs;
    if (valores->idPoPsConectado != -2)
        registro->idPoPsConectado = valores->idPoPsConectado;
    if (valores->velocidade != -2)
        registro->velocidade = valores->velocidade;
    if (valores->unidadeMedida != -2)
        registro->unidade_medida = valores->unidadeMedida;
}

// Os nomes terminam em '|' no arquivo. Mesmo um nome nulo tem delimitador.
void escrever_registro(FILE *arquivo, const RegistroPoP *registro)
{
    char delimitador = '|';
    int tamanho_nome = strlen(registro->nomePoPs);
    int tamanho_pais = strlen(registro->nomePais);

    fwrite(&registro->removido, sizeof(char), 1, arquivo);
    fwrite(&registro->tamanhoRegistro, sizeof(int), 1, arquivo);
    fwrite(&registro->encadeamentoLista, sizeof(int64_t), 1, arquivo);
    fwrite(&registro->idPoPs, sizeof(int), 1, arquivo);
    fwrite(registro->siglaPais, sizeof(char), 2, arquivo);
    fwrite(registro->nomePoPs, sizeof(char), tamanho_nome, arquivo);
    fwrite(&delimitador, sizeof(char), 1, arquivo);
    fwrite(registro->nomePais, sizeof(char), tamanho_pais, arquivo);
    fwrite(&delimitador, sizeof(char), 1, arquivo);

    // Preserva a capacidade do bloco para manter os endereços dos PoPs seguintes.
    int utilizado = TAM_MINIMO_REGISTRO + tamanho_nome + tamanho_pais;
    for (int i = utilizado; i < registro->tamanhoRegistro; i++)
        fputc('$', arquivo);

}

void imprimir_registro(RegistroPoP *registro)
{
    printf("%d ", registro->idPoPs);
    printf("%s ", registro->nomePoPs[0] == '\0' ? "NULO" : registro->nomePoPs);
    printf("%s ", registro->nomePais[0] == '\0' ? "NULO" : registro->nomePais);
    printf("%s\n", registro->siglaPais[0] == '$' ? "NULO" : registro->siglaPais);
}

// A remoção preserva o tamanho e encadeia o bloco no início da lista livre.
// Assim, a ordem da lista acompanha a das remoções, da mais recente à mais antiga.
void remover_registro(FILE *arquivo, CabecalhoPoPs *cabecalho,
                      RegistroPoP *registro, int64_t posicao)
{
    int64_t cursor = posicao + registro->tamanhoRegistro;
    int64_t proximo = cabecalho->topoLista;

    char removido = '1';
    fseek(arquivo, posicao, SEEK_SET);
    fwrite(&removido, sizeof(char), 1, arquivo);
    fwrite(&registro->tamanhoRegistro, sizeof(int), 1, arquivo);
    fwrite(&proximo, sizeof(int64_t), 1, arquivo);
    for (int i = TAM_CONTROLE_REGISTRO; i < registro->tamanhoRegistro; i++)
        fputc('$', arquivo);

    cabecalho->topoLista = posicao;
    cabecalho->nroRegRem++;
    cabecalho->nroPoPs--;
    fseek(arquivo, cursor, SEEK_SET);
}

// O Worst Fit percorre a lista inteira. Guardar o elo anterior e o seguinte
// permite retirar o maior bloco sem percorrer a lista outra vez.
int64_t inserir_pop(FILE *arquivo, CabecalhoPoPs *cabecalho, RegistroPoP *registro)
{
    int64_t posicao = -1;
    int64_t atual = cabecalho->topoLista;
    int64_t anterior = -1;
    int64_t anterior_maior = -1;
    int64_t proximo_maior = -1;
    int tamanho_maior = 0;

    // Em um empate, a comparação estrita preserva o bloco removido mais recentemente.
    while (atual != -1)
    {
        int tamanho;
        int64_t proximo;
        fseek(arquivo, atual + 1, SEEK_SET);
        fread(&tamanho, sizeof(int), 1, arquivo);
        fread(&proximo, sizeof(int64_t), 1, arquivo);
        if (tamanho > tamanho_maior)
        {
            tamanho_maior = tamanho;
            posicao = atual;
            anterior_maior = anterior;
            proximo_maior = proximo;
        }
        anterior = atual;
        atual = proximo;
    }

    if (posicao != -1 && tamanho_maior >= registro->tamanhoRegistro)
    {
        // Se o bloco é o primeiro, o elo que muda está no cabeçalho.
        if (anterior_maior == -1)
            cabecalho->topoLista = proximo_maior;
        else
        {
            fseek(arquivo, anterior_maior + TAM_CONTROLE_INICIAL, SEEK_SET);
            fwrite(&proximo_maior, sizeof(int64_t), 1, arquivo);
        }
        cabecalho->nroRegRem--;
        // O espaço excedente continua fazendo parte do bloco ocupado.
        registro->tamanhoRegistro = tamanho_maior;
    }
    else
    {
        posicao = cabecalho->proxByteOffset;
        cabecalho->proxByteOffset += registro->tamanhoRegistro;
    }

    fseek(arquivo, posicao, SEEK_SET);
    escrever_registro(arquivo, registro);
    cabecalho->nroPoPs++;
    return posicao;
}

// Os novos nomes são cópias. Assim, o registro e os critérios podem ser
// liberados de forma independente depois da atualização.
void modifica_registro(RegistroPoP *reg, CriteriosPoPs *NovosValores)
{
    if (NovosValores->buscar_id)
    {
        reg->idPoPs = NovosValores->idPoPs;
    }

    if (NovosValores->nomePoPs != NULL)
    {
        free(reg->nomePoPs);
        if (strcmp(NovosValores->nomePoPs, "") == 0)
        {
            // Uma string vazia ainda precisa de um byte para o terminador.
            reg->nomePoPs = malloc(1);
            reg->nomePoPs[0] = '\0';
        }
        else
        {
            reg->nomePoPs = malloc(strlen(NovosValores->nomePoPs) + 1);
            strcpy(reg->nomePoPs, NovosValores->nomePoPs);
        }
    }

    if (NovosValores->nomePais != NULL)
    {
        free(reg->nomePais);
        if (strcmp(NovosValores->nomePais, "") == 0)
        {
            reg->nomePais = malloc(1);
            reg->nomePais[0] = '\0';
        }
        else
        {
            reg->nomePais = malloc(strlen(NovosValores->nomePais) + 1);
            strcpy(reg->nomePais, NovosValores->nomePais);
        }
    }

    // A sigla é um campo fixo. Dois caracteres de preenchimento indicam NULO.
    if (NovosValores->siglaPais != NULL)
    {
        if (strcmp(NovosValores->siglaPais, "") == 0)
        {
            reg->siglaPais[0] = '$';
            reg->siglaPais[1] = '$';
            reg->siglaPais[2] = '\0';
        }
        else
        {
            strcpy(reg->siglaPais, NovosValores->siglaPais);
        }
    }
}
