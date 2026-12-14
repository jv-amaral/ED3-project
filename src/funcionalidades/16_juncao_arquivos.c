#include <stdio.h>
#include <string.h>
#include "funcionalidades.h"
#include "arquivos.h"
#include "leitura.h"

// func 16
// junta os arquivos ordenados pelo id do pop, libera os nomes lidos
// e fecha os dois arquivos ao terminar.
void juncao_arquivos(void)
{
    char nome_pops[100], campo_pops[32];
    char nome_con[100], campo_con[32];

    if (scanf("%99s %31s %99s %31s", nome_pops, campo_pops, nome_con, campo_con) != 4 ||
        strcmp(campo_pops, "idPoPs") != 0 || strcmp(campo_con, "idPoPs") != 0)
    {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    FILE *arq_pops = abrir_arquivo(nome_pops, "rb");
    if (arq_pops == NULL)
        return;
    FILE *arq_con = abrir_arquivo(nome_con, "rb");
    if (arq_con == NULL)
    {
        fclose(arq_pops);
        return;
    }

    CabecalhoPoPs cab_pops = ler_cabecalho(arq_pops);
    CabecalhoConexoes cab_con = ler_cabecalho_conexoes(arq_con);
    if (ferror(arq_pops) || ferror(arq_con) || cab_pops.nroPoPs < 0 || cab_con.proxRRN < 0)
    {
        fclose(arq_pops);
        fclose(arq_con);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    RegistroPoP pop;
    RegistroConexao con;
    int tem_pop = ler_registro(arq_pops, &pop);
    int tem_con = ler_conexao(arq_con, &con);
    int encontrados = 0;

    // percorre os dois arquivos ordenados em paralelo (merge join)
    while (tem_pop && tem_con)
    {
        // ignora eventuais registros removidos antes de comparar os ids
        if (pop.removido == '1')
        {
            tem_pop = ler_registro(arq_pops, &pop);
            continue;
        }
        if (con.removido == '1')
        {
            tem_con = ler_conexao(arq_con, &con);
            continue;
        }

        if (pop.idPoPs < con.idPoPs)
        {
            // avanca no arquivo de pops quando nao ha conexao correspondente
            liberar_registro(&pop);
            tem_pop = ler_registro(arq_pops, &pop);
        }
        else if (pop.idPoPs > con.idPoPs)
        {
            // avanca nas conexoes quando nao ha pop correspondente
            tem_con = ler_conexao(arq_con, &con);
        }
        else
        {
            // imprime o pop uma vez seguido de todas as conexoes com o mesmo idpops
            printf("%d %s %s %s", pop.idPoPs,
                   pop.nomePoPs[0] == '\0' ? "NULO" : pop.nomePoPs,
                   pop.nomePais[0] == '\0' ? "NULO" : pop.nomePais,
                   pop.siglaPais[0] == '$' ? "NULO" : pop.siglaPais);

            while (tem_con && (con.removido == '1' || con.idPoPs == pop.idPoPs))
            {
                if (con.removido == '0')
                {
                    printf(" %d ", con.idPoPsConectado);
                    if (con.velocidade == -1)
                        printf("NULO ");
                    else
                        printf("%d ", con.velocidade);

                    if (con.unidade_medida == '$')
                        printf("NULO");
                    else
                        printf("%c", con.unidade_medida);
                }
                tem_con = ler_conexao(arq_con, &con);
            }
            printf("\n");
            encontrados++;

            liberar_registro(&pop);
            tem_pop = ler_registro(arq_pops, &pop);
        }
    }

    if (tem_pop)
        liberar_registro(&pop);
    if (encontrados == 0)
        printf("Registro inexistente.\n");

    fclose(arq_pops);
    fclose(arq_con);
}
