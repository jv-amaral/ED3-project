#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// opcao 6 - insere as conexoes lidas da entrada padrao e exibe a soma do binario
// usa os rrns livres antes de acrescentar registros ao fim do arquivo
void insercao(void)
{
    char nome[100];
    int quantidade;
    scanf("%99s %d", nome, &quantidade);
    FILE *arquivo = abrir_arquivo(nome, "rb+");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    // o status permanece em zero durante todo o lote
    alterar_status(arquivo, '0');
    for (int i = 0; i < quantidade; i++)
    {
        RegistroConexao registro = ler_conexao_terminal();
        // cada insercao atualiza o topo em memoria para a proxima aproveitar outro rrn
        inserir_conexao(arquivo, &cabecalho, &registro);
    }

    // o cabecalho final precisa refletir tanto os espacos usados quanto os novos rrns
    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
