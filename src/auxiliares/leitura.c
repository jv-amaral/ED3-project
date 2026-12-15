#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "leitura.h"

/**
 * @file
 * Na leitura do CSV, os campos compartilham a memória da linha. Na leitura
 * de PoPs do binário ou da entrada padrão, cada nome tem sua própria alocação.
 * Essa diferença determina quando usar liberar_registro().
 */

// As opções de inserção usam a rotina da disciplina para os campos curtos
// com tamanho conhecido, como a unidade de medida e a sigla do país.
void ScanQuoteString(char *str)
{
    int R;

    while ((R = getchar()) != EOF && isspace(R))
        ; // Ignora espaços antes do valor.

    if (R == 'N' || R == 'n')
    {
        // O primeiro caractere de NULO já foi consumido.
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
        getchar(); // Consome as aspas finais.
    }
    else if (R != EOF)
    {
        str[0] = R;
        scanf("%s", &str[1]);
    }
    else
    {
        strcpy(str, "");
    }
}

int ler_linha_csv(FILE *csv, char **linha, size_t *capacidade)
{
    size_t tamanho = 0;
    int caractere;

    while ((caractere = fgetc(csv)) != EOF)
    {
        // Reserva também um byte para o terminador '\0'.
        if (tamanho + 1 >= *capacidade)
        {
            size_t nova_capacidade = *capacidade == 0 ? 128 : *capacidade * 2;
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

    if (caractere == EOF && tamanho == 0)
        return 0;
    // Remove o retorno de carro dos arquivos com quebra de linha CRLF.
    if (tamanho > 0 && (*linha)[tamanho - 1] == '\r')
        tamanho--;
    (*linha)[tamanho] = '\0';
    return 1;
}

// Cada vírgula encerra um campo, inclusive quando duas aparecem em sequência.
int separar_campos_csv(char *linha, char *campos[], int max_campos)
{
    int quantidade = 0;
    char *inicio = linha;

    while (quantidade < max_campos)
    {
        campos[quantidade++] = inicio;
        char *virgula = strchr(inicio, ',');
        if (virgula != NULL)
            *virgula = '\0';

        // Campos formados apenas por espaços têm o mesmo valor que um campo vazio.
        char *caractere = inicio;
        while (isspace((unsigned char)*caractere))
            caractere++;
        if (*caractere == '\0')
            inicio[0] = '\0';

        if (virgula == NULL)
            return quantidade;
        // Uma vírgula no fim da linha ainda separa uma última coluna vazia.
        inicio = virgula + 1;
    }
    return -1;
}

char *ler_valor(void)
{
    int caractere;
    do
    {
        caractere = getchar();
    } while (caractere != EOF && isspace((unsigned char)caractere));

    // Dentro de aspas, os espaços fazem parte do valor.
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

    // A palavra "NULO" entre aspas é texto literal.
    valor[tamanho] = '\0';
    if (!entre_aspas && strcmp(valor, "NULO") == 0)
        valor[0] = '\0';
    return valor;
}

// Numa conexão removida, a marca basta para avançar o restante dos 18 bytes.
int ler_conexao(FILE *arquivo, RegistroConexao *registro)
{
    if (fread(&registro->removido, sizeof(char), 1, arquivo) != 1)
        return 0;

    if (registro->removido == '1')
        return fseek(arquivo, TAM_REGISTRO_CONEXAO - 1, SEEK_CUR) == 0;

    return fread(&registro->encadeamento, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->idPoPs, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->idPoPsConectado, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->velocidade, sizeof(int), 1, arquivo) == 1 &&
           fread(&registro->unidade_medida, sizeof(char), 1, arquivo) == 1;
}

RegistroConexao ler_conexao_terminal(void)
{
    RegistroConexao registro;
    registro.removido = '0';
    registro.encadeamento = -1;
    scanf("%d %d", &registro.idPoPs, &registro.idPoPsConectado);
    // Ler a velocidade como texto permite distinguir NULO de uma velocidade zero.
    char *velocidade = ler_valor();
    char unidade[2];
    ScanQuoteString(unidade);

    registro.velocidade = velocidade[0] == '\0' ? -1 : atoi(velocidade);
    registro.unidade_medida = unidade[0] == '\0' ? '$' : unidade[0];
    free(velocidade);
    return registro;
}

/**
 * Lê até '|' sem ultrapassar o bloco atual. Desconta de *restantes os bytes
 * do texto e o delimitador. O chamador libera a string. Retorna NULL se
 * faltar memória ou se o campo terminar sem delimitador.
 */
static char *ler_campo_variavel(FILE *arquivo, int *restantes)
{
    if (*restantes <= 0)
        return NULL;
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

    free(texto);
    return NULL;
}

// Nos PoPs, o tamanho gravado vale para todo o bloco, inclusive o preenchimento
// deixado por um registro menor que reutilizou o espaço.
int ler_registro(FILE *arquivo, RegistroPoP *registro)
{
    // É seguro chamar liberar_registro() mesmo depois de pular um removido.
    registro->nomePoPs = NULL;
    registro->nomePais = NULL;

    if (fread(&registro->removido, sizeof(char), 1, arquivo) != 1)
        return 0;
    if (fread(&registro->tamanhoRegistro, sizeof(int), 1, arquivo) != 1 ||
        registro->tamanhoRegistro < TAM_MINIMO_REGISTRO)
        return 0;

    if (registro->removido == '1')
        return fseek(arquivo, registro->tamanhoRegistro - TAM_CONTROLE_INICIAL, SEEK_CUR) == 0;

    if (fread(&registro->encadeamentoLista, sizeof(int64_t), 1, arquivo) != 1 ||
        fread(&registro->idPoPs, sizeof(int), 1, arquivo) != 1 ||
        fread(registro->siglaPais, sizeof(char), 2, arquivo) != 2)
        return 0;
    registro->siglaPais[2] = '\0';

    // Cada nome consome parte da mesma área variável.
    int sobra = registro->tamanhoRegistro - TAM_FIXO_REGISTRO;
    registro->nomePoPs = ler_campo_variavel(arquivo, &sobra);
    if (registro->nomePoPs == NULL)
        return 0;
    registro->nomePais = ler_campo_variavel(arquivo, &sobra);

    // A sobra depois do segundo '|' pertence a este bloco e deve ser pulada.
    if (registro->nomePais == NULL || (sobra > 0 && fseek(arquivo, sobra, SEEK_CUR) != 0))
    {
        liberar_registro(registro);
        return 0;
    }

    return 1;
}

void liberar_registro(RegistroPoP *registro)
{
    free(registro->nomePoPs);
    free(registro->nomePais);
    registro->nomePoPs = NULL;
    registro->nomePais = NULL;
}

RegistroPoP ler_pop_terminal(void)
{
    RegistroPoP registro;
    scanf("%d", &registro.idPoPs);
    registro.nomePoPs = ler_valor();
    registro.nomePais = ler_valor();
    char sigla[3];
    ScanQuoteString(sigla);

    // Os dois bytes da sigla vão ao arquivo. O terminador só existe em memória.
    memcpy(registro.siglaPais, sigla[0] == '\0' ? "$$" : sigla, 2);
    registro.siglaPais[2] = '\0';

    registro.removido = '0';
    registro.encadeamentoLista = -1;
    registro.tamanhoRegistro = TAM_MINIMO_REGISTRO + strlen(registro.nomePoPs) + strlen(registro.nomePais);
    return registro;
}
