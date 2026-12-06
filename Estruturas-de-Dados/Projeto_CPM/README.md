# Gerenciador de Projetos com Caminho Crítico (CPM)

- **Instituição:** Universidade Tecnológica Federal do Paraná — Campus Medianeira
- **Curso:** Bacharelado em Ciência da Computação
- **Disciplina:** Árvores e Grafos
- **Docente:** Prof. Dr. Evando Carlos Pizzini
- **Trabalho:** *Projeto Prático: Gerenciador de Projetos com Caminho Crítico (CPM)*
- **Integrantes:**
  - Adriano Rodrigues Alves
  - Anderson Cristiano Ferreira Machado
  - Flavio Williamson Maia de Miranda
  - Johannes de Bona
- **Linguagem:** C (C11)

## Descrição

O programa lê um projeto (tarefas, durações e dependências) de um arquivo de texto, modela-o
como um **grafo dirigido acíclico (DAG)** e aplica o **Método do Caminho Crítico** para
responder: qual é a duração mínima do projeto, quais tarefas são críticas e quanto cada tarefa
não crítica pode atrasar sem afetar o prazo (folga).

Cada tarefa é um vértice com peso (a duração `d`); a aresta `u → v` indica que `u` precisa
terminar antes de `v` começar.

| Sigla | Nome | Cálculo |
|---|---|---|
| ES | início mais cedo | `max{ EF(u) : u → v }`, ou 0 sem predecessores |
| EF | término mais cedo | `ES(v) + d(v)` |
| LF | término mais tarde | `min{ LS(w) : v → w }`, ou a duração total sem sucessores |
| LS | início mais tarde | `LF(v) − d(v)` |
| Folga | atraso tolerado | `LS(v) − ES(v)` |

Passos: (1) ordenação topológica (Kahn); havendo ciclo, o projeto é inviável e um ciclo
concreto é exibido; (2) passada de **ida** na ordem topológica (ES, EF); (3) passada de
**volta** na ordem inversa (LF, LS); (4) folgas; críticas = folga zero. Como exige o enunciado,
a ordenação topológica é uma operação da **biblioteca de grafo** e o CPM fica **fora** dela,
calculado a partir do resultado da ordenação.

## Funcionalidades

| RF | Funcionalidade |
|---|---|
| RF1 | leitura e validação do arquivo de entrada (erros com o número da linha) |
| RF2 | ordenação topológica pelo algoritmo de Kahn; em caso de ciclo, exibe um ciclo concreto (ex.: `C -> E -> C`) e para |
| RF3 | ES, EF, LS, LF, folga, duração total, tarefas críticas e **todos** os caminhos críticos |
| RF4 | tabela completa ordenada pelo início mais cedo (Heap Binário) |
| RF5 | diagrama de Gantt em texto e em arquivo HTML com SVG (críticas em vermelho) |
| RF6 | simulação "a tarefa X atrasou k unidades": informa se o prazo mudou (e quanto) e se os caminhos críticos mudaram |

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

Complexidade (análise do código; V = tarefas, E = dependências): leitura O(tamanho do arquivo
+ V + E) esperado; Kahn, identificação do ciclo, CPM (validação, ida, volta, folgas) e contagem
dos caminhos críticos O(V + E); tabela por ES O(V log V); simulação de um atraso O(V + E). A
enumeração dos caminhos críticos **não** é O(V + E): depende da quantidade P e do comprimento
dos caminhos (P pode ser exponencial, 2^k).

## Organização

```text
Projeto_CPM/
├── ProjetoApp.c        programa principal (unica unidade de traducao)
├── Makefile
├── Bibliotecas/        Cap3 (lista), Cap4 (pilha e fila), Cap6 (grafo + Kahn), Hash, Heap
├── Projeto/            tarefas e leitura do arquivo
├── CPM/                calculo do CPM e caminhos criticos (contagem e listagem)
├── Relatorio/          relatorio ordenado por ES, Gantt em texto e HTML/SVG
├── Simulacao/          simulacao do atraso de uma tarefa (RF6)
├── Ferramentas/        GeradorProjeto.c (projetos grandes) e desempenhoCPM.c (benchmark)
└── Testes/
    ├── exemplo_enunciado.txt   caso 1 (exemplo resolvido do enunciado)
    ├── Entradas/               caso 2, caso 3 (100.000 tarefas), ciclo e multiplos caminhos
    └── Resultados/             benchmark (CSV e grafico) e relatorios HTML dos casos 1 e 2
```

