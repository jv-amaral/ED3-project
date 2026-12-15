#include <string.h>
#include <stdlib.h>
#include "escrita.h"

// grava a conexao na posicao atual do arquivo e avanca 18 bytes
// a escrita campo a campo evita gravar espacos de alinhamento da estrutura
void escrever_conexao(FILE *arquivo, RegistroConexao *registro)
{
    fwrite(&registro->removido, sizeof(char), 1, arquivo);
    fwrite(&registro->encadeamento, sizeof(int), 1, arquivo);
    fwrite(&registro->idPoPs, sizeof(int), 1, arquivo);
    fwrite(&registro->idPoPsConectado, sizeof(int), 1, arquivo);
    fwrite(&registro->velocidade, sizeof(int), 1, arquivo);
    fwrite(&registro->unidade_medida, sizeof(char), 1, arquivo);
}

// imprime os quatro campos de uma conexao ativa e coloca a unidade entre aspas
// os marcadores -1 e $ aparecem como nulo na saida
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

// remove a conexao do rrn indicado e a liga ao topo da pilha de removidos
// atualiza o registro e o cabecalho em memoria e deixa o cursor no proximo rrn
void remover_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho,
                     RegistroConexao *registro, int rrn)
{
    // guarda onde a varredura deve continuar depois de sobrescrever a conexao
    long cursor = TAM_CABECALHO_CONEXOES + ((long)rrn + 1) * TAM_REGISTRO_CONEXAO;
    registro->removido = '1';
    // o novo topo aponta para o rrn que estava livre antes desta remocao
    registro->encadeamento = cabecalho->topo_pilha;

    fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO, SEEK_SET);
    fwrite(&registro->removido, sizeof(char), 1, arquivo);
    fwrite(&registro->encadeamento, sizeof(int), 1, arquivo);
    // preserva os cinco bytes de controle e apaga apenas os dados da conexao
    for (int i = TAM_CONTROLE_CONEXAO; i < TAM_REGISTRO_CONEXAO; i++)
        fputc('$', arquivo);

    cabecalho->topo_pilha = rrn;
    cabecalho->nroRegRem++;
    fseek(arquivo, cursor, SEEK_SET);
}

// grava a nova conexao no topo da pilha ou no fim do arquivo
// o cursor termina depois da conexao e o chamador grava o cabecalho atualizado
void inserir_conexao(FILE *arquivo, CabecalhoConexoes *cabecalho, RegistroConexao *registro)
{
    int rrn;
    if (cabecalho->topo_pilha == -1)
    {
        // so uma insercao no fim aumenta o proximo rrn disponivel
        rrn = cabecalho->proxRRN;
        cabecalho->proxRRN++;
    }
    else
    {
        rrn = cabecalho->topo_pilha;
        // pula a marca e le o proximo rrn livre antes de sobrescrever o topo
        fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO + 1, SEEK_SET);
        fread(&cabecalho->topo_pilha, sizeof(int), 1, arquivo);
        cabecalho->nroRegRem--;
        // o contador de pares aumenta no reaproveitamento e nao mede o total de ativos
        cabecalho->nroPares++;
    }

    // a nova conexao fica fora da pilha, mesmo se ocupar um rrn que estava removido
    registro->removido = '0';
    registro->encadeamento = -1;
    fseek(arquivo, TAM_CABECALHO_CONEXOES + (long)rrn * TAM_REGISTRO_CONEXAO, SEEK_SET);
    escrever_conexao(arquivo, registro);
}

// aplica os valores informados a conexao em memoria sem acessar o arquivo
// o marcador -2 preserva o campo anterior, inclusive quando ele ja era nulo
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

// grava um pop ativo no bloco atual e avanca ate o inicio do proximo
// o tamanho recebido deve comportar os campos fixos, os nomes e os delimitadores
// os nomes continuam sob responsabilidade do chamador
void escrever_registro(FILE *arquivo, const RegistroPoP *registro)
{
    char delimitador = '|';
    int tamanho_nome = strlen(registro->nomePoPs);
    int tamanho_pais = strlen(registro->nomePais);

    // a parte fixa ocupa 19 bytes e inclui os dois bytes da sigla sem o terminador
    fwrite(&registro->removido, sizeof(char), 1, arquivo);
    fwrite(&registro->tamanhoRegistro, sizeof(int), 1, arquivo);
    fwrite(&registro->encadeamentoLista, sizeof(int64_t), 1, arquivo);
    fwrite(&registro->idPoPs, sizeof(int), 1, arquivo);
    fwrite(registro->siglaPais, sizeof(char), 2, arquivo);
    // a barra vertical encerra cada nome no disco e sozinha representa um nome nulo
    fwrite(registro->nomePoPs, sizeof(char), tamanho_nome, arquivo);
    fwrite(&delimitador, sizeof(char), 1, arquivo);
    fwrite(registro->nomePais, sizeof(char), tamanho_pais, arquivo);
    fwrite(&delimitador, sizeof(char), 1, arquivo);

    // completa a capacidade do bloco com $ para preservar o endereco do proximo pop
    int utilizado = TAM_MINIMO_REGISTRO + tamanho_nome + tamanho_pais;
    for (int i = utilizado; i < registro->tamanhoRegistro; i++)
        fputc('$', arquivo);

}

