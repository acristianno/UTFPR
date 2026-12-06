# Planejamento — Projeto CPM

Cada fase só começa após revisão e autorização explícita da fase anterior.
"Concluída" exige que os critérios tenham sido **executados**, não apenas escritos.

## Rastreabilidade dos requisitos

| Requisito (PDF) | Descrição | Fase(s) |
|---|---|---|
| RF1 | leitura do arquivo `id ; descricao ; duracao ; dependencias` | 3 |
| RF2 | Kahn; em caso de ciclo, exibir um ciclo concreto (ex.: `C → E → C`) | 4 |
| RF3 | ES, EF, LS, LF, folga, duração total, **todos** os caminhos críticos | 5, 6 |
| RF4 | tabela completa ordenada por ES | 7 |
| RF5 | Gantt em texto (alternativa: HTML/SVG com críticas em vermelho) | 7 |
| RF6 | simular "X atrasou k": prazo mudou e quanto; caminho crítico mudou | 8 |
| Técnico | ordenação topológica **na biblioteca de grafo**; CPM **fora** dela | 4, 5 |
| Teste 1 | reproduzir exatamente a tabela do exemplo resolvido | 5, 7, 9 |
| Teste 2 | projeto real com ≥ 15 tarefas | 7 (estudo de caso de 18 tarefas, D77), 9A |
| Teste 3 | projeto gerado com ~100.000 tarefas, tempo e comportamento linear | 9A (funcional), 9C (medição) |
| Entregável | código, entradas de teste, relatório de 3 a 5 páginas | 10 |

## Fases

### Fase 1 — Planejamento e arquitetura ✅ concluída e aprovada
- Leitura do enunciado e das bibliotecas Cap3, Cap4, Cap6.
- Cópia das bibliotecas para `Bibliotecas/` sem alterações (47 arquivos, conferidos byte a byte).
- Documentos: `CLAUDE.md`, `README.md`, `ARQUITETURA.md`, `PLANEJAMENTO.md`, `REAPROVEITAMENTO.md`.
- Decisões revisadas: D1, D2, D3, D5, D6, D7, D8 aprovadas; D4 reprovada; D9 adiada.

### Fase 2 — Adaptação da biblioteca de grafos ✅ encerrada
- Adaptações mínimas em Cap3/Cap4/Cap6, biblioteca `Hash`, `destruirGrafo`,
  `destruirPilha`, `destruirFila`, `Makefile`, 4 programas de teste, medição de desempenho.
- Comandos: `mingw32-make` (testes) e `mingw32-make desempenho`.
- Critérios e evidências (`Testes/Resultados/`):

| Critério | Resultado |
|---|---|
| compila sem a flag de contorno | sim — `-std=c11 -Wall -Wextra -Wpedantic`, **zero avisos** |
| testes funcionais aprovados | 5 programas, **321 verificações, 0 falhas** (após as correções complementares N1–N5) |
| hash integrada e testada | colisões, redimensionamento, duplicados, falhas de alocação |
| predecessores, sucessores e graus corretos | exemplo do PDF conferido à mão + invariantes em todos os cenários |
| construção compatível com O(V+E) esperado | teórico: O(V+E) esperado por análise do código; empírico: 100.000 vértices / 299.963 arestas em ~0,93 s, tempo por aresta crescente até 100k (ver ARQUITETURA §7) |
| destruição de 1.000.000 de nós sem estouro de pilha | sim, em `-O0` |
| originais intactos | sim (0 arquivos modificados em `8_Grafo`) |
| verificação de memória | sem ferramenta externa disponível; verificador próprio: 0 vazamentos, 0 liberações duplas, inclusive nas operações herdadas; limitações em ARQUITETURA §7.1 |

Correções complementares (após a revisão): N1 (assinaturas verificadas), N2 (tabela
de arestas mantida), N3 (vazamentos de `existeCaminho`/`getCaminho` e falhas de
`duplicarLista`), N4 (`buscarVerticesIncidentes` via predecessores). Encontrado e
corrigido também: P18 (`getCaminho` não terminava em grafo com ciclo) — decisão N5.

### Fase 3 — Leitura do arquivo de entrada (RF1) ✅ encerrada e aprovada
- Módulo `Projeto/` (TAD `Tarefa` e `DProjeto`), `ProjetoApp.c` (só carregamento),
  `testeProjeto.c`, `GeradorProjeto.c` e `desempenhoLeitura.c` (ver ARQUITETURA §4.5, §7.2).
- Leitura em duas passadas: 1ª cadastra as tarefas (hash detecta id duplicado) e guarda
  o campo de dependências numa lista temporária; 2ª cria as arestas (D11).
- Bibliotecas das Fases 1–2: **nenhum arquivo alterado**.
- Comandos: `mingw32-make` (app + testes), `mingw32-make desempenho-leitura`,
  `./build/ProjetoApp <arquivo> [--resumo]`.

