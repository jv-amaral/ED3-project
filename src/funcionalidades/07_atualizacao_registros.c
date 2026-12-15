#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

// opcao 7 - atualiza as conexoes selecionadas e exibe a soma do arquivo alterado
// o tamanho fixo permite manter o rrn de cada conexao
void atualizacao_registros(void)
{
    char nome[100];
    int quantidade_atualizacoes;
    scanf("%99s %d", nome, &quantidade_atualizacoes);
    FILE *arquivo = abrir_arquivo(nome, "rb+");
    if (arquivo == NULL)
        return;

    CabecalhoConexoes cabecalho = ler_cabecalho_conexoes(arquivo);
    alterar_status(arquivo, '0');
    for (int i = 0; i < quantidade_atualizacoes; i++)
    {
        int quantidade_busca;
        int quantidade_campos;
        // a primeira lista seleciona os registros e a segunda indica quais campos mudar
        scanf("%d", &quantidade_busca);
        CriteriosConexoes criterios = ler_criterios_conexoes(quantidade_busca);
        scanf("%d", &quantidade_campos);
        CriteriosConexoes valores = ler_criterios_conexoes(quantidade_campos);

        RegistroConexao registro;
        // cada busca parte do primeiro registro e ja encontra as alteracoes anteriores
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);
        while (ler_conexao(arquivo, &registro))
        {
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
            {
                // os campos omitidos na segunda lista conservam o valor lido do arquivo
                aplicar_atualizacoes_conexao(&registro, &valores);
                // a leitura terminou no inicio da proxima conexao, por isso recua um registro inteiro
                fseek(arquivo, -TAM_REGISTRO_CONEXAO, SEEK_CUR);
                escrever_conexao(arquivo, &registro);
                // o reposicionamento permite voltar da escrita para a leitura sem pular uma conexao
                fseek(arquivo, 0, SEEK_CUR);
            }
        }
    }

    // como nenhum registro mudou de posicao, a pilha e os contadores continuam validos
    cabecalho.status = '1';
    escrever_cabecalho_conexoes(arquivo, &cabecalho);
    fclose(arquivo);
    BinarioNaTela(nome);
}
