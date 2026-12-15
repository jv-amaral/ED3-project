#ifndef ESTRUTURAS_H
#define ESTRUTURAS_H

#include <stdint.h>

// tamanhos em disco sem o alinhamento das estruturas em memoria
// o cabecalho dos pops tem status, dois enderecos de 8 bytes e dois contadores
#define TAM_CABECALHO 25
// marca e tamanho ocupam 5 bytes, com o encadeamento os controles somam 13
#define TAM_CONTROLE_INICIAL 5
#define TAM_CONTROLE_REGISTRO 13
// a parte fixa inclui os controles, o id e a sigla
#define TAM_FIXO_REGISTRO 19
// mesmo vazios, os dois nomes ocupam um delimitador cada
#define TAM_MINIMO_REGISTRO 21

// o indice guarda o status e pares de id de 4 bytes e endereco de 8 bytes
#define TAM_CABECALHO_INDICE 1
#define TAM_REGISTRO_INDICE 12

// o status vale 0 durante a gravacao e 1 ao concluir
// o topo da lista vale -1 quando nao ha blocos livres e o total de pops conta so os ativos
typedef struct
{
    char status;
    int64_t topoLista;
    int64_t proxByteOffset;
    int nroRegRem;
    int nroPoPs;
} CabecalhoPoPs;

// a marca de remocao vale 0 para ativos e 1 para removidos
// a sigla nula ocupa dois caracteres de preenchimento
typedef struct
{
    char removido;
    int tamanhoRegistro; // capacidade do bloco inteiro, inclusive a sobra
    int64_t encadeamentoLista;
    int idPoPs;
    char siglaPais[3]; // dois bytes em disco, mais '\0' em memoria
    char *nomePoPs;
    char *nomePais;
} RegistroPoP;

// cada chave aponta para o primeiro byte do bloco do pop
typedef struct
{
    int idPoPs;
    int64_t byteoffset;
} IndicePoPs;

// o cabecalho de conexoes guarda o status e quatro inteiros de 4 bytes
#define TAM_CABECALHO_CONEXOES 17
// os controles da conexao sao a marca e o rrn do proximo removido
#define TAM_REGISTRO_CONEXAO 18
#define TAM_CONTROLE_CONEXAO 5

// o topo vale -1 quando a pilha esta vazia
// o total de ativos e o proximo rrn menos o numero de removidos
typedef struct
{
    char status;
    int topo_pilha;
    int proxRRN;
    int nroRegRem;
    int nroPares;
} CabecalhoConexoes;

// a velocidade nula vale -1 e a unidade nula vale $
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