| Critério | Resultado |
|---|---|
| exemplo do professor carregado | 6 tarefas, 6 dependências; durações, descrições, sucessores, predecessores e graus conferidos (`fase3_app.txt`) |
| grafo = dependências informadas | conferido aresta a aresta no exemplo, em casos manuais e num projeto gerado de 400 tarefas embaralhadas (1.179 arestas, nenhuma extra) |
| independe da ordem de declaração | exemplo invertido e embaralhado produzem o mesmo grafo |
| entradas inválidas | 26 arquivos inválidos + arquivo inexistente + 8 com byte nulo (inclusive UTF-16LE): código, linha e mensagem esperados, nenhum bloco restante |
| tabela hash utilizada | `criarGrafoComHash`; tarefas e dependências localizadas pela hash |
| 100.000 tarefas | carregadas (299.994 dependências) em ~0,9–1,2 s (`fase3_desempenho.txt`) |
| memória | verificador próprio: 0 blocos vivos e 0 liberações inválidas em todos os testes, inclusive com falha forçada em cada uma das 1.021 alocações dos 3 cenários (422.529 alocações = 422.529 liberações) |
| testes | 6 programas, **598 verificações, 0 falhas** (321 anteriores + 277 do `testeProjeto`) (`fase3_testes.txt`) |
| avisos de compilação | **zero** (`-std=c11 -Wall -Wextra -Wpedantic`) |
| `8_Grafo` intacta | sim (MD5 dos 70 arquivos antes/depois) |

Revisão: D10–D15 **aprovadas**. Complemento aplicado no encerramento: byte nulo no
arquivo passou a ser erro `PROJETO_ERRO_ARQUIVO_INVALIDO` com a linha (antes dividia a
linha em silêncio), com 8 testes específicos; a leitura de linha passou a usar `getc`
(1ª passada ~+0,12 s em 100k, total equivalente — ARQUITETURA §7.2). D13: a Fase 5
usará `long long` em ES, EF, LS, LF, folga e duração total.

### Fase 4 — Ordenação topológica e ciclos (RF2) ✅ encerrada e aprovada
- Biblioteca de grafo: `15_ordenacaoTopologica.h` (Kahn com a Fila do Cap4, sobre uma
  **cópia** de `grauEntrada` indexada por `indice`), `15_1_identificarCiclo.h` (um ciclo
  concreto seguindo predecessores não processados, sem recursão) e
  `15_2_liberarResultadoOrdenacao.h`; struct `ResultadoOrdenacao` e códigos
  `GRAFO_CICLO`/`GRAFO_ERRO_PARAMETRO`/`GRAFO_ERRO_ESTRUTURA` (ARQUITETURA §4.6).
- Fora da biblioteca: `Projeto/Operacoes/8_mostrarSequenciaTarefas.h`; `ProjetoApp`
  ordena após carregar e, com ciclo, exibe o ciclo e sai com código 4.
- Testes: `testeOrdenacaoTopologica.c`; medição: `Ferramentas/desempenhoOrdenacao.c`
  (`mingw32-make desempenho-ordenacao`). Entradas novas: `autodependencia.txt`,
  `ciclo_bloqueado.txt`.

| Critério | Resultado |
|---|---|
| Kahn dentro da biblioteca de grafo | sim, `Bibliotecas/Cap6/Operacoes/15_ordenacaoTopologica.h`, genérico (testado com ids textuais, inteiros e tarefas) |
| exemplo produz `A, B, C, D, E, F` | sim, pelo grafo montado à mão, pelo arquivo e pelo `ProjetoApp` (`fase4_app.txt`) |
| ordenações válidas | verificador genérico (cada vértice uma vez; u antes de v em toda aresta) em todos os casos, inclusive 100k em cadeia, DAG gerado de 100k/300k e DAG aleatório de 100k/300k |
| ciclos rejeitados com ciclo concreto | `ciclo.txt` → `C -> E -> C` (PDF); ciclo simples, múltiplos, em componente desconectado, com vértices bloqueados fora do ciclo (`E,D,C,B,D` → `D -> B -> C -> D`); ciclo fechado, arestas existentes, sem repetição, só vértices não ordenados |
| autodependência | `A -> A`, também no meio de uma cadeia e pelo app (`B -> B`) |
| grafo inalterado | assinatura (índices, graus, nós e ordem das listas, contadores, tabelas) igual antes/depois, inclusive após 51 execuções repetidas |
| sem recursão | cadeia, anel e percurso de 100.000 vértices em `-O0` |
| O(V + E) | demonstrado pela análise do código (ARQUITETURA §4.6); empírico em §7.3 (tempo por elemento crescente, como na Fase 2) |
| 100.000 vértices | cadeia: ordem 0..99999; anel: ciclo com os 100.000; projeto gerado 100k/299.994 e grafo aleatório 100k/300k (com e sem ciclos) — aprovados |
| falhas de alocação | falha forçada em cada alocação (4 grafos: 29 posições) e nas 3 de `identificarCiclo`: sempre `GRAFO_ERRO_MEMORIA`, resultado vazio, nenhum bloco restante |
| testes | 7 programas, **786 verificações, 0 falhas** (598 anteriores + 188 novas) (`fase4_testes.txt`) |
| memória | verificador próprio: 0 blocos vivos e 0 liberações inválidas em todos os programas (no novo: 11.797.902 alocações = 11.797.902 liberações) |
| avisos de compilação | **zero** (`-std=c11 -Wall -Wextra -Wpedantic`, testes `-O0`, app e ferramentas `-O2`) |
| `8_Grafo` intacta | sim (MD5 dos 70 arquivos antes/depois) |