As bibliotecas são *header-only* (uma operação por arquivo, numerada, no padrão do material
da disciplina); cada programa é uma única unidade de tradução. A biblioteca de grafo não conhece
tarefas, durações nem tempos.

## Compilação

- GCC com suporte a C11 e `make` (testado com GCC 14.2.0, MinGW-W64 UCRT do Code::Blocks, e
  `mingw32-make`, a partir do Git Bash no Windows 11). Nenhuma dependência externa.
- Flags: `-std=c11 -Wall -Wextra -Wpedantic -O2` (compila sem avisos).

```bash
export PATH="/c/Program Files/CodeBlocks/MinGW/bin:$PATH"   # se o gcc nao estiver no PATH
mingw32-make                      # compila build/ProjetoApp
mingw32-make gerador              # compila build/GeradorProjeto
mingw32-make projetos             # gera build/projeto_1000.txt ... build/projeto_100000.txt
mingw32-make desempenho-cpm       # benchmark de Kahn e CPM (1k a 100k tarefas)
mingw32-make clean                # remove build/
# ou, sem alterar o PATH:
mingw32-make CC="C:/Program Files/CodeBlocks/MinGW/bin/gcc.exe"
```

Execute os comandos a partir desta pasta (`Projeto_CPM/`).

## Formato da entrada

Uma tarefa por linha; linhas iniciadas por `#` são comentários:

```text
# id ; descricao ; duracao ; dependencias (separadas por virgula)
 A ; Levantamento de requisitos ; 3 ;
 C ; Projeto do sistema         ; 4 ; A
 D ; Instalacao da rede         ; 2 ; A,B
```

- Exatamente 4 campos por linha; o último (dependências) pode ficar vazio.
- Espaços nas bordas dos campos são ignorados; arquivos LF ou CRLF; acentos preservados.
- Ids: qualquer texto sem espaços, vírgulas ou `;` (`A`, `T1`, `T100000`, ...);
  maiúsculas e minúsculas são diferentes.
- Duração: inteiro ≥ 0 (zero é aceito). Uma tarefa pode depender de outra declarada mais abaixo.
- Erros (campos, id vazio/duplicado, duração inválida, dependência inexistente, arquivo vazio
  ou binário) são informados com o número da linha; dependência repetida gera só um aviso.

## Execução

```bash
./build/ProjetoApp Testes/exemplo_enunciado.txt                   # relatorio (RF4) e todos os caminhos criticos
./build/ProjetoApp Testes/exemplo_enunciado.txt --gantt           # o mesmo + Gantt em texto
./build/ProjetoApp Testes/exemplo_enunciado.txt --html saida.html # tabela, Gantt SVG e caminhos em HTML
./build/ProjetoApp Testes/Entradas/projeto_rastreamento.txt --gantt  # caso 2 (18 tarefas)
./build/ProjetoApp Testes/Entradas/projeto_100000.txt --resumo    # caso 3: totais e tempos; caminhos so contados
./build/ProjetoApp Testes/Entradas/multiplos_caminhos.txt         # dois caminhos criticos
./build/ProjetoApp Testes/Entradas/ciclo.txt                      # projeto inviavel: mostra o ciclo
./build/ProjetoApp Testes/exemplo_enunciado.txt --atraso D 3      # simula: tarefa D atrasa 3 unidades
./build/ProjetoApp Testes/exemplo_enunciado.txt --atraso D 2 --resumo  # so contagens, sem listar caminhos
```

As opções são mutuamente exclusivas (`--atraso` só aceita `--resumo` depois de `<ID> <k>`).
O `--html` nunca grava sobre o próprio arquivo de entrada e só substitui o destino quando o
arquivo está completo (escrita num temporário `<saida>.tmp`; se esse temporário já existir, o
programa não o sobrescreve e sai com código 6).

Códigos de saída: `0` sucesso, `1` arquivo inválido ou inexistente, `2` uso incorreto (inclui
tarefa inexistente ou atraso inválido no `--atraso`), `3` memória insuficiente, `4` projeto
inviável (dependência circular; nada é calculado), `5` erro interno, `6` erro de escrita na saída.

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

