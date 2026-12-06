# Gerenciador de Projetos com Caminho Crítico (CPM)

Trabalho prático acadêmico em C, do Bacharelado em Ciência da Computação da UTFPR, Campus
Medianeira, na área de Estruturas de Dados (grafos). Título do enunciado: *Projeto Prático:
Gerenciador de Projetos com Caminho Crítico (CPM)*.

## Objetivo

Ler um projeto (tarefas, durações e dependências) de um arquivo de texto, modelá-lo como um
**grafo dirigido acíclico (DAG)** e aplicar o **Método do Caminho Crítico** para responder:

1. qual é a duração mínima do projeto;
2. quais tarefas são críticas (atrasá-las atrasa o projeto inteiro);
3. quanto cada tarefa não crítica pode atrasar sem afetar o prazo (folga).

O enunciado exige que a ordenação topológica seja uma operação da **biblioteca de grafo** e que
o CPM fique **fora** dela, calculado a partir do resultado da ordenação.

## O método CPM em resumo

Cada tarefa é um vértice com peso (a duração `d`); a aresta `u → v` indica que `u` precisa
terminar antes de `v` começar. O caminho crítico é o caminho mais longo do DAG.

| Sigla | Nome | Cálculo |
|---|---|---|
| ES | início mais cedo | `max{ EF(u) : u → v }`, ou 0 sem predecessores |
| EF | término mais cedo | `ES(v) + d(v)` |
| LF | término mais tarde | `min{ LS(w) : v → w }`, ou a duração total sem sucessores |
| LS | início mais tarde | `LF(v) − d(v)` |
| Folga | atraso tolerado | `LS(v) − ES(v)` |

Passos: (1) ordenação topológica (Kahn); havendo ciclo, o projeto é inviável e um ciclo concreto
é exibido; (2) passada de **ida** na ordem topológica (ES, EF); (3) passada de **volta** na ordem
inversa (LF, LS); (4) folgas; críticas = folga zero. A ida depende da ordem topológica porque o
ES de uma tarefa só pode ser calculado depois do EF de todos os predecessores; a volta, porque o
LF depende do LS de todos os sucessores.

## Funcionalidades implementadas

| RF | Funcionalidade |
|---|---|
| RF1 | leitura e validação do arquivo de entrada (erros com o número da linha) |
| RF2 | ordenação topológica pelo algoritmo de Kahn; em caso de ciclo, exibe um ciclo concreto (ex.: `C -> E -> C`) e para |
| RF3 | ES, EF, LS, LF, folga, duração total, tarefas críticas e **todos** os caminhos críticos |
| RF4 | tabela completa ordenada pelo início mais cedo (Heap Binário) |
| RF5 | diagrama de Gantt em texto e em arquivo HTML com SVG (críticas em vermelho) |
| RF6 | simulação "a tarefa X atrasou k unidades": informa se o prazo mudou (e quanto) e se os caminhos críticos mudaram |

Limitações conhecidas (detalhes em [ARQUITETURA](Documentacao/ARQUITETURA.md) §4.9 e §7.1):
testado só em Windows com MinGW-UCRT (portabilidade não validada); sem Valgrind,
AddressSanitizer ou UBSan (o verificador de memória próprio não detecta uso após liberação,
estouro de bloco nem memória não inicializada); erros de escrita por disco cheio e pipe
fechado não testados; o HTML de 100.000 tarefas tem ~40–47 MB; escalas aproximadas no Gantt
(texto com T > 80; barras SVG < 2 px alargadas); a identificação do mesmo arquivo pode falhar em
unidades de rede.

## Estruturas de dados e algoritmos

| Estrutura / algoritmo | Onde | Uso |
|---|---|---|
| Lista encadeada genérica (`void*`) | `Bibliotecas/Cap3` | listas de sucessores, de predecessores e de vértices |
| Fila | `Bibliotecas/Cap4` | fila do algoritmo de Kahn |
| Grafo dirigido por listas de adjacência | `Bibliotecas/Cap6` | tarefas = vértices, dependências = arestas; graus de entrada e saída |
| Tabela hash com encadeamento | `Bibliotecas/Hash` | busca de tarefas e de arestas por id em O(1) esperado |
| Heap Binário mínimo | `Bibliotecas/Heap` | ordenação da tabela por ES (desempate pela posição topológica) |
| Kahn + identificação de ciclo | `Bibliotecas/Cap6/Operacoes/15_*` | ordem topológica; ciclo concreto, sem recursão |
| Passadas de ida e volta | `CPM/` | ES, EF, LS, LF e folgas com vetores indexados pelo vértice |
| Programação dinâmica sobre a ordem topológica | `CPM/Operacoes/6_*` | contagem dos caminhos críticos com proteção contra overflow |
| Busca em profundidade iterativa (pilha em vetor) | `CPM/Operacoes/7_*` | enumeração de todos os caminhos críticos |

