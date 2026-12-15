#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

/**
 * Opção 5. Remove logicamente as conexões selecionadas em cada busca.
 * A última posição liberada fica no topo da pilha para a próxima inserção.
 */
void remocao_logica(void)
{
    char nome[100];
    int quantidade_remocoes;
    scanf("%99s %d", nome, &quantidade_remocoes);
    FILE *arquivo = abrir_arquivo(nome, "rb+");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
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
            // O RRN identifica a posição física, inclusive quando o registro foi removido.
            rrn++;
        }
    }

    // O cabeçalho reúne as remoções de todas as buscas do lote.
    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
