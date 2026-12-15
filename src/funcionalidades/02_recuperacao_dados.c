#include <stdio.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"
#include "escrita.h"

// opcao 2 - mostra as conexoes ativas na ordem dos rrns
// se o arquivo estiver vazio ou so houver removidos, informa que nao ha registros
void recuperacao_dados(void)
{
    char nome[100];
    scanf("%99s", nome);
    FILE *arquivo = abrir_arquivo(nome, "rb");
    if (arquivo == NULL)
        return;

    // a primeira conexao comeca logo depois dos 17 bytes do cabecalho
    fseek(arquivo, TAM_CABECALHO_CONEXOES, SEEK_SET);
    RegistroConexao registro;
    int encontrados = 0;
    while (ler_conexao(arquivo, &registro))
    {
        // o leitor tambem avanca sobre removidos, mas nesse caso so a marca e valida
        if (registro.removido == '0')
        {
            imprimir_conexao(&registro);
            encontrados++;
        }
    }

    if (encontrados == 0)
        printf("Registro inexistente.\n");
    fclose(arquivo);
}