Caminho crítico = começa numa tarefa sem predecessores, termina numa sem sucessores e só usa
dependências `u → v` com `u` e `v` críticas e `EF(u) = ES(v)`.

## Complexidade (análise do código)

| Operação | Complexidade |
|---|---|
| leitura do arquivo e construção do grafo | O(tamanho do arquivo + V + E) esperado (hash) |
| ordenação topológica (Kahn) e identificação do ciclo | O(V + E) |
| CPM: validação da ordem, ida, volta e folgas | O(V + E) |
| contagem dos caminhos críticos | O(V + E) |
| enumeração dos caminhos críticos | **não** é O(V + E): depende da quantidade P e do comprimento L dos caminhos (P pode ser exponencial, 2^k) |
| ordenação da tabela por ES (Heap) | O(V log V) (construção O(V) + V extrações) |
| simulação de um atraso (`simularAtraso`) | O(V + E), independente de P; a listagem dos caminhos, quando pedida, depende de P e L |

V = tarefas, E = dependências. A complexidade O(V + E) de Kahn e do CPM vem da análise do código;
o benchmark abaixo **não** confirmou custo constante por elemento em toda a faixa medida.

## Organização dos módulos

```text
Projeto_CPM/
├── ProjetoApp.c        programa principal (unica unidade de traducao)
├── Makefile
├── Bibliotecas/        Cap3 (lista), Cap4 (pilha e fila), Cap6 (grafo + Kahn), Hash, Heap
├── Projeto/            tarefas e leitura do arquivo
├── CPM/                calculo do CPM e caminhos criticos (contagem e listagem)
├── Relatorio/          relatorio ordenado por ES, Gantt em texto e HTML/SVG
├── Simulacao/          simulacao do atraso de uma tarefa (RF6)
├── Ferramentas/        gerador de projetos grandes e medicoes de desempenho
├── Testes/
│   ├── exemplo_enunciado.txt   caso 1 (exemplo resolvido do enunciado)
│   ├── Entradas/               caso 2 (projeto_rastreamento.txt) e casos de erro
│   ├── Unitarios/              12 programas de teste
│   ├── Apoio/                  verificador de memoria e utilitarios de teste
│   └── Resultados/             evidencias das fases, benchmark e grafico
└── Documentacao/       arquitetura, planejamento e reaproveitamento
```

As bibliotecas são *header-only* (uma operação por arquivo, numerada, no padrão do material
da disciplina); cada programa é uma única unidade de tradução. A biblioteca de grafo não conhece
tarefas, durações nem tempos.

## Requisitos de compilação

- GCC com suporte a C11 e `make` (testado com GCC 14.2.0, MinGW-W64 UCRT do Code::Blocks, e
  `mingw32-make`, a partir do Git Bash no Windows 11).
- Nenhuma dependência externa; nada fora desta pasta é usado.
- Flags: `-std=c11 -Wall -Wextra -Wpedantic` (testes `-O0 -g`; programa e medições `-O2`).

```bash
export PATH="/c/Program Files/CodeBlocks/MinGW/bin:$PATH"   # se o gcc nao estiver no PATH
mingw32-make                      # compila o ProjetoApp, gera os projetos de 1k a 100k e executa os testes
mingw32-make app                  # so o ProjetoApp (build/ProjetoApp)
mingw32-make clean                # remove build/
# ou, sem alterar o PATH:
mingw32-make CC="C:/Program Files/CodeBlocks/MinGW/bin/gcc.exe"
```

Execute os comandos a partir desta pasta (`Projeto_CPM/`): os testes usam caminhos relativos e
gravam em `build/`.

### Medições de desempenho

