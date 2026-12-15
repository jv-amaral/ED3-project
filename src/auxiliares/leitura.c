#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "leitura.h"

// le a unidade ou a sigla da entrada padrao e representa nulo por uma string vazia
// o chamador reserva em str espaco para o valor e o terminador
void ScanQuoteString(char *str)
{
    int R;

    while ((R = getchar()) != EOF && isspace(R))
        ; // ignora espacos antes do valor

    if (R == 'N' || R == 'n')
    {
        // a primeira letra de nulo ja foi lida e as outras tres ainda estao na entrada
        getchar();
        getchar();
        getchar();
        strcpy(str, "");
    }
    else if (R == '\"')
    {
        if (scanf("%[^\"]", str) != 1)
        {
            strcpy(str, "");
        }
        getchar(); // consome as aspas finais
    }
    else if (R != EOF)
    {
        // sem aspas, o primeiro caractere ja faz parte do texto
        str[0] = R;
        scanf("%s", &str[1]);
    }
    else
    {
        strcpy(str, "");
    }
}

// le uma linha do csv sem a quebra final e atualiza o ponteiro e a capacidade
// na primeira chamada, a linha pode ser nula com capacidade zero
// o chamador reutiliza e libera a linha, mesmo se a realocacao falhar
// retorna 1 para uma linha lida, 0 no fim do arquivo ou -1 se faltar memoria
int ler_linha_csv(FILE *csv, char **linha, size_t *capacidade)
{
    size_t tamanho = 0;
    int caractere;

    while ((caractere = fgetc(csv)) != EOF)
    {
        // a reserva inclui o terminador mesmo quando a linha ocupa todo o espaco anterior
        if (tamanho + 1 >= *capacidade)
        {
            size_t nova_capacidade = *capacidade == 0 ? 128 : *capacidade * 2;
            // mantem o ponteiro anterior valido ate confirmar que a realocacao deu certo
            char *nova_linha = realloc(*linha, nova_capacidade);
            if (nova_linha == NULL)
                return -1;
            *linha = nova_linha;
            *capacidade = nova_capacidade;
        }
        if (caractere == '\n')
            break;
        (*linha)[tamanho++] = (char)caractere;
    }

    // uma ultima linha sem quebra tambem deve ser processada
    if (caractere == EOF && tamanho == 0)
        return 0;
    // remove o retorno de carro de uma quebra de linha no formato crlf
    if (tamanho > 0 && (*linha)[tamanho - 1] == '\r')
        tamanho--;
    (*linha)[tamanho] = '\0';
    return 1;
}

// separa as colunas do csv na propria linha e guarda seus inicios no vetor campos
// os ponteiros valem ate a proxima alteracao da linha e nao devem ser liberados a parte
// retorna o numero de colunas ou -1 se ultrapassar o limite de campos
int separar_campos_csv(char *linha, char *campos[], int max_campos)
{
    int quantidade = 0;
    char *inicio = linha;

    while (quantidade < max_campos)
    {
        campos[quantidade++] = inicio;
        // substitui cada virgula por um terminador sem perder campos consecutivos vazios
        char *virgula = strchr(inicio, ',');
        if (virgula != NULL)
            *virgula = '\0';

        // um campo so de espacos equivale a um campo vazio, mas um nome mantem os espacos
        char *caractere = inicio;
        while (isspace((unsigned char)*caractere))
            caractere++;
        if (*caractere == '\0')
            inicio[0] = '\0';

        if (virgula == NULL)
            return quantidade;
        // uma virgula no fim da linha ainda separa uma ultima coluna vazia
        inicio = virgula + 1;
    }
    return -1;
}

// le um valor da entrada padrao e devolve um texto que o chamador deve liberar
// se faltar memoria, descarta a leitura parcial e retorna null
char *ler_valor(void)
{
    int caractere;
    do
    {
        caractere = getchar();
    } while (caractere != EOF && isspace((unsigned char)caractere));

    // entre aspas, os espacos fazem parte do valor e so as aspas finais encerram o texto
    int entre_aspas = caractere == '"';
    if (entre_aspas)
        caractere = getchar();

    size_t capacidade = 64;
    size_t tamanho = 0;
    char *valor = malloc(capacidade);
    if (valor == NULL)
        return NULL;

    while (caractere != EOF)
    {
        if ((entre_aspas && caractere == '"') ||
            (!entre_aspas && isspace((unsigned char)caractere)))
            break;

        // aumenta a reserva antes de ocupar o byte necessario ao terminador
        if (tamanho + 1 == capacidade)
        {
            capacidade *= 2;
            char *novo = realloc(valor, capacidade);
            if (novo == NULL)
            {
                free(valor);
                return NULL;
            }
            valor = novo;
        }
        valor[tamanho++] = (char)caractere;
        caractere = getchar();
    }

    // entre aspas, a palavra nulo e texto literal
    // sem aspas, o marcador de valor ausente vira uma string vazia
    valor[tamanho] = '\0';
    if (!entre_aspas && strcmp(valor, "NULO") == 0)
        valor[0] = '\0';
    return valor;
}

// le a conexao na posicao atual e avanca ate o inicio do proximo rrn
// retorna 1 para ativos e removidos e 0 no fim do arquivo ou em falha de leitura
int ler_conexao(FILE *arquivo, RegistroConexao *registro)
{
    if (fread(&registro->removido, sizeof(char), 1, arquivo) != 1)
        return 0;

    // no removido, so a marca e valida e o salto desconta esse byte ja consumido
    if (registro->removido == '1')
        return fseek(arquivo, TAM_REGISTRO_CONEXAO - 1, SEEK_CUR) == 0;

    // uma conexao ativa exige a leitura de todos os campos nos tamanhos usados em disco
    return fread(&registro->encadeamento, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->idPoPs, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->idPoPsConectado, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->velocidade, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->unidade_medida, sizeof(char), 1, arquivo) == 1;
}

