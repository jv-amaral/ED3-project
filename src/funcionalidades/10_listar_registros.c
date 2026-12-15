#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

/**
 * Opção 10. Lista os PoPs ativos na ordem física do cadastro.
 * A posição no arquivo pode mudar quando um PoP cresce ou ocupa um espaço livre.
 */
void listar_registros(void)
{
    char nome_arquivo[100];
    scanf("%99s", nome_arquivo);

    FILE *arquivo = abrir_arquivo(nome_arquivo, "rb");
    if (arquivo == NULL)
        return;

    int encontrados = 0;
    RegistroPoP registro;
    fseek(arquivo, TAM_CABECALHO, SEEK_SET);

    while (ler_registro(arquivo, &registro))
    {
        if (registro.removido == '0')
        {
            imprimir_registro(&registro);
            encontrados++;
        }
        liberar_registro(&registro);
    }

    if (encontrados == 0)
        printf("Registro inexistente.\n");
    fclose(arquivo);
}
