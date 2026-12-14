#!/usr/bin/env bash
# executa os casos locais em um diretorio temporario. o zip da disciplina e opcional.
set -euo pipefail
programa="$(cd "$(dirname "$0")/.." && pwd)/programaTrab"
zip=""
if [[ $# == 1 ]]; then
    zip=$(realpath "$1")
fi
pasta=$(mktemp -d)
trap 'rm -rf -- "$pasta"' EXIT
cd "$pasta"

# envia um comando ao programa e devolve a saida sem remover quebras de linha.
executar() {
    printf '%s\n' "$1" | timeout 10 "$programa"
}

# compara inclusive a ultima quebra de linha. uma diferenca interrompe a bateria.
conferir() {
    executar "$1" > obtido
    printf '%s' "$2" > esperado
    diff -u esperado obtido
}

# no primeiro caminho, a busca pode usar 3-5. para chegar a dois, precisa
# redirecionar esse fluxo por 3-4 e deixar 5 livre para o caminho por 2.
echo 'idPoPs,nomePoPs,nomePais,siglaPais' > pops.csv
for i in {1..11}; do echo "$i,P$i,," >> pops.csv; done
cat > con.csv <<'CSV'
idPoPs,idPoPsConectado,velocidade,unidadeMedida
1,2,1,M
1,3,1,M
2,5,1,M
3,4,1,M
3,5,1,M
4,6,1,M
5,6,1,M
7,8,3000000,G
8,9,,G
9,10,0,M
CSV
executar '1 con.csv c.bin' > /dev/null
executar '8 pops.csv p.bin' > /dev/null
grafo='p.bin idPoPs c.bin idPoPs'
conferir "19 $grafo 10
1 1 6
2 6 1
3 7 8
4 1 11
5 1 99
6 7 9
7 9 10
8 2 2
9 99 99
10 1 6" 'Fluxo máximo entre 1 e 6: 2 Mbps
Fluxo máximo entre 6 e 1: 2 Mbps
Fluxo máximo entre 7 e 8: 3072000000 Mbps
Fluxo máximo entre 1 e 11: -1
Fluxo máximo entre 1 e 99: -1
Fluxo máximo entre 7 e 9: -1
Fluxo máximo entre 9 e 10: 0 Mbps
Fluxo máximo entre 2 e 2: 0 Mbps
Fluxo máximo entre 99 e 99: -1
Fluxo máximo entre 1 e 6: 2 Mbps
'
conferir "19 $grafo 0" ''
for consulta in '-1' '1 1 2' '1 1 x 3'; do
    conferir "19 $grafo $consulta" $'Falha na execução da funcionalidade.\n'
done
conferir "20 $grafo 1 1 1 6 2" $'Comprimento do caminho entre 1 e 6 parando em 2: 3 Mbps\n'

# os dois formatos devem preservar o original mesmo com outros nomes para ele.
for tipo in 1 2; do
    if [[ $tipo == 1 ]]; then entrada=c.bin; else entrada=p.bin; fi
    cp "$entrada" copia
    ln "$entrada" "fisico$tipo"
    ln -s "$entrada" "simbolico$tipo"
    for saida in "$entrada" "./$entrada" "fisico$tipo" "simbolico$tipo"; do
        conferir "15 $entrada $tipo $saida 1 1 idPoPs" $'Falha no processamento do arquivo.\n'
        cmp "$entrada" copia
    done
done

# comeca com um indice vazio e intercala blocos ativos, removidos e com sobra.
head -n 1 pops.csv > vazio.csv
executar '8 vazio.csv v.bin' > /dev/null
executar '9 v.bin i.bin' > /dev/null
conferir '11 v.bin i.bin 1 1 idPoPs 1' $'Registro inexistente.\n\n'
executar '13 v.bin i.bin 4 1 "PRIMEIRO" NULO NULO 2 "B" NULO NULO 3 "C" NULO NULO 4 "D" NULO NULO' > /dev/null
executar '12 v.bin i.bin 2 1 idPoPs 1 1 idPoPs 3' > /dev/null
executar '13 v.bin i.bin 1 5 "E" NULO NULO' > /dev/null
conferir '10 v.bin' $'5 E NULO NULO\n2 B NULO NULO\n4 D NULO NULO\n'
executar '14 v.bin i.bin 1 1 idPoPs 2 1 nomePoPs "SEGUNDO"' > /dev/null
conferir '11 v.bin i.bin 1 1 idPoPs 2' $'2 SEGUNDO NULO NULO\n\n'
executar '9 v.bin novo.bin' > /dev/null
cmp i.bin novo.bin
echo 'Casos locais passaram.'

if [[ -n $zip ]]; then
    for nome in pops pops_ord pops_ord_sem_conexao conecta_treated conecta_ord_treated; do
        unzip -p "$zip" "$nome.bin" > "$nome.bin"
    done
    executar '15 pops.bin 2 p.bin 1 1 idPoPs' > /dev/null
    executar '15 conecta_treated.bin 1 c.bin 2 1 idPoPs 2 idPoPsConectado' > /dev/null
    cmp p.bin pops_ord.bin
    cmp c.bin conecta_ord_treated.bin
    conferir '16 pops_ord_sem_conexao.bin idPoPs c.bin idPoPs' $'Registro inexistente.\n'
    conferir '17 pops_ord_sem_conexao.bin idPoPs c.bin idPoPs' ''
    conferir "18 $grafo" $'Quantidade de ciclos: 3559\n'
    conferir "19 $grafo 2 1 57 58 2 3 9" $'Fluxo máximo entre 57 e 58: 301 Mbps\nFluxo máximo entre 3 e 9: 10240 Mbps\n'
    echo 'Casos com os arquivos da disciplina passaram.'
fi
