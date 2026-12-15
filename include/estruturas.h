#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

#include <stdint.h>

/**
 * @file
 * Tamanhos em bytes no arquivo. A leitura e a escrita campo a campo evitam
 * o preenchimento que o compilador pode inserir entre membros da estrutura.
 * O formato usa int de 4 bytes e int64_t de 8. O status do arquivo é '1'
 * após a gravação e '0' durante uma alteração. Nos registros, removido vale
 * '0' para ativos e '1' para espaços livres.
 */

// PoPs. O cabeçalho reúne status, dois endereços de 8 bytes e dois contadores.
#define TAM_CABECALHO 25
// Marca e tamanho ocupam 5 bytes. Com o próximo endereço, os controles somam 13.
#define TAM_CONTROLE_INICIAL 5
#define TAM_CONTROLE_REGISTRO 13
// Os controles, o ID e a sigla formam a parte fixa do registro.
#define TAM_FIXO_REGISTRO 19
// Mesmo com os nomes vazios, cada um ocupa um delimitador '|'.
#define TAM_MINIMO_REGISTRO 21

// O índice tem um byte de status e pares de ID (4 bytes) e endereço (8 bytes).
#define TAM_CABECALHO_INDICE 1
#define TAM_REGISTRO_INDICE 12

/**
 * topoLista aponta para a remoção mais recente ou vale -1 se a lista estiver
 * vazia. proxByteOffset indica onde anexar um registro. nroPoPs conta os ativos.
 */
typedef struct
{
    char status;
    int64_t topoLista;
    int64_t proxByteOffset;
    int nroRegRem;
    int nroPoPs;
} CabecalhoPoPs;

/** Os nomes terminam em '|' no arquivo. Uma sigla nula é gravada como "$$". */
typedef struct
{
    char removido;
    int tamanhoRegistro; // Capacidade do bloco inteiro, inclusive a sobra.
    int64_t encadeamentoLista;
    int idPoPs;
    char siglaPais[3]; // Dois bytes em disco, mais '\0' em memória.
    char *nomePoPs;
    char *nomePais;
} RegistroPoP;

/** A posição em bytes identifica o início do PoP no arquivo de dados. */
typedef struct
{
    int idPoPs;
    int64_t byteoffset;
} IndicePoPs;

// Conexões. O cabeçalho tem um byte de status e quatro inteiros.
#define TAM_CABECALHO_CONEXOES 17
// O registro contém a marca, quatro inteiros e a unidade. Os controles
// são a marca e o RRN da próxima posição livre.
#define TAM_REGISTRO_CONEXAO 18
#define TAM_CONTROLE_CONEXAO 5

/**
 * topo_pilha guarda o último RRN liberado ou -1 quando a pilha está vazia.
 * proxRRN inclui posições removidas. O total de ativos é proxRRN - nroRegRem.
 * nroPares aumenta na importação e no reaproveitamento de uma posição.
 */
typedef struct
{
    char status;
    int topo_pilha;
    int proxRRN;
    int nroRegRem;
    int nroPares;
} CabecalhoConexoes;

/** Uma velocidade nula vale -1 e uma unidade nula vale '$'. */
typedef struct
{
    char removido;
    int encadeamento;
    int idPoPs;
    int idPoPsConectado;
    int velocidade;
    char unidade_medida;
} RegistroConexao;

#endif