Gantt em texto (`--gantt`; `#` crítica, `=` não crítica, `.` folga, `*` marco de duração zero;
até 80 unidades a escala é exata, acima disso é proporcional e avisada):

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

O `--html` gera um único arquivo, sem JavaScript nem recursos externos: resumo, tabela, Gantt
em SVG (críticas em vermelho, não críticas em azul, folga tracejada) e a lista de todos os
caminhos críticos. Exemplos: [exemplo_enunciado.html](Testes/Resultados/exemplo_enunciado.html)
e [projeto_rastreamento.html](Testes/Resultados/projeto_rastreamento.html).

Com mais de um caminho crítico (`Testes/Entradas/multiplos_caminhos.txt`), todos são listados:

```text
Caminho 1: A -> B -> D
Caminho 2: A -> C -> D
Duracao: 6

Total de caminhos criticos: 2
```

Projeto com ciclo (`Testes/Entradas/ciclo.txt`, código 4; o CPM não é calculado):

```text
ERRO: projeto inviavel.
Foi encontrada uma dependencia circular.
Tarefas que nao puderam ser ordenadas: 2 de 3

Ciclo: C -> E -> C
```

Simulação de atraso (`--atraso D 3`, trecho):

```text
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
...
CAMINHOS CRITICOS DEPOIS

Caminho 1: A -> D -> E -> F
Duracao: 12
...
Tornaram-se criticas (1): D
Deixaram de ser criticas (1): C

Planejamento anterior preservado (duracao de D restaurada para 2).
```

O CPM é recalculado sobre a mesma ordenação topológica com a duração atual + `k`; a duração é
sempre restaurada e o arquivo de entrada nunca é alterado. "Caminhos criticos mudaram" compara
os conjuntos de caminhos de forma exata, sem enumerá-los.

## Casos de teste obrigatórios

| Caso | Entrada | Resultado |
|---|---|---|
| 1. exemplo resolvido do enunciado | [Testes/exemplo_enunciado.txt](Testes/exemplo_enunciado.txt) | tabela idêntica à do enunciado; duração 11; caminho A → C → E → F |
| 2. projeto real (≥ 15 tarefas): plataforma de rastreamento veicular | [Testes/Entradas/projeto_rastreamento.txt](Testes/Entradas/projeto_rastreamento.txt) | 18 tarefas, 24 dependências; duração 34; 10 críticas; caminho A → B → E → H → L → M → N → P → Q → R |
| 3. projeto gerado de 100.000 tarefas | [Testes/Entradas/projeto_100000.txt](Testes/Entradas/projeto_100000.txt) | 299.994 dependências; duração 378; 56 críticas; 1 caminho crítico |

As durações do caso 2 são estimativas para fins acadêmicos. O caso 3 foi gerado por
`GeradorProjeto 100000 <arquivo> 3 1` (3 dependências por tarefa, semente 1; mesma semente,
mesmo arquivo) e é idêntico a `build/projeto_100000.txt` gerado pelo `Makefile`.

Durante o desenvolvimento, uma suíte de 12 programas de teste executou **11.415 verificações,
com 0 falhas** e compilação sem avisos (valores calculados à mão nos casos 1 e 2, referências
por força bruta em centenas de DAGs aleatórios, entradas inválidas, ciclos, overflow, falhas
forçadas de alocação e verificação de vazamentos). A suíte, a documentação de arquitetura e as
evidências de cada fase estão preservadas no histórico do repositório, na tag
`desenvolvimento-completo-cpm`.

## Resultados do benchmark

Ordenação topológica (Kahn) e CPM (validação, ida, volta e folgas) nos projetos gerados de
1.000 a 100.000 tarefas (3 dependências por tarefa, semente 1), **mediana de 5 repetições**.
A leitura do arquivo, o relatório e os caminhos críticos não entram nos tempos; o combinado
é a mediana de `Kahn + CPM` de cada repetição.

Ambiente: Intel Core i3-N305, 7,6 GB de RAM, Windows 11 Home 64 bits, GCC 14.2.0
(MinGW-W64 UCRT), `-O2`, temporizador `timespec_get` (resolução observada de 100 ns).
Notebook na bateria, sem controle de frequência do processador, com outros programas abertos.

