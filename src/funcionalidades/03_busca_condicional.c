#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

// opcao 3 - procura conexoes pelos campos informados em cada consulta
// mostra todos os registros ativos que satisfazem o conjunto de criterios
void busca_condicional(void)
{
    char nome[100];
    int quantidade_buscas;
    scanf("%99s %d", nome, &quantidade_buscas);
    FILE *arquivo = abrir_arquivo(nome, "rb");
    if (arquivo == NULL)
        return;

    for (int i = 0; i < quantidade_buscas; i++)
    {
        int quantidade_campos;
        scanf("%d", &quantidade_campos);
        CriteriosConexoes criterios = ler_criterios_conexoes(quantidade_campos);
        RegistroConexao registro;
        // cada consulta precisa do proprio contador, mesmo quando a anterior teve resultados
        int encontrados = 0;
        // volta ao primeiro rrn porque a busca anterior pode ter chegado ao fim do arquivo
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);

        while (ler_conexao(arquivo, &registro))
        {
            // os dados de um removido nao foram carregados pelo leitor
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
            {
                imprimir_conexao(&registro);
                encontrados++;
            }
        }
        if (encontrados == 0)
            printf("Registro inexistente.\n");
        printf("\n");
    }
    fclose(arquivo);
}