// le os dois ids, a velocidade e a unidade e devolve uma conexao pronta para inserir
// a propria funcao libera o texto temporario da velocidade
RegistroConexao ler_conexao_terminal(void)
{
    RegistroConexao registro;
    registro.removido = '0';
    registro.encadeamento = -1;
    scanf("%d %d", &registro.idPoPs, &registro.idPoPsConectado);
    // a leitura como texto permite distinguir uma velocidade zero de uma velocidade nula
    char *velocidade = ler_valor();
    char unidade[2];
    ScanQuoteString(unidade);

    // os valores ausentes usam os mesmos marcadores gravados na importacao do csv
    registro.velocidade = velocidade[0] == '\0' ? -1 : atoi(velocidade);
    registro.unidade_medida = unidade[0] == '\0' ? '$' : unidade[0];
    free(velocidade);
    return registro;
}

// le um nome ate a barra vertical sem ultrapassar os bytes restantes do bloco
// desconta o nome e o delimitador de restantes e deixa o cursor apos a barra
// devolve o texto para o chamador liberar ou null se faltar memoria ou delimitador
static char *ler_campo_variavel(FILE *arquivo, int *restantes)
{
    if (*restantes <= 0)
        return NULL;
    // o byte do delimitador no arquivo da lugar ao terminador na string em memoria
    char *texto = malloc(*restantes);
    if (texto == NULL)
        return NULL;

    int tamanho = 0;
    int caractere;
    while (tamanho < *restantes && (caractere = fgetc(arquivo)) != EOF)
    {
        if (caractere == '|')
        {
            texto[tamanho] = '\0';
            *restantes -= tamanho + 1;
            return texto;
        }
        texto[tamanho++] = (char)caractere;
    }

    // se a barra nao apareceu dentro do bloco, descarta o texto incompleto
    free(texto);
    return NULL;
}

// le o pop na posicao atual do arquivo e deixa o cursor no inicio do bloco seguinte
// retorna 1 se leu ou pulou um registro e 0 no fim do arquivo ou em caso de erro
// o chamador libera os nomes de cada leitura bem sucedida com liberar_registro
int ler_registro(FILE *arquivo, RegistroPoP *registro)
{
    // inicializa os ponteiros para que tambem seja seguro liberar um registro removido
    registro->nomePoPs = NULL;
    registro->nomePais = NULL;

    if (fread(&registro->removido, sizeof(char), 1, arquivo) != 1)
        return 0;
    // ate um pop sem nomes precisa da parte fixa e dos dois delimitadores
    if (fread(&registro->tamanhoRegistro, sizeof(int), 1, arquivo) != 1 ||
        registro->tamanhoRegistro < TAM_MINIMO_REGISTRO)
        return 0;

    // a marca e o tamanho ja consumiram cinco bytes do bloco removido
    if (registro->removido == '1')
        return fseek(arquivo, registro->tamanhoRegistro - TAM_CONTROLE_INICIAL, SEEK_CUR) == 0;

    if (fread(&registro->encadeamentoLista, sizeof(int64_t), 1, arquivo) != 1 ||
        fread(&registro->idPoPs, sizeof(int), 1, arquivo) != 1 ||
        fread(registro->siglaPais, sizeof(char), 2, arquivo) != 2)
        return 0;
    // o arquivo guarda apenas os dois bytes da sigla
    registro->siglaPais[2] = '\0';

    // desconta a parte fixa e limita os dois nomes ao espaco do bloco atual
    int sobra = registro->tamanhoRegistro - TAM_FIXO_REGISTRO;
    registro->nomePoPs = ler_campo_variavel(arquivo, &sobra);
    if (registro->nomePoPs == NULL)
        return 0;
    registro->nomePais = ler_campo_variavel(arquivo, &sobra);

    // a sobra depois da segunda barra pertence ao bloco reaproveitado
    // se a leitura ou o salto falhar, libera os nomes que ja foram alocados
    if (registro->nomePais == NULL || (sobra > 0 && fseek(arquivo, sobra, SEEK_CUR) != 0))
    {
        liberar_registro(registro);
        return 0;
    }

    return 1;
}

// libera os nomes obtidos do binario ou da entrada padrao e limpa os ponteiros
// na importacao do csv, os nomes pertencem a linha e nao passam por esta funcao
void liberar_registro(RegistroPoP *registro)
{
    free(registro->nomePoPs);
    free(registro->nomePais);
    registro->nomePoPs = NULL;
    registro->nomePais = NULL;
}

// le id, nome do pop, pais e sigla e devolve um registro ativo para insercao
// o chamador libera os dois nomes com liberar_registro depois de usar o pop
RegistroPoP ler_pop_terminal(void)
{
    RegistroPoP registro;
    scanf("%d", &registro.idPoPs);
    registro.nomePoPs = ler_valor();
    registro.nomePais = ler_valor();
    char sigla[3];
    ScanQuoteString(sigla);

    // a sigla nula ocupa dois bytes de preenchimento e o terminador fica so na memoria
    memcpy(registro.siglaPais, sigla[0] == '\0' ? "$$" : sigla, 2);
    registro.siglaPais[2] = '\0';

    registro.removido = '0';
    registro.encadeamentoLista = -1;
    // os delimitadores ja fazem parte do tamanho minimo, mesmo quando os nomes sao vazios
    registro.tamanhoRegistro = TAM_MINIMO_REGISTRO + strlen(registro.nomePoPs) + strlen(registro.nomePais);
    return registro;
}
