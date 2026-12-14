#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

// func 5
// procura as conexoes que devem ser removidas e coloca seus rrns na pilha.
// a saida mostra o arquivo depois das alteracoes.
void remocao_logica(void)
{
    char nome[100];
    int quantidade_remocoes;
    scanf("%99s %d", nome, &quantidade_remocoes);
    FILE *arquivo = abrir_arquivo(nome, "rb+");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    // marca a alteracao antes de percorrer e sobrescrever os registros encontrados
    alterar_status(arquivo, '0');

    for (int i = 0; i < quantidade_remocoes; i++)
    {
        int quantidade_campos;
        scanf("%d", &quantidade_campos);
        CriteriosConexoes criterios = ler_criterios_conexoes(quantidade_campos);
        RegistroConexao registro;
        int rrn = 0;
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);

        while (ler_conexao(arquivo, &registro))
        {
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
                remover_conexao(arquivo, &cabecalho, &registro, rrn);
            // o rrn cresce mesmo quando a leitura pulou um removido
            rrn++;
        }
    }

    // o topo e os contadores acumulam as remocoes de todas as solicitacoes
    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
