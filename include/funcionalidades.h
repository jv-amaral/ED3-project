#ifndef FUNCIONALIDADES_H
#define FUNCIONALIDADES_H

#include "estruturas.h"

/**
 * @file
 * main lê o número da opção. Cada função lê os demais argumentos de stdin,
 * processa o lote e escreve o resultado em stdout.
 */

// Opções 1 a 7. Conexões de tamanho fixo, endereçadas por RRN.
void leitura_e_gravacao(void);
void recuperacao_dados(void);
void busca_condicional(void);
void busca_RRN(void);
void remocao_logica(void);
void insercao(void);
void atualizacao_registros(void);

// Opções 8 a 14. Cadastro de PoPs e índice primário por idPoPs.
void create_table(void);
void create_index(void);
void listar_registros(void);
void busca(void);
void remover_registros(void);
void inserir_registros(void);
void atualiza_registro(void);

// Opções 15 e 16. Ordenação, compactação e junção dos arquivos de dados.
void ordenar_arquivo(void);
void juncao_arquivos(void);

// Opções 17 a 20. Consultas sobre o grafo montado a partir dos dois arquivos.
void exibir_grafo(void);
void quantidade_de_ciclos(void);
void fluxo_maximo(void);
void caminho_minimo(void);

#endif
