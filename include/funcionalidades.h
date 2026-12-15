#ifndef FUNCIONALIDADES_H
#define FUNCIONALIDADES_H

#include "estruturas.h"

// cada funcao le os argumentos da opcao escolhida no programa principal
// opcoes 1 a 7 - conexoes com registros fixos e acesso por rrn
void leitura_e_gravacao(void);
void recuperacao_dados(void);
void busca_condicional(void);
void busca_RRN(void);
void remocao_logica(void);
void insercao(void);
void atualizacao_registros(void);

// opcoes 8 a 14 - cadastro de pops e indice primario por id
void create_table(void);
void create_index(void);
void listar_registros(void);
void busca(void);
void remover_registros(void);
void inserir_registros(void);
void atualiza_registro(void);

// opcoes 15 e 16 - ordenacao, compactacao e juncao dos arquivos
void ordenar_arquivo(void);
void juncao_arquivos(void);

// opcoes 17 a 20 - consultas ao grafo da rede
void exibir_grafo(void);
void quantidade_de_ciclos(void);
void fluxo_maximo(void);
void caminho_minimo(void);

#endif