Revisão: D16–D30 **aprovadas** (ARQUITETURA §8). Correção da revisão aplicada só na
documentação (§7.3): de 10k para 100k o **tempo total** do Kahn cresceu ~24×, e o
**tempo por elemento** ~2,4× (antes o texto atribuía os 24× ao tempo por elemento).
Implementação inalterada no encerramento.

### Fase 5 — Cálculo do CPM (RF3, parte 1) ✅ encerrada e aprovada
- Módulo `CPM/` (fora da biblioteca, D31): `calcularCPM` = validação da ordenação recebida
  (O(V+E), sem refazer o Kahn) → passada de ida (ES, EF, duração total) → passada de volta
  (LF, LS) → folgas; consultas por vértice/id, críticas (folga 0), `liberarResultadoCPM`
  e tabela preliminar (ARQUITETURA §4.7).
- `ProjetoApp`: carrega → ordena → (ciclo: mostra e sai com 4) → CPM → tabela/totais.
- Testes: `testeCPM.c`; medição: `Ferramentas/desempenhoCPM.c` (`mingw32-make desempenho-cpm`).
- Bibliotecas: **nenhum arquivo alterado** (MD5 antes/depois). Módulo Projeto: só a correção
  D48 (`2_incluirTarefa.h`, `TAD_Projeto.h`), feita na revisão.

| Critério | Resultado |
|---|---|
| CPM fora da biblioteca | sim, `CPM/`; `Bibliotecas/` idêntica (MD5 dos 65 arquivos) |
| ordenação existente reutilizada | sim; `calcularCPM` recebe o `ResultadoOrdenacao` e só o confere |
| tabela do professor | os 30 valores conferidos um a um (montado, do arquivo e fora de ordem); saída do `ProjetoApp` idêntica à esperada, caractere a caractere (`fase5_app.txt`) |
| duração total 11; críticas A, C, E, F | sim |
| componentes desconectados / múltiplos inícios e fins | sim (folga do componente curto > 0; tarefas finais usam a duração total global) |
| valores acima de 32 bits | 3 × `INT_MAX` = 6.442.450.941; cadeia de 100.000 × `INT_MAX` = 214.748.364.700.000, todas com folga 0 |
| 100.000 tarefas | cadeia (folga 0 em todas, ES = soma das anteriores), cadeia `INT_MAX` e projeto gerado 100k/299.994 (propriedades + outra ordem válida aleatória com resultado idêntico) |
| ordenações inválidas rejeitadas | parcial, com ciclo, de outro projeto (igual ou menor), vértice repetido/NULL/cópia, índice 6 e −1, dependência invertida, laço forjado, projeto alterado após a ordenação |
| grafo, tarefas e ordenação intactos | assinaturas antes/depois em todos os cálculos (inclusive 50 repetições e 100k) |
| múltiplos resultados coexistindo | sim, com liberação independente, repetida e com `NULL` |
| O(V+E) | demonstrado pela análise do código (ARQUITETURA §4.7); empírico em §7.4 |
| falhas de alocação | as 2 alocações do `calcularCPM` forçadas a falhar em 3 projetos (inclusive V = 0) + a da validação isolada: sempre `CPM_ERRO_MEMORIA`, resultado vazio, nada restante |
| testes | 8 programas, **1.051 verificações, 0 falhas** (786 anteriores + 261 do `testeCPM` + 4 de duração negativa no `testeProjeto`) (`fase5_testes.txt`) |
| eficácia dos testes | 4 defeitos injetados de propósito (duração original, sem conferência de pertencimento, LF inicial errado, laço aceito) foram todos detectados (16, 5, 46 e 2 falhas) |
| memória | verificador próprio: 0 blocos vivos e 0 liberações inválidas em todos os programas (no novo: 6.245.125 alocações = 6.245.125 liberações) |
| avisos de compilação | **zero** (`-std=c11 -Wall -Wextra -Wpedantic`, testes `-O0`, app e ferramentas `-O2`) |
| `8_Grafo` intacta | sim (MD5 dos 70 arquivos antes/depois) |

Revisão: D31–D47 **aprovadas** (ARQUITETURA §8), com complementos: validação completa
mantida sem otimizações (D42); pré-condições das etapas documentadas e `calcularCPM` como
única operação usada pelo app (D43); tabela na ordem de declaração aprovada
temporariamente — o RF4 (Fase 7) ordena por ES (D44); índices válidos só para o projeto
do cálculo e tempos referentes às durações do momento do cálculo (D46); verificação de
overflow mantida, com a justificativa de inalcançabilidade documentada. Correção aplicada
no encerramento (D48): `incluirTarefa` passou a recusar duração negativa com
`PROJETO_ERRO_DURACAO_NEGATIVA`, sem alocar nada (4 verificações novas no `testeProjeto`).

