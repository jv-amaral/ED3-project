#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

// opcao 5 - remove logicamente as conexoes selecionadas em cada busca
// empilha os rrns livres e exibe a soma do binario ao final do lote
void remocao_logica(void)
{
    char nome[100];
    int quantidade_remocoes;
    scanf("%99s %d", nome, &quantidade_remocoes);
    FILE *arquivo = abrir_arquivo(nome, "rb+");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    // marca o arquivo antes da primeira alteracao para sinalizar uma escrita interrompida
    alterar_status(arquivo, '0');

    for (int i = 0; i < quantidade_remocoes; i++)
    {
        int quantidade_campos;
        scanf("%d", &quantidade_campos);
        CriteriosConexoes criterios = ler_criterios_conexoes(quantidade_campos);
        RegistroConexao registro;
        // reinicia o rrn junto com o cursor para que ambos indiquem a mesma posicao
        int rrn = 0;
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);

        while (ler_conexao(arquivo, &registro))
        {
            // uma conexao removida em outra busca nao pode entrar duas vezes na pilha
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
                remover_conexao(arquivo, &cabecalho, &registro, rrn);
            // mesmo quando o leitor pula um removido, a posicao fisica continua contando
            rrn++;
        }
    }

    // grava de uma vez o novo topo, os contadores acumulados e o status consistente
    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