// imprime id, nome, pais e sigla de um pop ativo em uma linha
// nomes vazios e sigla preenchida com $ representam campos nulos
void imprimir_registro(RegistroPoP *registro)
{
    printf("%d ", registro->idPoPs);
    printf("%s ", registro->nomePoPs[0] == '\0' ? "NULO" : registro->nomePoPs);
    printf("%s ", registro->nomePais[0] == '\0' ? "NULO" : registro->nomePais);
    printf("%s\n", registro->siglaPais[0] == '$' ? "NULO" : registro->siglaPais);
}

// remove o pop pelo endereco em bytes e atualiza a lista livre no cabecalho em memoria
// deixa o cursor apos o bloco e preserva os nomes em memoria para o chamador liberar
void remover_registro(FILE *arquivo, CabecalhoPoPs *cabecalho,
                      RegistroPoP *registro, int64_t posicao)
{
    // o tamanho original inclui a sobra e permite retomar a leitura no proximo bloco
    int64_t cursor = posicao + registro->tamanhoRegistro;
    int64_t proximo = cabecalho->topoLista;

    char removido = '1';
    // o bloco removido conserva o tamanho e passa a apontar para o antigo topo
    fseek(arquivo, posicao, SEEK_SET);
    fwrite(&removido, sizeof(char), 1, arquivo);
    fwrite(&registro->tamanhoRegistro, sizeof(int), 1, arquivo);
    fwrite(&proximo, sizeof(int64_t), 1, arquivo);
    // apaga os dados sem atingir a marca, o tamanho e o endereco do proximo removido
    for (int i = TAM_CONTROLE_REGISTRO; i < registro->tamanhoRegistro; i++)
        fputc('$', arquivo);

    // a lista segue a ordem das remocoes e a escolha por tamanho fica para a insercao
    cabecalho->topoLista = posicao;
    cabecalho->nroRegRem++;
    cabecalho->nroPoPs--;
    fseek(arquivo, cursor, SEEK_SET);
}

// insere um pop por worst fit e devolve o endereco em bytes para atualizar o indice
// ajusta o tamanho do registro ao bloco usado e o cabecalho em memoria
// ao terminar, o cursor fica apos o pop e o chamador ainda e dono dos nomes
int64_t inserir_pop(FILE *arquivo, CabecalhoPoPs *cabecalho, RegistroPoP *registro)
{
    int64_t posicao = -1;
    int64_t atual = cabecalho->topoLista;
    int64_t anterior = -1;
    int64_t anterior_maior = -1;
    int64_t proximo_maior = -1;
    int tamanho_maior = 0;

    // como a lista nao esta ordenada por tamanho, e preciso examinar todos os blocos
    while (atual != -1)
    {
        int tamanho;
        int64_t proximo;
        // pula a marca de remocao para ler apenas a capacidade e o proximo endereco
        fseek(arquivo, atual + 1, SEEK_SET);
        fread(&tamanho, sizeof(int), 1, arquivo);
        fread(&proximo, sizeof(int64_t), 1, arquivo);
        // a comparacao estrita mantem o primeiro bloco em caso de empate
        // como a remocao insere no topo, esse bloco e o mais recente entre os maiores
        if (tamanho > tamanho_maior)
        {
            tamanho_maior = tamanho;
            posicao = atual;
            // guarda os dois vizinhos do maior bloco para retira-lo sem repetir a busca
            anterior_maior = anterior;
            proximo_maior = proximo;
        }
        anterior = atual;
        atual = proximo;
    }

    if (posicao != -1 && tamanho_maior >= registro->tamanhoRegistro)
    {
        // se o maior bloco esta no topo, o cabecalho passa a apontar para o seguinte
        if (anterior_maior == -1)
            cabecalho->topoLista = proximo_maior;
        else
        {
            // nos demais casos, pula a marca e o tamanho do bloco anterior
            // reescreve so o elo para que ele passe a apontar para o sucessor do escolhido
            fseek(arquivo, anterior_maior + TAM_CONTROLE_INICIAL, SEEK_SET);
            fwrite(&proximo_maior, sizeof(int64_t), 1, arquivo);
        }
        cabecalho->nroRegRem--;
        // mantem o tamanho do bloco inteiro e deixa o escritor preencher a sobra
        registro->tamanhoRegistro = tamanho_maior;
    }
    else
    {
        // se nem o maior bloco serve, anexa o registro sem alterar a lista de removidos
        posicao = cabecalho->proxByteOffset;
        cabecalho->proxByteOffset += registro->tamanhoRegistro;
    }

    // a busca deixou o cursor na lista, por isso volta ao endereco escolhido para gravar
    fseek(arquivo, posicao, SEEK_SET);
    escrever_registro(arquivo, registro);
    cabecalho->nroPoPs++;
    return posicao;
}

// altera apenas os campos indicados em novos valores na copia do pop em memoria
// os nomes sao copiados para que registro e criterios possam ser liberados separadamente
// o chamador recalcula o tamanho antes de gravar e depois libera o registro
void modifica_registro(RegistroPoP *reg, CriteriosPoPs *NovosValores)
{
    if (NovosValores->buscar_id)
    {
        reg->idPoPs = NovosValores->idPoPs;
    }

    // um ponteiro nulo preserva o nome e uma string vazia apaga o valor anterior
    if (NovosValores->nomePoPs != NULL)
    {
        free(reg->nomePoPs);
        if (strcmp(NovosValores->nomePoPs, "") == 0)
        {
            // mesmo um nome vazio precisa de um byte para o terminador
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

    // a sigla tem espaco fixo no registro e usa dois caracteres de preenchimento para nulo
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