### Fase 6 — Todos os caminhos críticos (RF3, parte 2) ✅ encerrada e aprovada
- Módulo `CPM/` (ARQUITETURA §4.8): `5_arestaCritica` (aresta crítica, início e fim, O(1)),
  `5_1_validarEntradasCaminhosCPM` (projeto × ordenação × CPM, O(V+E)),
  `6_contarCaminhosCriticos` (DP sobre a ordenação recebida + aritmética saturada),
  `7_enumerarCaminhosCriticos` (DFS iterativa com pilha em vetor + `ProcessarCaminho`),
  `8_mostrarCaminhosCriticos` (impressão). Sem grafo crítico separado (D53): as arestas
  críticas são filtradas nas listas de sucessores.
- `ProjetoApp`: depois da tabela, conta e lista **todos** os caminhos; `--resumo` só conta;
  código de saída 6 para erro de escrita (D61).
- Testes: `testeCaminhosCriticos.c`; medição: `Ferramentas/desempenhoCaminhosCriticos.c`
  (`mingw32-make desempenho-caminhos`). Entrada nova: `Testes/Entradas/multiplos_caminhos.txt`.
- `testeCPM.c`: só a saída completa esperada do app foi estendida com a seção de caminhos
  (a saída do programa mudou nesta fase).

| Critério | Resultado |
|---|---|
| arestas críticas corretas | `folga(u) = folga(v) = 0` e `EF(u) = ES(v)`; caso "críticas ligadas por aresta não crítica" (`A→C` com A e C críticas) recusado |
| exemplo → único `A → C → E → F` | sim: montado, lido do arquivo, fora de ordem e pelo `ProjetoApp` (saída idêntica caractere a caractere, `fase6_app.txt`) |
| todos os caminhos nos casos viáveis | 31 casos conhecidos (texto e ordem exatos), 600 DAGs aleatórios, escadas 2⁴…2¹⁶ e projeto 100k |
| contagem = enumeração | em todos os casos acima (inclusive 65.536 caminhos e o projeto de 100k) |
| conjunto correto (não só a quantidade) | igual ao da **referência independente** (força bruta fonte→sumidouro de soma máxima, sem a regra das arestas críticas) em 632 casos / 2.419 caminhos |
| validação matemática de cada caminho | 9 itens (início/fim, folgas, arestas existentes, continuidade, sem repetição, soma = T, distintos) |
| contagem sem enumerar | sim; 2³⁰, 2⁶³ e 2⁶⁴ contados em microssegundos |
| overflow | `ULLONG_MAX` exato ≠ `ULLONG_MAX + 1`; overflow intermediário e só na soma final; "mais de …" no app; valor saturado nunca exibido como exato |
| duração zero | início, intermediária, final, cadeia inteira, ramificações, total zero, aresta redundante, atalhos: sem caminhos incompletos nem duplicados |
| componentes desconectados / independentes | mesma duração (ambos listados) e durações diferentes (só o maior) |
| sem recursão / sem guardar caminhos | DFS com `quadros[V]` e `caminho[V]`; cadeia de 100.000 vértices enumerada em `-O0` |
| função de processamento desacoplada | interrupção (≠ sucesso), erro, valor desconhecido, impressão, validação nos testes |
| modo padrão sem limite / `--resumo` sem enumerar | 131.072 caminhos listados e numerados pelo app (aviso prévio); `--resumo` com 2³⁰ e 2⁶⁴ |
| falhas de alocação | cada alocação de contar (2), enumerar (3) e mostrar (3) forçada a falhar em 4 projetos: `CPM_ERRO_MEMORIA`, nada entregue, nada restante |
| entradas incompatíveis | NULL, ordenação parcial/invertida/de outro projeto/com ciclo, CPM vazio/de outro tamanho/desatualizado/adulterado |
| eficácia dos testes | 7 defeitos injetados (sem continuidade, início só por ES, fim só por EF, soma sem controle, overflow não propagado, visitados globais, fim não conferido): todos detectados (1 a 156 falhas) |
| erro de escrita só no descarregamento do buffer | stdout em arquivo somente leitura: modo padrão → 6 (“INCOMPLETA”), `--resumo` → 6 (antes 0, corrigido na revisão), ciclo → 4; disco cheio e pipe fechado **não** testados |
| testes | 9 programas, **1.785 verificações, 0 falhas** (1.051 anteriores + 734 do `testeCaminhosCriticos`) (`fase6_testes.txt`) |
| memória | verificador próprio: 0 blocos vivos e 0 liberações inválidas em todos os programas (no novo: 6.331.098 alocações = 6.331.098 liberações) |
| avisos de compilação | **zero** |
| desempenho | ARQUITETURA §7.5 (`fase6_desempenho.txt`) |
| originais intactos | `8_Grafo` (MD5 dos 70 arquivos), `Bibliotecas/` e `Projeto/` idênticos |

Revisão: D61–D66 **aprovadas** (ARQUITETURA §8), com complementos: contrato do `ResultadoCPM`
(do projeto, produzido por `calcularCPM`) documentado sem novos mecanismos (D63); justificativa
da pilha em vetor preservada (D65); pré-condição de `arestaCritica` mantida (D66); correção
pontual da D61 (erro de escrita só no `fflush`: `--resumo` passou a sair com 6) com 4
verificações novas. N6 (Valgrind/ASan em Linux) continua prevista para a Fase 9.