```bash
mingw32-make desempenho           # construcao do grafo
mingw32-make desempenho-leitura   # gera projetos de 1k a 100k tarefas e mede o carregamento
mingw32-make desempenho-ordenacao # Kahn e identificacao de ciclos (1k a 100k)
mingw32-make desempenho-cpm       # CPM: validacao, ida, volta, folgas (1k a 100k)
mingw32-make desempenho-caminhos  # contagem e enumeracao dos caminhos criticos
mingw32-make desempenho-relatorio # ordenacao por ES (Heap), relatorio, Gantt e HTML
mingw32-make desempenho-simulacao # simulacao de atrasos
# benchmark definitivo (grava as medicoes brutas de Kahn e CPM em CSV):
./build/desempenhoCPM --bruto saida.csv 1000 10000 50000 100000
```

### Projeto de 100.000 tarefas

Os projetos grandes não são versionados: são gerados de forma reproduzível pelo `Makefile`
(`build/projeto_1000.txt` … `build/projeto_100000.txt`; 3 dependências por tarefa, semente 1;
o mesmo arquivo a cada geração). Também é possível gerá-los à mão:

```bash
./build/GeradorProjeto 100000 build/projeto_100000.txt 3 1   # <quantidade> <arquivo> [dependenciasPorTarefa] [semente]
```

## Formato de entrada

Uma tarefa por linha; linhas iniciadas por `#` são comentários:

```text
# id ; descricao ; duracao ; dependencias (separadas por virgula)
 A ; Levantamento de requisitos ; 3 ;
 C ; Projeto do sistema         ; 4 ; A
 D ; Instalacao da rede         ; 2 ; A,B
```

Exemplo completo: [Testes/exemplo_enunciado.txt](Testes/exemplo_enunciado.txt).

- Exatamente 4 campos por linha; o último (dependências) pode ficar vazio.
- Espaços nas bordas dos campos são ignorados; arquivos LF ou CRLF; acentos preservados.
- Ids: qualquer texto sem espaços, vírgulas ou `;` (`A`, `T1`, `T100000`, ...);
  maiúsculas e minúsculas são diferentes.
- Duração: inteiro ≥ 0 (zero é aceito).
- Uma tarefa pode depender de outra declarada mais abaixo.
- Erros (campos, id vazio/duplicado, duração inválida, dependência inexistente, arquivo
  vazio, byte nulo/arquivo binário ou UTF-16...) são informados com o número da linha; dependência repetida gera só um aviso.
  Regras completas: [ARQUITETURA §4.5](Documentacao/ARQUITETURA.md).

## Modos de execução

```bash
./build/ProjetoApp Testes/exemplo_enunciado.txt                   # relatorio (RF4) e todos os caminhos criticos
./build/ProjetoApp Testes/exemplo_enunciado.txt --gantt           # o mesmo + Gantt em texto
./build/ProjetoApp Testes/exemplo_enunciado.txt --html saida.html # tabela, Gantt SVG e caminhos em HTML
./build/ProjetoApp Testes/Entradas/projeto_rastreamento.txt --gantt  # estudo de caso de 18 tarefas
./build/ProjetoApp Testes/Entradas/multiplos_caminhos.txt         # dois caminhos criticos
./build/ProjetoApp Testes/Entradas/ciclo.txt                      # projeto inviavel: mostra o ciclo
./build/ProjetoApp build/projeto_100000.txt --resumo              # totais e tempos; caminhos so contados
./build/ProjetoApp Testes/exemplo_enunciado.txt --atraso D 3      # simula: tarefa D atrasa 3 unidades
./build/ProjetoApp Testes/exemplo_enunciado.txt --atraso D 2 --resumo  # so contagens, sem listar caminhos
```

As opções são mutuamente exclusivas (`--atraso` só aceita `--resumo` depois de `<ID> <k>`); opção desconhecida, repetida ou `--html` sem arquivo →
mensagem de uso e código 2. O `--html` nunca grava sobre o próprio arquivo de entrada (código
2; o caminho é comparado pela identidade do arquivo, não pelo texto). O HTML é escrito num
temporário `<saida>.tmp` e só substitui o destino quando completo; em falha, um HTML anterior
com o mesmo nome continua intacto (se o próprio temporário estiver em uso por outro processo e
não puder ser removido, a mensagem informa o nome para remoção manual). Se
`<saida>.tmp` já existir (de outro programa ou de uma execução interrompida), ele **não** é
sobrescrito: o programa sai com código 6 e explica o motivo, sem alterar nenhum arquivo; remova-o
manualmente ou escolha outro nome de saída.

