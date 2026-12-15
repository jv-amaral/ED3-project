#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// opcao 10 - lista os pops ativos na ordem em que aparecem no arquivo de dados
// a listagem independe da ordem das chaves no indice
void listar_registros(void)
{
    char nome_arquivo[100];
    scanf("%99s", nome_arquivo);

    FILE *arquivo = abrir_arquivo(nome_arquivo, "rb");
    if (arquivo == NULL)
        return;

    int encontrados = 0;
    RegistroPoP registro;
    // pula o cabecalho para que o leitor encontre a marca do primeiro registro
    fseek(arquivo, TAM_CABECALHO, SEEK_SET);

    while (ler_registro(arquivo, &registro))
    {
        if (registro.removido == '0')
        {
            imprimir_registro(&registro);
            encontrados++;
        }
        // libera os nomes antes de reutilizar a estrutura na proxima leitura
        // nos registros removidos os dois ponteiros ficam nulos
        liberar_registro(&registro);
    }

    // um cadastro com apenas removidos tambem nao tem resultados
    if (encontrados == 0)
        printf("Registro inexistente.\n");
    fclose(arquivo);
}