### Fase 7 — Relatório e Gantt (RF4, RF5) ✅ encerrada e aprovada
- Biblioteca nova `Bibliotecas/Heap/` (Heap Binário mínimo genérico, build-heap O(V),
  extração O(log V), sem inserção) e módulo novo `Relatorio/` (ARQUITETURA §4.9):
  ordenação por ES com desempate pela posição topológica (D68–D70; substitui a ideia de
  Merge Sort), relatório RF4 em texto, Gantt em texto e HTML/SVG (D71–D75), gravação segura do
  HTML (temporário + rename; entrada protegida por identidade do arquivo).
- `ProjetoApp`: `arq` (relatório + caminhos), `--gantt`, `--html <arq>`, `--resumo`
  (inalterado), mutuamente exclusivas (D78).
- Estudo de caso realista: `Testes/Entradas/projeto_rastreamento.txt` (18 tarefas, D77).
- Testes: `testeHeap.c`, `testeRelatorio.c`; saídas esperadas do app em `testeCPM.c` e
  `testeCaminhosCriticos.c` atualizadas para o novo cabeçalho e a tabela RF4 (a saída do
  programa mudou nesta fase; nenhum outro teste alterado). Medição:
  `Ferramentas/desempenhoRelatorio.c` (`mingw32-make desempenho-relatorio`).

| Critério | Resultado |
|---|---|
| exemplo: tabela RF4 | as 7 colunas do enunciado idênticas, ordem A B C D E F; relatório, Gantt e saída do app comparados caractere a caractere (`fase7_app.txt`) |
| ordenação por ES | igual à referência independente (`qsort` sobre (ES, posição)) em 600 DAGs aleatórios, projetos de 1k/10k/50k/100k, cadeia de 100k; casos com ES ≠ topológica, empates e durações zero |
| projeto realista (18 tarefas) | ES/EF/LS/LF/folga das 18 tarefas = cálculo manual; T = 34; 10 críticas; 1 caminho; K antes de L (ordem ES ≠ topológica) |
| nada recalculado / preservado | grafo, ordenação (mesmo vetor e conteúdo) e `ResultadoCPM` idênticos antes/depois |
| Gantt (geometria) | linhas do texto e retângulos do SVG (x, largura, y, classe/cor) conferidos com valores esperados; escala exata contra referência de 128 bits até T = INT_MAX² |
| duração zero / T = 0 / INT_MAX | marcos no início, no meio e em T; T = 0 sem divisão por zero; cadeia 100k × INT_MAX |
| textos | id de 300 e descrição de 20.000 caracteres; `& < > " '`, controles, UTF-8 de 2–4 bytes, Latin-1/Windows-1252 → documento UTF-8 válido |
| HTML | autocontido (sem script/recursos externos); 100.000 tarefas em 200 blocos SVG, nenhuma omitida; anterior preservado em falha; nenhum `.tmp` restante |
| proteção da entrada | mesmo caminho, `./..`, maiúsculas, barra invertida, absoluto, link físico, temporário = entrada: recusados, entrada intacta |
| CLI | 11 combinações inválidas → 2; `--html` sem arquivo/sobre a entrada → 2; diretório inválido → 6; ciclo → 4 sem HTML; stdout somente leitura → 6; `--resumo` inalterado |
| falhas de alocação | cada alocação de `ordenarTarefasES` (4), `mostrarRelatorio`/`gerarRelatorioHTML` e `gravarRelatorioHTML` forçada a falhar em 3 projetos: código de memória, nada restante, HTML anterior intacto |
| eficácia dos testes | Heap: 5 defeitos injetados, todos detectados; Relatorio: 10 defeitos (desempate invertido/ausente, piso↔teto, teto, cor, largura mínima, escape de `'`, folga curta, `.tmp` não removido), todos detectados (1 a 21 falhas); 1 mutante equivalente |
| testes | 11 programas, **1.968 verificações, 0 falhas** (`fase7_testes.txt`) |
| memória | verificador próprio: 0 blocos vivos e 0 liberações inválidas em todos os programas |
| avisos de compilação | **zero** |
| desempenho | ARQUITETURA §7.6 (`fase7_desempenho.txt`) |
| originais intactos | `8_Grafo` (MD5, 70 arquivos); `Bibliotecas/` (exceto `Heap/`), `Projeto/`, `CPM/` idênticos (MD5, 94 arquivos) |

Pendências mantidas: N6 (Valgrind/ASan em Linux) na Fase 9. Não testado: disco cheio, pipe
fechado; tempo de abertura do HTML grande no navegador.

Revisão: D67–D80 **aprovadas**; substituição de D9 (por D71) e D44 (pelo relatório RF4)
aprovada. Complementos do encerramento, sem alteração de código executável: análise de
complexidade do HTML e do relatório em texto refeita considerando a enumeração da Fase 6
(revisitas, adjacências examinadas, comprimento dos caminhos) e o volume de saída
(ARQUITETURA §4.9; comentário em `4_gerarRelatorioHTML.h`); propriedade do Heap explicitada
(só o descritor é do heap; vetor e elementos do chamador; a ordem do vetor é modificada).
Suíte reexecutada: 11 programas, 1.968 verificações, 0 falhas. O projeto de rastreamento
veicular (18 tarefas, 24 dependências) fica **preservado** para a Fase 8 (simulação de
atrasos) e a Fase 9 (validação final).