Saída para o exemplo do enunciado (código 0):

```text
Projeto carregado com sucesso!

Tarefas: 6
Dependencias: 6

Ordenacao topologica:
A -> B -> C -> D -> E -> F

Projeto viavel: nenhuma dependencia circular.

RELATORIO DO PROJETO (CPM)

Tarefas: 6
Dependencias: 6
Ordem da tabela: inicio mais cedo (ES) crescente; empates pela ordem topologica.

Tarefa   ES   EF   LS   LF   Folga   Critica   Duracao   Descricao
A         0    3    0    3       0       Sim         3   Levantamento de requisitos
B         0    2    3    5       3       Nao         2   Compra de equipamentos
C         3    7    3    7       0       Sim         4   Projeto do sistema
D         3    5    5    7       2       Nao         2   Instalacao da rede
E         7   10    7   10       0       Sim         3   Implementacao
F        10   11   10   11       0       Sim         1   Testes e entrega

Duracao total: 11 unidades de tempo
Tarefas criticas: 4
Tarefas nao criticas: 2

CAMINHOS CRITICOS

Caminho 1: A -> C -> E -> F
Duracao: 11

Total de caminhos criticos: 1
```

Com mais de um caminho crítico (`Testes/Entradas/multiplos_caminhos.txt`), todos são
listados, na ordem de declaração dos inícios e das dependências:

```text
CAMINHOS CRITICOS

Caminho 1: A -> B -> D
Caminho 2: A -> C -> D
Duracao: 6

Total de caminhos criticos: 2
```

Não há limite de caminhos listados (o número pode ser exponencial: k ramificações iguais
dão 2^k caminhos). Com 100.000 ou mais, um aviso aparece antes da listagem. `--resumo` só
conta (`Caminhos criticos (contados, nao listados): N`); se a quantidade passar do maior
`unsigned long long`, aparece `mais de 18446744073709551615 (excede o limite representavel)`.

A tabela vem ordenada pelo início mais cedo (ES); em empate, pela posição na ordenação
topológica (assim uma tarefa nunca aparece antes de uma de que depende). Tarefa crítica =
folga zero. Os tempos usam `long long` (durações até `INT_MAX` somam além de 32 bits sem
estouro).

Gantt em texto (`--gantt`), acrescentado depois dos caminhos:

```text
DIAGRAMA DE GANTT

Escala: 1 coluna = 1 unidade de tempo (exata).

Tempo  0         10
       +---------+
A      ###          CRITICA
B      ==...        folga 3
C         ####      CRITICA
D         ==..      folga 2
E             ###   CRITICA
F                #  CRITICA
```

`#` tarefa crítica, `=` não crítica, `.` folga total (de EF até LF), `*` tarefa de duração
zero (marco). Até 80 unidades a escala é exata; acima disso, 80 colunas proporcionais
(escala aproximada, avisada; os valores exatos estão na tabela).

O `--html` gera um único arquivo, sem JavaScript nem recursos externos: resumo, tabela,
Gantt em SVG (críticas em vermelho, não críticas em azul, folga tracejada, marcos em
losango; blocos de 500 tarefas com a mesma escala) e a lista de todos os caminhos críticos.
Exemplos prontos em [Testes/Resultados/fase7_html/](Testes/Resultados/fase7_html/). Entradas em
UTF-8 ou Latin-1 geram sempre um documento UTF-8 válido.

Simulação de atraso (`--atraso D 3`; o relatório não é impresso nesse modo, só o cabeçalho de
carregamento e ordenação, seguido de):

