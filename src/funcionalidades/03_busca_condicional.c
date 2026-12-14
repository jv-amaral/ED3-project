#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"
#include "busca.h"

// func 3
// repete a busca no arquivo de conexoes para cada conjunto de criterios.
// cada consulta percorre os registros desde o byte 17.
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
        int encontrados = 0;
        // reinicia a varredura, porque a consulta anterior pode ter chegado ao fim
        fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);

        while (ler_conexao(arquivo, &registro))
        {
            // todos os criterios devem coincidir no mesmo registro ativo
            if (registro.removido == '0' && verificar_conexao(&criterios, &registro))
            {
                imprimir_conexao(&registro);
                encontrados++;
            }
        }
        if (encontrados == 0)
            printf("Registro inexistente.\n");
        // separa a saida de uma busca da seguinte
        printf("\n");
    }
    fclose(arquivo);
}