### Fase 8 — Simulação de atrasos (RF6) ✅ encerrada e aprovada
- Módulo novo `Simulacao/` (ARQUITETURA §4.10, D81–D96): uma tarefa e um atraso `k ≥ 0` por
  operação; aumento **temporário** da duração atual; recálculo com `calcularCPM` sobre a mesma
  ordenação (sem novo Kahn); comparação do prazo, comparação **exata** dos conjuntos de
  caminhos críticos em O(V+E) (início, fim, tarefas e arestas críticas; prova em §4.10) e das
  tarefas críticas; restauração em todos os retornos.
- Planejamento original revisto pelo pedido da fase: **sem menu** e **sem atrasos
  acumulativos** (D7 superada por D82–D88); entrada pela linha de comando
  `ProjetoApp <arq> --atraso <ID> <k> [--resumo]` (D92, D93).
- Testes: `Testes/Unitarios/testeSimulacao.c`; medição: `Ferramentas/desempenhoSimulacao.c`
  (`mingw32-make desempenho-simulacao`). Alterados fora do módulo: só `ProjetoApp.c` (modo
  `--atraso`) e `Makefile`.

| Critério | Resultado |
|---|---|
| exemplo do PDF (10 cenários) | prazo, aumento, mudou/não mudou e conjuntos de caminhos antes/depois iguais aos esperados; ex.: B +3 → prazo 11, B passa a folga 0, caminhos mudam (1 → 2); B +4 → prazo 12 (+1), caminho passa a B→D→E→F; D +3 → 12, A→D→E→F |
| projeto de rastreamento | F +0 nada muda; F +1 → T = 34, 2 caminhos; F +2 → T = 35, E deixa e F passa a ser crítica; H +3 → T = 37, mesmo caminho; arquivo inalterado (MD5) |
| propriedade do prazo | aumento = max(0, k − folga) para todas as tarefas e vários k (limites k = folga − 1, folga, folga + 1) |
| comparação exata | referência por força bruta (bitmasks, sem a regra das arestas) em 800 DAGs aleatórios com sementes fixas: 828 casos, 2.881 caminhos; casos estruturais (mesma contagem com caminhos diferentes, mesmas tarefas críticas com outra aresta, duração zero, isoladas, desconectadas, T = 0) |
| contagens exponenciais | escadas 2^14, 2^20, 2^64 e acima de `ULLONG_MAX` sem enumerar; overflow indicado, nunca mostrado como exato |
| validação | ID ausente/vazio/inexistente, `-1`, vazio, `3.5`, `3abc`, `1e3`, `0x10`, `+`, espaços, `> INT_MAX`, soma `> INT_MAX` (limite exato `INT_MAX − d` aceito, acima recusado), ciclo → erro, nada alterado |
| integridade | duração, `duracaoOriginal`, grafo, ordenação e CPM original iguais antes/depois; simulações sucessivas independentes; resultados coexistem; reutilização após liberar |
| restauração em erro | falha forçada em cada uma das 7 alocações de `simularAtraso` e das 6 da apresentação: código de memória, duração restaurada, nada vivo; erro de escrita injetado só na listagem "depois" (revisão) |
| apresentação | texto exato comparado (completo e resumo); erros de escrita com `FILE` em `"rb"` e stdout somente leitura → 6 |
| grandes | 1k/10k/50k/100k gerados (4 cenários cada) e cadeia de 100k (inclusive durações INT_MAX − 10, totais > INT_MAX) |
| app | 22 chamadas inválidas → 2; ciclo → 4; stdout somente leitura → 6; modos anteriores inalterados; entradas inalteradas; 100k `--atraso --resumo` (`fase8_app.txt`) |
| eficácia dos testes | 9 mutantes: 8 detectados (2 a 568 falhas); M7 (sem comparar início/fim) equivalente, como previsto pela prova; revisão: mais 2 mutantes da apresentação (sem restaurar após a listagem "depois"; erro da listagem ignorado), ambos detectados |
| testes | 12 programas, **11.408 verificações** (1.968 anteriores + 9.440 novas, incluindo as da revisão), **0 falhas** (`fase8_testes.txt`) |
| memória | 8.203.881 alocações = liberações no `testeSimulacao`; 0 vivos, 0 erros em todos os programas |
| avisos de compilação | **zero** |
| desempenho | ARQUITETURA §7.7 (`fase8_desempenho.txt`): `simularAtraso` 0,41–0,55 s em 100k (`-O2`); escada 2^64 em ~30 µs |
| originais intactos | `Bibliotecas/`, `Projeto/`, `CPM/`, `Relatorio/`, entradas, exemplo e PDF (MD5, 123 arquivos); `8_Grafo` (MD5, 70 arquivos) |

Pendências: N6 (Valgrind/ASan) na Fase 9. Não testado: disco cheio e pipe fechado (o erro de
escrita testado emula um descritor sem permissão de escrita).

