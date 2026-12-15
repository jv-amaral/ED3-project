// Alunos:
// João Vitor Amaral Santos - 16812120
// Victor Hugo Albertino e Silva - 16903448

#include <stdio.h>
#include "funcionalidades.h"

// le uma opcao da entrada padrao e executa a funcao correspondente
// retorna zero mesmo quando nao ha uma opcao valida
int main(void)
{
    int funcionalidade;
    if (scanf("%d", &funcionalidade) != 1)
        return 0;

    // a funcao escolhida le os demais argumentos e processa todo o lote
    switch (funcionalidade)
    {
        case 1:
            leitura_e_gravacao();
            break;
        case 2:
            recuperacao_dados();
            break;
        case 3:
            busca_condicional();
            break;
        case 4:
            busca_RRN();
            break;
        case 5:
            remocao_logica();
            break;
        case 6:
            insercao();
            break;
        case 7:
            atualizacao_registros();
            break;
        case 8:
            create_table();
            break;
        case 9:
            create_index();
            break;
        case 10:
            listar_registros();
            break;
        case 11:
            busca();
            break;
        case 12:
            remover_registros();
            break;
        case 13:
            inserir_registros();
            break;
        case 14:
            atualiza_registro();
            break;
        case 15:
            ordenar_arquivo();
            break;
        case 16:
            juncao_arquivos();
            break;
        case 17:
            exibir_grafo();
            break;
        case 18:
            quantidade_de_ciclos();
            break;
        case 19:
            fluxo_maximo();
            break;
        case 20:
            caminho_minimo();
            break;
    }

    return 0;
}