| Tarefas (V) | Dependências (E) | Kahn (ms) | CPM (ms) | Kahn + CPM (ms) | µs por (V+E) |
|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,1416 | 0,1392 | 0,2809 | 0,0703 |
| 10.000 | 29.994 | 4,9055 | 5,8892 | 11,2228 | 0,2806 |
| 50.000 | 149.994 | 54,8089 | 84,2371 | 138,5098 | 0,6926 |
| 100.000 | 299.994 | 134,7692 | 175,2872 | 303,5562 | 0,7589 |

![Tempo de execução do Kahn e do CPM](Testes/Resultados/grafico_desempenho.png)

Com 100.000 tarefas e 299.994 dependências, Kahn + CPM levam cerca de 0,3 s. O crescimento
medido foi **superior ao proporcional**: de 1k para 100k, V + E cresce ~100× e o tempo
~1.081× (tempo por elemento ~10,8× maior). Só entre 50k e 100k o crescimento ficou próximo do
proporcional (2,19× para V + E 2,00×). A complexidade O(V + E) vem da análise do código; o
benchmark não demonstra, sozinho, custo constante por elemento em toda a faixa, e a causa do
aumento não foi investigada. A variação entre repetições chegou a ~29% em 100k.

Dados: [benchmark_bruto.csv](Testes/Resultados/benchmark_bruto.csv) (cada repetição) e
[benchmark_consolidado.csv](Testes/Resultados/benchmark_consolidado.csv) (medianas).
Para reproduzir (os tempos variam com a máquina e as condições):

```bash
mingw32-make projetos build/desempenhoCPM.exe
./build/desempenhoCPM --bruto benchmark_bruto.csv 1000 10000 50000 100000
```

## Limitações

Testado só em Windows com MinGW-UCRT (portabilidade não validada); sem Valgrind,
AddressSanitizer ou UBSan (o verificador de memória próprio dos testes não detecta uso após
liberação, estouro de bloco nem memória não inicializada); erros de escrita por disco cheio e
pipe fechado não testados; o HTML de 100.000 tarefas tem ~40–47 MB; escalas aproximadas no
Gantt (texto com T > 80; barras SVG < 2 px alargadas); a identificação do mesmo arquivo pode
falhar em unidades de rede.

## Créditos e origem do código

Os arquivos de `Bibliotecas/Cap3` (lista), `Bibliotecas/Cap4` (pilha e fila) e
`Bibliotecas/Cap6` (grafo) derivam do código-base fornecido pelo professor da disciplina e
permanecem sujeitos aos direitos de seu autor original; não são cobertos por nenhuma licença
deste repositório. O enunciado (PDF) não é distribuído aqui.

Reaproveitamento, em resumo:

- 47 arquivos do material da disciplina foram copiados preservando a estrutura de pastas
  (os headers usam caminhos relativos como `../Cap3/Lista.h`); programas de exemplo,
  utilitários dos exemplos e operações incompletas não foram copiados.
- As adaptações são mínimas e estão identificadas no topo de cada arquivo com
  `/* ADAPTADO (Projeto CPM): ... */`; os arquivos novos, com `/* CRIADO ... */`.
  Principais: verificação de `malloc` e retorno `int` nas inclusões; include guards;
  `destruirLista` iterativa; pilha com topo no início (O(1)); grafo dirigido com grau de
  entrada, lista de predecessores, índice por vértice e busca por hash; `incluirVertice` e
  `incluirAresta` retornam códigos e não imprimem; correção de vazamentos nas operações
  herdadas; `destruirGrafo`, `destruirPilha` e `destruirFila` novas.
- Operações reaproveitadas pelo programa: lista (`criarLista`, `incluirInfo`, percurso dos
  nós, destruição), fila (`criarFila`, `enfileirarInfo`, `desenfileirarInfo`, `filaVazia`,
  `destruirFila`, usadas pelo Kahn sem alteração) e grafo (`incluirVertice`, `incluirAresta`,
  `buscarVertice`). Operações herdadas recursivas (`existeCaminho`, `getCaminho`) foram
  mantidas, mas não são usadas pelo CPM.
- Criados neste trabalho: a ordenação topológica e a identificação de ciclo no Cap6
  (`Operacoes/15_*`), `Bibliotecas/Hash`, `Bibliotecas/Heap` (a partir do pseudocódigo da
  apresentação de Heaps da disciplina) e os módulos `Projeto/`, `CPM/`, `Relatorio/`,
  `Simulacao/`, o `ProjetoApp.c` e as ferramentas.