Revisão: D81–D96 e N7–N12 **aprovadas**; substituição de D7 (atrasos acumulativos) e retirada
do menu interativo aprovadas (não exigidos pelo RF6). Verificações do encerramento, sem
alteração de código executável (`Simulacao/`, `ProjetoApp.c` e `Makefile` idênticos ao
revisado; só `testeSimulacao.c` ganhou verificações):
- erro de escrita injetado **só** durante a listagem "depois" (duração simulada ativa), por um
  observador de alocações local ao teste + `dup2` para um descritor somente leitura: retorno
  `SIMULACAO_ERRO_ESCRITA`, duração restaurada, nada restante, parte "antes" intacta (exemplo,
  rastreamento, escada 2^12; mutante "sem restaurar" detectado);
- comparação de vértices críticos, inícios, fins e arestas críticas **mantida**; redundância
  (M7 equivalente) documentada (ARQUITETURA §4.10);
- Makefile: projetos gerados atualizados não são regenerados (`make -n`/`make`: "up to date";
  MD5 iguais); regeneram só se o gerador for mais novo;
- CPM original e simulado independentes; contrato D63 conferido (pares trocados CPM × duração
  ativa → `RESULTADO_INCOMPATIVEL` na contagem e na enumeração);
- as 4 validações por simulação mantidas, sem novas otimizações.

Suíte após a revisão: 12 programas, **11.408 verificações** (1.968 anteriores + 9.440 do
`testeSimulacao`), **0 falhas**, zero avisos, 0 blocos restantes (`fase8_testes.txt`).
Originais intactos (MD5): 123 arquivos aprovados e `8_Grafo` (70). **RF1 a RF6 implementados.**

### Fase 9 — Auditoria, correções e desempenho
Dividida em **9A** (auditoria e integridade), **9B** (encerramento das correções) e **9C**
(desempenho). Desenvolvimento funcional congelado (D97): só correção de defeito comprovado e
aprovado (D99). Escopo reduzido na 9B por decisão do revisor (D117): o PDF não exige testes
em Linux, portabilidade entre sistemas nem ferramentas externas de análise de memória.

#### 9A — Auditoria final e integridade ✅ executada e revisada
- Código de produção lido integralmente e confrontado com o PDF; **nenhum arquivo de produção
  alterado** (MD5 de 163 arquivos igual antes/depois). Decisões D97, D98, D99, D103, D113.
- Evidências em `Testes/Resultados/Fase9/`: `auditoria_codigo.md`, `validacao_requisitos.md`,
  `testes_windows.txt`, `integridade_arquivos.txt`.

| Critério | Resultado |
|---|---|
| RF1–RF6 e requisitos técnicos | atendidos (matriz arquivo/operação/teste/execução em `validacao_requisitos.md`) |
| caso 1 (PDF) | tabela idêntica à do enunciado; T = 11; A → C → E → F; 6 simulações conferidas à mão |
| caso 2 (rastreamento) | 18 tarefas, 24 dependências, T = 34, 10 críticas, A → B → E → H → L → M → N → P → Q → R; 8 simulações conferidas à mão; arquivo inalterado (MD5) |
| caso 3 (100k) | `--resumo`, modo padrão e `--atraso --resumo` funcionais (T = 378, 56 críticas, 1 caminho); medição definitiva na 9C |
| suíte (build limpo) | 12 programas, **11.408 verificações, 0 falhas**, 0 avisos, 0 blocos vivos |
| complexidade | confirmada por inspeção (O(V+E) nas operações lineares; build-heap O(V); ordenação por ES O(V log V); enumeração não linear) |
| achados | 0 crítico/alto/médio; **A1 (baixo, reproduzido)**: `<saida>.tmp` preexistente é sobrescrito/apagado pelo `--html` — opção 2 aprovada e corrigida na 9B (D114); A2 (baixo, documentação; resolvido na 9B, D115); 9 limitações conhecidas; 3 observações |
| integridade | `../8_Grafo` = `8_Grafo.zip` (70); 11 cópias "C" idênticas; saídas das Fases 4/6/7/8 reproduzidas; MD5 históricos não tinham sido guardados → linha de base registrada |

#### 9B — Encerramento das correções ✅ encerrada
Escopo exclusivo: A1, A2, verificação pontual de S1 (corrigido após autorização), suíte
completa, integridade e documentação. Revisão: A1, A2, D114–D117 e a redução do escopo aprovados. Evidências em `Testes/Resultados/Fase9/`: `encerramento_9B.md`,
`testes_windows_pos_correcao.txt`, `integridade_9B.txt`.

