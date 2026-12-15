# Rede de pontos de presença

Projeto em C desenvolvido ao longo dos três trabalhos de Estrutura de Dados III. O programa mantém um cadastro de pontos de presença (PoPs) e das conexões entre eles. A partir desses dados, monta um grafo da rede para contar ciclos, calcular o fluxo máximo entre dois pontos e encontrar caminhos com uma parada obrigatória.

## Conexões

No primeiro trabalho, implementamos a importação das conexões de um arquivo CSV para um binário. Cada conexão guarda os identificadores dos dois PoPs, a velocidade e a unidade de medida. As opções 1 a 7 permitem criar o arquivo, listar e buscar conexões, remover registros, inserir novos pares e atualizar seus campos.

Como cada registro ocupa 18 bytes e o cabeçalho ocupa 17, podemos acessar uma conexão diretamente pela sua posição no arquivo. Essa posição é o RRN, que começa em zero. O endereço do registro em bytes é `17 + 18 × RRN`.

A remoção é lógica. O RRN liberado entra em uma pilha e a próxima inserção aproveita a posição mais recente. Assim, os demais registros mantêm seus endereços.

## Cadastro de PoPs e índice primário

No segundo trabalho, acrescentamos o cadastro dos PoPs. Cada ponto tem um identificador, um nome, o país e a sigla do país. O tamanho dos nomes varia, então cada registro guarda o próprio tamanho. Para localizar um PoP pelo identificador, usamos um índice primário que associa cada ID à posição do registro em bytes.

As opções 8 a 14 cuidam do cadastro e do índice. Quando a consulta inclui o ID, o programa faz uma busca binária no índice e confere os demais critérios no registro encontrado. Nas consultas apenas por nome, país ou sigla, percorre o arquivo de dados.

Os espaços liberados pelas remoções formam uma lista encadeada. A inserção usa a estratégia *Worst Fit*, que escolhe o maior espaço livre. Se o novo registro não couber ali, ele vai para o fim do arquivo. A mesma regra vale quando uma atualização aumenta o registro além do espaço reservado. Nesse caso, o índice passa a apontar para a nova posição.

## Ordenação, junção e grafo

O terceiro trabalho reúne os dados dos dois arquivos. A opção 15 cria cópias ordenadas e compactadas, descartando registros removidos e espaços excedentes. Os PoPs são ordenados por `idPoPs` e as conexões por `idPoPs` e `idPoPsConectado`, nessa ordem. A opção 16 percorre os dois arquivos em paralelo e agrupa as conexões de cada PoP pelo campo `idPoPs`.

Para as consultas de rede, cada PoP ativo vira um vértice e cada ligação entre dois pontos ativos vira uma aresta. O grafo é não direcionado, por isso a ligação aparece na lista de vizinhos das duas pontas.

- A opção 17 mostra as listas de adjacência em ordem de identificador.
- A opção 18 conta os ciclos simples por busca em profundidade. Cada ciclo é contado uma vez, independentemente do ponto de partida e do sentido do percurso.
- A opção 19 usa o algoritmo de Edmonds–Karp para calcular o fluxo máximo entre origem e destino. A velocidade de cada ligação define sua capacidade.
- A opção 20 usa Dijkstra para encontrar o caminho de menor peso com uma parada obrigatória. Como a rede é não direcionada, basta partir da parada e somar as distâncias até a origem e o destino.

As velocidades são exibidas em Mbps, com a conversão de 1 Gbps para 1024 Mbps adotada no trabalho. Ligações com velocidade ou unidade desconhecida participam da contagem de ciclos, mas ficam fora dos cálculos de fluxo e caminho mínimo.

## Compilação e execução

Na raiz do projeto, execute `make` para compilar e `make run` ou `./programaTrab` para iniciar o programa. A compilação usa GCC e a versão GNU de `qsort_r`, disponível na glibc.

Cada execução lê uma opção pela entrada padrão, seguida dos nomes dos arquivos e dos argumentos da operação. Nas operações de escrita, a função `BinarioNaTela`, fornecida pela disciplina, imprime a soma dos bytes de cada arquivo gravado dividida por 100.

## Organização do código

O [main.c](main.c) lê a opção e chama a função correspondente em [src/funcionalidades](src/funcionalidades). As rotinas compartilhadas de leitura, escrita, busca, indexação, ordenação e grafos ficam em [src/auxiliares](src/auxiliares). Os [cabeçalhos](include) descrevem as interfaces dos módulos e [estruturas.h](include/estruturas.h) define os registros e os tamanhos dos campos em disco.

## Autores

João Vitor Amaral Santos (16812120) e Victor Hugo Albertino e Silva (16903448).