```text
========================================
          SIMULACAO DE ATRASO
========================================

Tarefa: D - Instalacao da rede

Duracao anterior: 2
Atraso aplicado:  3
Nova duracao:     5

Folga anterior:   2
Folga simulada:   0

IMPACTO NO PROJETO

Prazo anterior: 11
Novo prazo:     12
Aumento:        1

Prazo final mudou: SIM
Caminhos criticos mudaram: SIM

TEMPOS ALTERADOS (antes -> depois): 5 de 6 tarefa(s)

Tarefa   ES         EF         Folga
B         0 -> 0     2 -> 2     3 -> 1
C         3 -> 3     7 -> 7     0 -> 1
D         3 -> 3     5 -> 8     2 -> 0
E         7 -> 8    10 -> 11    0 -> 0
F        10 -> 11   11 -> 12    0 -> 0

CAMINHOS CRITICOS ANTES

Caminho 1: A -> C -> E -> F
Duracao: 11

Total: 1

CAMINHOS CRITICOS DEPOIS

Caminho 1: A -> D -> E -> F
Duracao: 12

Total: 1

MUDANCAS NAS TAREFAS CRITICAS

Tarefas criticas antes:   4
Tarefas criticas depois:  4
Tornaram-se criticas (1): D
Deixaram de ser criticas (1): C

Planejamento anterior preservado (duracao de D restaurada para 2).
========================================
```

A duração usada é a **atual** da tarefa mais `k`; o CPM é recalculado sobre a mesma ordenação
topológica e a duração é sempre restaurada (o arquivo de entrada nunca é alterado). "Caminhos
criticos mudaram" compara os **conjuntos** de caminhos de forma exata (inícios, fins, tarefas
e dependências críticas), sem listar nem guardar os caminhos — vale também quando a
quantidade é exponencial. Com `--resumo`, os caminhos antes/depois são só contados e as
mudanças nas tarefas críticas aparecem como quantidades.

Saída para `Testes/Entradas/ciclo.txt` (código 4; o CPM não é calculado):

```text
Projeto carregado com sucesso!

Tarefas: 3
Dependencias: 3

ERRO: projeto inviavel.
Foi encontrada uma dependencia circular.
Tarefas que nao puderam ser ordenadas: 2 de 3

Ciclo: C -> E -> C
```

Em empate, a ordem segue a fila FIFO do algoritmo de Kahn (tarefas sem dependências na
ordem do arquivo), sem ordenação alfabética.

Códigos de saída: `0` carregado, viável e relatório gerado, `1` arquivo inválido ou
inexistente, `2` uso incorreto (ou `--html` sobre o arquivo de entrada), `3` memória
insuficiente, `4` projeto inviável (dependência circular; nenhum relatório), `5` erro interno
inesperado, `6` erro de escrita na saída (relatório em texto ou simulação incompletos, HTML não
gerado — por exemplo, diretório inexistente —, ou saída não gravada ao descarregar o buffer).
No `--atraso`, tarefa inexistente, atraso inválido (negativo, decimal, `3abc`, acima de
2147483647) ou duração resultante acima de 2147483647 também dão `2`; projeto com ciclo dá `4`
sem simular.

## Casos de teste obrigatórios

| Caso | Entrada | Resultado |
|---|---|---|
| 1. exemplo resolvido do enunciado | [Testes/exemplo_enunciado.txt](Testes/exemplo_enunciado.txt) | tabela idêntica à do enunciado; duração 11; caminho A → C → E → F |
| 2. projeto real (≥ 15 tarefas): plataforma de rastreamento veicular | [Testes/Entradas/projeto_rastreamento.txt](Testes/Entradas/projeto_rastreamento.txt) | 18 tarefas, 24 dependências; duração 34; 10 críticas; caminho A → B → E → H → L → M → N → P → Q → R |
| 3. projeto gerado de 100.000 tarefas | `build/projeto_100000.txt` (gerado pelo `Makefile`) | 299.994 dependências; duração 378; 56 críticas; 1 caminho crítico |

As durações do caso 2 são estimativas para fins acadêmicos, não medições históricas.

## Testes

`mingw32-make` executa **12 programas** de teste (`Testes/Unitarios/`), com **11.415
verificações aprovadas e 0 falhas**, compilados sem nenhum aviso
(`-std=c11 -Wall -Wextra -Wpedantic`). Saída completa da última execução em
[Testes/Resultados/Fase9/testes_windows_pos_correcao.txt](Testes/Resultados/Fase9/testes_windows_pos_correcao.txt).

| Programa | Verificações | Programa | Verificações |
|---|---:|---|---:|
| testeAssinaturas | 8 | testeOrdenacaoTopologica | 188 |
| testeLista | 47 | testeCPM | 261 |
| testeFilaPilha | 27 | testeCaminhosCriticos | 734 |
| testeHash | 41 | testeHeap | 51 |
| testeGrafo | 198 | testeRelatorio | 139 |
| testeProjeto | 281 | testeSimulacao | 9.440 |