| Item | Resultado |
|---|---|
| A1 (opção 2 aprovada, D114) | temporário aberto com `fopen(..., "wbx")` (exclusivo, C11); `<saida>.tmp` preexistente → `RELATORIO_ERRO_TEMPORARIO_EXISTE`, app sai com 6 e explica o motivo; `.tmp`, relatório anterior e entrada intactos; só o temporário criado pela execução é removido. Alterados: `5_gravarRelatorioHTML.h`, `TAD_Relatorio.h`, `ProjetoApp.c`, `testeRelatorio.c` |
| testes de A1 | +5 verificações no `testeRelatorio` (3 diretas, 2 pelo app); mutante com `"wb"` detectado (3 falhas) |
| A2 (D115) | esta seção: projeto realista já implementado (D77); ferramentas reais nomeadas; etapas restantes = 9C e 10 |
| S1 (D116, D118) | **confirmado** por simulação (falha no 2º `rename` apaga o relatório anterior) e **corrigido** após autorização: `MoveFileExA(..., MOVEFILE_REPLACE_EXISTING)` no ramo Windows; mensagem de erro do `--html` fiel ao resultado; +2 verificações (relatório anterior preservado com o temporário travado; mensagem do app); mutante com o código anterior detectado |
| suíte final (build limpo) | 12 programas, **11.415 verificações** (11.408 + 5 de A1 + 2 de S1), **0 falhas**, 0 avisos; verificador de memória próprio presente em **11 dos 12 programas** (o `testeAssinaturas` só confere assinaturas e não o usa — registro corrigido; a 9A dizia "12"), todos com 0 blocos vivos e 0 erros |
| integridade | `8_Grafo` (70), entradas, rastreamento e resultados anteriores intactos (MD5 da linha de base 9A); só os 4 arquivos autorizados (`5_gravarRelatorioHTML.h`, `TAD_Relatorio.h`, `ProjetoApp.c`, `testeRelatorio.c`) + documentação mudaram; linha de base final em `integridade_9B.txt` |
| N6 (D117) | validação complementar **não realizada**, dispensada do escopo de entrega (não executada, não resolvida) |

Retirados do planejamento obrigatório (D117): testes em Linux; validação de portabilidade
Windows/Linux; AddressSanitizer; UndefinedBehaviorSanitizer; Valgrind; testes adicionais de
disco cheio e de pipe fechado. As limitações correspondentes continuam documentadas
(ARQUITETURA §4.9 e §7.1; README).

#### 9C — Desempenho ✅ executada (aguardando revisão)
Evidências em `Testes/Resultados/Fase9/`: `encerramento_9C.md`, `benchmark_bruto.csv` (20
medições), `benchmark_consolidado.csv`, `benchmark_console.txt`, `grafico_desempenho.png`
(+ script `grafico_desempenho.ps1`). Ferramenta: `desempenhoCPM.c` com a opção `--bruto` (D119).

| V | E | Kahn (ms) | CPM (ms) | Kahn + CPM (ms) | µs/(V+E) |
|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,1416 | 0,1392 | 0,2809 | 0,0703 |
| 10.000 | 29.994 | 4,9055 | 5,8892 | 11,2228 | 0,2806 |
| 50.000 | 149.994 | 54,8089 | 84,2371 | 138,5098 | 0,6926 |
| 100.000 | 299.994 | 134,7692 | 175,2872 | 303,5562 | 0,7589 |

Medianas de 5 repetições (-O2, i3-N305, Windows 11, GCC 14.2.0). Critério abaixo **não
atingido em toda a faixa**: crescimento medido superior ao proporcional (tempo por elemento
10,8× maior de 1k para 100k), próximo do proporcional só entre 50k e 100k (1,10×); causa não
investigada. A complexidade O(V+E) vem da análise do código (§6.1 do encerramento).

Planejamento original desta etapa:
- Benchmarks definitivos de Kahn e CPM, com projetos de até **100.000 tarefas**.
- Ferramentas existentes (A2 — não há `Ferramentas/Benchmark.c`): gerador
  `Ferramentas/GeradorProjeto.c` (D14; DAG aleatório, arestas só de índice menor para maior,
  acíclico por construção) e as 7 medições `Ferramentas/desempenho*.c`:
  `desempenhoGrafo.c` (`mingw32-make desempenho`), `desempenhoLeitura.c`
  (`desempenho-leitura`), `desempenhoOrdenacao.c` (`desempenho-ordenacao`, Kahn e ciclos),
  `desempenhoCPM.c` (`desempenho-cpm`: validação, ida, volta, folgas),
  `desempenhoCaminhosCriticos.c` (`desempenho-caminhos`), `desempenhoRelatorio.c`
  (`desempenho-relatorio`) e `desempenhoSimulacao.c` (`desempenho-simulacao`).
- Cada medição: **mediana** de várias execuções; carregamento (`lerProjeto`), Kahn e CPM
  medidos **separadamente**.
- Análise do crescimento em relação a V+E: separar complexidade teórica de tempo medido;
  distinguir tempo total de tempo por elemento (total ÷ (V+E)); não atribuir causas (ex.:
  cache) sem medição que as sustente.
- Gráfico de tempo de execução exigido pelo professor (tempo × V+E).
- **Critério:** curva tempo × (V+E) aproximadamente linear para Kahn e CPM.

### Fase 10 — Documentação e entrega (só com autorização)
- Relatório acadêmico de 3 a 5 páginas: modelagem do problema como DAG; explicação das
  passadas de ida e volta e por que dependem da ordem topológica; resultados dos três casos
  obrigatórios (exemplo do PDF, projeto de rastreamento de 18 tarefas, projeto gerado de
  100.000 tarefas); tabelas, diagramas de Gantt e gráfico de desempenho.
- Organização do código-fonte e dos arquivos de entrada; README final com instruções de
  compilação e uso.