Os testes cobrem os valores calculados à mão nos casos 1 e 2, referências independentes por força
bruta em centenas de DAGs aleatórios (caminhos críticos e simulação), entradas inválidas, ciclos,
durações zero, valores acima de 32 bits, contagens exponenciais com overflow, projetos de 1k a
100k tarefas e falha forçada de cada alocação de memória. Um verificador de memória próprio
(`Testes/Apoio/ContadorMemoria.h`, usado em 11 dos 12 programas; o `testeAssinaturas` só confere
assinaturas) acusa vazamentos e liberações duplas ou inválidas: todos terminam com 0 blocos
restantes. Ele não detecta uso após liberação, estouro de bloco nem memória não inicializada.

## Resultados do benchmark

Ordenação topológica (Kahn) e CPM em projetos gerados (3 dependências por tarefa, semente 1),
**medianas de 5 repetições**, compilação `-O2`, Intel Core i3-N305, Windows 11, GCC 14.2.0.
Leitura do arquivo, relatório e caminhos críticos não entram nos tempos.

| Tarefas (V) | Dependências (E) | Kahn (ms) | CPM (ms) | Kahn + CPM (ms) | µs por (V+E) |
|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,1416 | 0,1392 | 0,2809 | 0,0703 |
| 10.000 | 29.994 | 4,9055 | 5,8892 | 11,2228 | 0,2806 |
| 50.000 | 149.994 | 54,8089 | 84,2371 | 138,5098 | 0,6926 |
| 100.000 | 299.994 | 134,7692 | 175,2872 | 303,5562 | 0,7589 |

![Tempo de execução do Kahn e do CPM](Testes/Resultados/Fase9/grafico_desempenho.png)

Análise: com 100.000 tarefas e 299.994 dependências, Kahn + CPM levam cerca de 0,3 s. O
crescimento medido foi **superior ao proporcional**: de 1k para 100k, V + E cresce ~100× e o tempo
~1.081×; o tempo por elemento aumentou ~10,8×. Só entre 50k e 100k o crescimento ficou próximo do
proporcional (2,19× para V + E 2,00×). A complexidade teórica O(V + E) vem da análise do código;
o benchmark não demonstra, sozinho, comportamento linear em toda a faixa, e a causa do aumento do
tempo por elemento não foi investigada. As medições foram feitas num notebook na bateria, sem
controle de frequência do processador, com variação de até ~29% entre repetições em 100k.

Dados brutos e consolidados, metodologia e análise completa:
[benchmark_bruto.csv](Testes/Resultados/Fase9/benchmark_bruto.csv),
[benchmark_consolidado.csv](Testes/Resultados/Fase9/benchmark_consolidado.csv),
[encerramento_9C.md](Testes/Resultados/Fase9/encerramento_9C.md).

## Documentação

- [Arquitetura](Documentacao/ARQUITETURA.md): estruturas, decisões (D1–D119), complexidade, medições
- [Planejamento](Documentacao/PLANEJAMENTO.md): fases de desenvolvimento e critérios
- [Reaproveitamento do código da disciplina](Documentacao/REAPROVEITAMENTO.md)
- [Evidências das fases](Testes/Resultados/) (auditoria, testes, benchmark)

## Origem do código

Os arquivos de `Bibliotecas/Cap3`, `Bibliotecas/Cap4` e `Bibliotecas/Cap6` derivam do código-base
fornecido pelo professor da disciplina e permanecem sujeitos aos direitos de seu autor original;
não são cobertos por nenhuma licença deste repositório. As alterações e os arquivos novos estão
identificados nos próprios arquivos (`/* ADAPTADO (Projeto CPM): ... */`, `/* CRIADO ... */`) e
em [REAPROVEITAMENTO.md](Documentacao/REAPROVEITAMENTO.md). O enunciado (PDF) não é
distribuído aqui. `Bibliotecas/Hash`, `Bibliotecas/Heap` e os módulos `Projeto/`, `CPM/`,
`Relatorio/`, `Simulacao/`, as ferramentas e os testes foram criados neste trabalho.
