# Fase 9A — Validação dos requisitos (código × enunciado)

Data: 2026-12-05. Fonte dos requisitos: `24_Projeto_Grafos_CPM_Caminho_Critico.pdf`.
Método: cada requisito foi confrontado com o **código-fonte** (lido integralmente nesta
etapa), com os **testes** que o exercitam e com **execuções reais** do `ProjetoApp`
(build limpo, `-O2`). A documentação não foi usada como prova de atendimento.
Suíte completa: `testes_windows.txt` (12 programas, 11.408 verificações, 0 falhas).

## 1. Matriz de atendimento

| Requisito (PDF) | Implementação (arquivo / operação) | Conferência no código (9A) | Testes que comprovam | Execução 9A | Situação |
|---|---|---|---|---|---|
| **RF1** Entrada `id ; descricao ; duracao ; dependencias` | `Projeto/Operacoes/4_lerProjeto.h` (`lerProjeto`, 2 passadas), `4_1_textoLeitura.h` (`lerLinhaArquivo`, `apararTexto`, `idTarefaValido`, `converterDuracao`), `2_incluirTarefa.h`, `3_incluirDependencia.h` | exatamente 4 campos; aparo de bordas; comentário `#`; LF/CRLF/BOM; byte nulo recusado; duração `[+\|-]dígitos` ≤ INT_MAX sem `atoi`; id duplicado/vazio/inválido; dependência inexistente/vazia = erro; repetida = aviso; dependência para tarefa declarada depois (2ª passada); em erro devolve `NULL` sem sobras | `testeProjeto` (281: 18 seções, inclusive 133 verificações de entradas inválidas e falha em cada alocação); `testeOrdenacaoTopologica`/`testeCPM` (leitura do exemplo) | exemplo com o espaçamento **literal do PDF** (`;2          ;`, ` A,B`) → saída idêntica à do `exemplo_enunciado.txt`; `invalido_dependencia.txt` → código 1 com linha e motivo | **Atendido** |
| **RF2** Kahn; ciclo concreto (ex. `C → E → C`) | `Bibliotecas/Cap6/Operacoes/15_ordenacaoTopologica.h` (Kahn com a Fila do Cap4 sobre cópia dos graus), `15_1_identificarCiclo.h` (percurso por predecessores não processados), `15_2_liberarResultadoOrdenacao.h`; texto em `Projeto/Operacoes/8_mostrarSequenciaTarefas.h`; `ProjetoApp.c` código 4 | Kahn FIFO, grafo não alterado, sem recursão; com ciclo: ordem parcial preservada + ciclo com primeiro = último, cada par consecutivo é aresta; vértices só bloqueados ficam fora do ciclo | `testeOrdenacaoTopologica` (188: ciclo C>E>C do PDF, autodependência, vértice bloqueado, múltiplos ciclos, ciclo de 100.000, falha em cada alocação, integração com o app) | `ciclo.txt` → `Ciclo: C -> E -> C`, código 4; `ciclo_bloqueado.txt` → `B -> C -> D -> B` (E bloqueada fora); `autodependencia.txt` → `B -> B` | **Atendido** |
| **RF3** ES, EF, LS, LF, folga, duração total, caminho crítico; **todos** se houver mais de um | `CPM/Operacoes/1_calcularCPM.h` (+ `1_1` validação, `1_2` ida, `1_3` volta, `1_4` folgas), `5_arestaCritica.h`, `6_contarCaminhosCriticos.h` (DP), `7_enumerarCaminhosCriticos.h` (DFS iterativa), `8_mostrarCaminhosCriticos.h` | fórmulas idênticas às do PDF (ida por predecessores na ordem; volta na ordem invertida por sucessores; folga = LS − ES; crítica ⇔ folga 0; total = maior EF); `long long`; caminho = início sem predecessores → fim sem sucessores só por arestas `u→v` críticas com `EF(u) = ES(v)`; enumeração sem limite | `testeCPM` (261: tabela do PDF valor a valor, INT_MAX, duração zero, desconectados, 100k); `testeCaminhosCriticos` (734: referência por força bruta em 600 DAGs, escadas 2^k, overflow, 100k) | caso 1: `A -> C -> E -> F`, T = 11; `multiplos_caminhos.txt`: 2 caminhos; caso 2: 1 caminho, T = 34 | **Atendido** |
| **RF4** Tabela completa ordenada por ES | `Relatorio/Operacoes/1_ordenarTarefasES.h` (registros + Heap mínimo, desempate topológico), `2_mostrarRelatorio.h`; `Bibliotecas/Heap/` | build-heap O(V) + V extrações; ordem estável e determinística por (ES, posição topológica); vetor novo, ordenação topológica intacta; tabela com as 7 colunas do PDF (mesma ordem) + Duração e Descrição | `testeHeap` (51, comparação com `qsort`); `testeRelatorio` (132: tabela exata do exemplo, rastreamento calculado à mão, ES ≠ ordem topológica, empates) | casos 1 e 2: tabela ordenada por ES (ver §2) | **Atendido** (formato: ver observação O1) |
| **RF5** Gantt em texto; alternativa HTML/SVG com críticas em vermelho | `Relatorio/Operacoes/3_mostrarGanttTexto.h`, `3_1_escalarTempoRelatorio.h`; `4_1_gerarGanttSVG.h`, `4_gerarRelatorioHTML.h`, `4_2_escapeHTML.h`, `5_gravarRelatorioHTML.h` | texto: `#` crítica, `.` folga, escala exata até T = 80 e proporcional acima; SVG: críticas `#d92d20` (vermelho), escala inteira exata, escape e UTF-8 válido | `testeRelatorio` (Gantt exato do exemplo, escala aproximada, INT_MAX, UTF-8/Latin-1, falhas de escrita/abertura, mesmo arquivo) | casos 1 e 2 `--gantt`; caso 2 `--html` → 10 barras `class="c"` (vermelhas) + legenda; HTMLs da Fase 7 reproduzidos byte a byte | **Atendido** (formato: ver O2) |
| **RF6** "X atrasou k": prazo mudou e em quanto; caminho crítico mudou | `Simulacao/Operacoes/1_simularAtraso.h` (aplica → `calcularCPM` na mesma ordenação → restaura), `1_1_validarSimulacao.h`, `2_compararCaminhosCriticos.h` (comparação exata O(V+E)), `3_compararTarefasCriticas.h`, `4_mostrarSimulacao.h`; `ProjetoApp.c --atraso ID k [--resumo]` | restauração incondicional logo após a única chamada com a duração simulada; sem novo Kahn; overflow `k > INT_MAX − d` sem somar; saída com "Prazo final mudou: SIM/NAO", "Aumento", "Caminhos criticos mudaram" e listas antes/depois | `testeSimulacao` (9.440: 10 cenários do PDF, rastreamento, aumento = max(0, k − folga), 800 DAGs por força bruta, falha em cada alocação, erro de escrita na listagem "depois", 2^64 sem enumerar, 1k–100k) | §3: 6 cenários do caso 1 e 8 do caso 2 conferidos à mão; arquivo de entrada inalterado (MD5) | **Atendido** |
| **Técnico** Linguagem C | todo o projeto; `-std=c11 -Wall -Wextra -Wpedantic` | — | 12 programas compilam com 0 avisos | build limpo | **Atendido** |
| **Técnico** Modelagem como DAG | tarefa = vértice (`vertice->id` → `Tarefa`), `u → v` = "u antes de v" (`incluirDependencia` cria `dep → tarefa`); ciclo recusado antes do CPM | `validarOrdenacaoCPM` exige ordenação completa e coerente com todas as arestas | `testeCPM` "ordenacao de grafo ciclico nunca chega ao CPM" | ciclo → código 4 sem CPM | **Atendido** |
| **Técnico** Ordenação topológica **na biblioteca de grafo** | `Bibliotecas/Cap6/Operacoes/15_*.h`, incluídos por `Cap6/Grafo.h` | a biblioteca não conhece `Tarefa`, durações nem tempos (única menção a `pTarefa` é um comentário de exemplo em `Hash/Operacoes/7_hashString.h`) | `testeOrdenacaoTopologica` "identificadores genericos (inteiros, nao tarefas)" | — | **Atendido** |
| **Técnico** CPM **fora** da biblioteca, baseado na ordenação | `CPM/` (inclui `Projeto.h`); recebe `ResultadoOrdenacao` pronto; nenhuma chamada a `ordenacaoTopologica` em `CPM/`, `Relatorio/` ou `Simulacao/` (grep) | ida percorre `ordem[0..V-1]`, volta `ordem[V-1..0]` | `testeCPM` "ordenacoes topologicas validas diferentes: mesmo resultado", "ordenacoes rejeitadas" | — | **Atendido** |
| **Padrão do professor** | TAD + `typedef struct x X; typedef X* pX;`, descritores, uma operação por arquivo numerada, agregador + `TAD_*.h`, guards, `void*` + ponteiros para função, header-only | todos os headers com include guard; adaptações marcadas `ADAPTADO`; 11 cópias "C" idênticas ao original | `testeAssinaturas` (8) | — | **Atendido** (arquivos com várias funções auxiliares aprovados, ex. D47) |
| **Caso de teste 1** exemplo do PDF, tabela exata | `Testes/exemplo_enunciado.txt` | — | `testeCPM` (valor a valor), `testeRelatorio` (texto exato), `testeCaminhosCriticos`, `testeSimulacao` (10 cenários) | §2.1 | **Atendido** |
| **Caso de teste 2** projeto real ≥ 15 tarefas | `Testes/Entradas/projeto_rastreamento.txt` (18 tarefas, 24 dependências; durações estimadas) | — | `testeRelatorio` (valores à mão), `testeSimulacao` (64 verificações) | §2.2 | **Atendido** |
| **Caso de teste 3** ~100.000 tarefas, tempo e comportamento linear | `Ferramentas/GeradorProjeto.c` → `build/projeto_100000.txt` (100.000 tarefas, 299.994 dependências, semente fixa) | — | `testeOrdenacaoTopologica`, `testeCPM`, `testeCaminhosCriticos`, `testeRelatorio`, `testeSimulacao` (100k) | §2.3 (execução funcional) | **Funcional atendido**; a medição do tempo e a curva de linearidade pertencem à **9C** |

### Observações de formato (não são defeitos; decisões aprovadas)
- **O1 (RF4):** o PDF usa "sim/não"; o programa escreve "Sim/Nao" (regra de ASCII nas mensagens,
  CLAUDE.md). A tabela traz as 7 colunas do PDF na mesma ordem e acrescenta Duração e
  Descrição à direita. Os **valores** do caso 1 são idênticos aos do PDF.
- **O2 (RF5):** no Gantt em texto do PDF toda execução é `#`; o programa usa `#` para críticas e
  `=` para não críticas (D73, aprovada) — o PDF não pede destaque no texto, só no HTML/SVG.
  As colunas de cada barra coincidem com as do PDF (ex.: B ocupa 0–1 e folga 2–4).

## 2. Casos obrigatórios

### 2.1 Caso 1 — exemplo do enunciado (6 tarefas, 6 dependências)

`./build/ProjetoApp Testes/exemplo_enunciado.txt --gantt` → código 0:

```text
Tarefa   ES   EF   LS   LF   Folga   Critica   Duracao   Descricao
A         0    3    0    3       0       Sim         3   Levantamento de requisitos
B         0    2    3    5       3       Nao         2   Compra de equipamentos
C         3    7    3    7       0       Sim         4   Projeto do sistema
D         3    5    5    7       2       Nao         2   Instalacao da rede
E         7   10    7   10       0       Sim         3   Implementacao
F        10   11   10   11       0       Sim         1   Testes e entrega

Duracao total: 11 unidades de tempo
Caminho 1: A -> C -> E -> F
Total de caminhos criticos: 1
```

ES/EF/LS/LF/folga/crítica: **idênticos à tabela do PDF**, linha a linha. Prazo 11; caminho
A → C → E → F; B pode atrasar 3 e D 2 (folgas). Entrada com o espaçamento literal do PDF:
saída idêntica.

Simulações (`--atraso X k --resumo`), conferidas à mão:

| Cenário | Prazo | Aumento | Prazo mudou | Caminhos mudaram | Caminhos antes → depois | Críticas antes → depois |
|---|---|---|---|---|---|---|
| B +3 (= folga) | 11 → 11 | 0 | NAO | SIM | 1 → 2 (A-C-E-F, B-D-E-F) | 4 → 6 |
| B +4 | 11 → 12 | 1 | SIM | SIM | 1 → 1 (B-D-E-F) | 4 → 4 (+B,D; −A,C) |
| D +2 (= folga) | 11 → 11 | 0 | NAO | SIM | 1 → 2 | 4 → 5 |
| D +3 | 11 → 12 | 1 | SIM | SIM | 1 → 1 (A-D-E-F) | 4 → 4 (+D; −C) |
| A +1 | 11 → 12 | 1 | SIM | NAO | 1 → 1 | 4 → 4 |
| F +0 | 11 → 11 | 0 | NAO | NAO | 1 → 1 | 4 → 4 |

Todos coerentes com aumento = max(0, k − folga).

### 2.2 Caso 2 — projeto de rastreamento veicular (18 tarefas, 24 dependências)

`./build/ProjetoApp Testes/Entradas/projeto_rastreamento.txt --gantt` → código 0. Passadas
refeitas à mão nesta auditoria: H = max(EF E 8, EF F 7) = 8; M = max(J 13, L 18) = 18;
N = max(K 16, M 22) = 22; P = max(N 25, O 21) = 25; R termina em 34.

- Prazo total: **34** dias; tarefas críticas: **10**; não críticas: 8.
- Caminho crítico único: **A → B → E → H → L → M → N → P → Q → R**.
- Folgas: C 6, D 5, F 1, G 6, I 6, J 5, K 6, O 4.
- Durações: estimativas acadêmicas (cabeçalho do arquivo).
- `--html`: 10 barras vermelhas, lista com o caminho; idêntico ao HTML da Fase 7.

Simulações (modo completo), conferidas à mão:

| Cenário | Prazo | Mudou? | Caminhos depois | Tornaram / deixaram |
|---|---|---|---|---|
| F +0 | 34 | prazo NAO, caminhos NAO | 1 | — |
| F +1 (= folga) | 34 | NAO / SIM | 2 (…B-E-H…, …B-F-H…) | +F |
| F +2 | 35 (+1) | SIM / SIM | 1 (A-B-F-H-L-M-N-P-Q-R) | +F / −E |
| H +3 | 37 (+3) | SIM / NAO | 1 (o mesmo) | — |
| C +6 (= folga) | 34 | NAO / SIM | 3 (+ A-C-G-I-K-N…, A-C-G-I-K-O…) | +C,G,I,K,O |
| C +7 | 35 (+1) | SIM / SIM | 2 (só pelos ramos de C) | +C,G,I,K,O / −B,E,H,L,M |
| O +4 (= folga) | 34 | NAO / SIM | 2 (+ …L-O-P…) | +O |
| O +5 | 35 (+1) | SIM / SIM | 1 (A-B-E-H-L-O-P-Q-R) | +O / −M,N |

Arquivo de entrada antes/depois: MD5 `7221aa7bab46751e30dfcc8d17baeee3` (inalterado).

### 2.3 Caso 3 — projeto grande gerado (100.000 tarefas, 299.994 dependências)

`build/projeto_100000.txt` (semente fixa; MD5 `98c32f9ffffb6a0afbe34ce240f44eb5`, igual antes e
depois do `clean`).

- `--resumo` → código 0: T = 378, 56 críticas, 99.944 não críticas, **1** caminho crítico
  (contado por DP, sem enumerar).
- modo padrão → código 0: relatório com as 100.000 linhas ordenadas por ES e o caminho listado
  (100.028 linhas, 8,9 MB).
- `--atraso T1 5 --resumo` (T1 é a 1ª tarefa do caminho crítico) → código 0: prazo 378 → 383
  (+5), caminhos não mudaram, 56 → 56 críticas, duração de T1 restaurada para 7.
- A enumeração de quantidades impraticáveis não é necessária: `--resumo` só conta (escadas
  2^64 e acima de `ULLONG_MAX` testadas no `testeCaminhosCriticos`/`testeSimulacao`).
- Tempos impressos pelo app nesta execução são só indicativos (execução única); a medição
  definitiva (mediana, curva tempo × (V+E)) é da **9C**.

## 3. Consolidação dos testes por requisito (D103)

| Requisito | Programas (verificações relevantes) |
|---|---|
| Bibliotecas (base) | `testeAssinaturas` 8, `testeLista` 47, `testeFilaPilha` 27, `testeHash` 41, `testeGrafo` 198, `testeHeap` 51 |
| RF1 | `testeProjeto` 281 |
| RF2 | `testeOrdenacaoTopologica` 188 |
| RF3 (tempos) | `testeCPM` 261 |
| RF3 (caminhos) | `testeCaminhosCriticos` 734 |
| RF4 / RF5 | `testeRelatorio` 132 (+ `testeHeap`) |
| RF6 | `testeSimulacao` 9.440 |
| Caso 1 | seções "exemplo do professor/enunciado/PDF" em `testeProjeto`, `testeOrdenacaoTopologica`, `testeCPM`, `testeCaminhosCriticos`, `testeRelatorio`, `testeSimulacao` |
| Caso 2 | `testeRelatorio` (21), `testeSimulacao` (64) |
| Caso 3 | seções "grande: … 100.000" em `testeOrdenacaoTopologica`, `testeCPM`, `testeCaminhosCriticos`, `testeRelatorio`, `testeSimulacao` |
| **Total** | **12 programas, 11.408 verificações, 0 falhas** |

Nenhuma bateria nova foi criada nesta etapa (sem justificativa concreta: os requisitos já estão
cobertos; o único achado reproduzido foi verificado manualmente, ver `auditoria_codigo.md`).

## 4. Complexidade (inspeção do código; sem novos benchmarks)

V = tarefas, E = dependências. "Esperado" = hipótese da tabela hash: espalhamento uniforme
(djb2 sobre o id; arestas por índices) e fator de carga ≤ 3/4 (crescimento por duplicação,
custo amortizado O(1)); cada cálculo de hash/comparação custa O(|id|) — com ids de
comprimento limitado, O(1). Pior caso da tabela (todas as chaves num balde): O(n) por operação.

| Operação | Complexidade confirmada | Onde |
|---|---|---|
| Leitura RF1 | O(tamanho do arquivo + V + E) esperado | 2 passadas; busca/inclusão por hash |
| Kahn | O(V + E); memória O(V) | cada vértice entra/sai da fila 1 vez; cada lista de sucessores percorrida 1 vez por ponteiro |
| Identificação do ciclo | O(V + E); memória O(V) | cada vértice visitado ≤ 1 vez; cada lista de predecessores ≤ 1 vez |
| CPM (validação + ida + volta + folgas) | O(V + E); memória O(V) | sem hash, sem busca por posição |
| Contagem dos caminhos | O(V + E); memória O(V) | DP sobre a ordem recebida, soma saturada O(1) |
| Comparação dos caminhos (RF6) | O(V + E); memória O(1) | 3 predicados O(1) por vértice + 1 por aresta |
| Simulação sem enumeração | O(V + E) (+ O(\|id\|) esperado para achar a tarefa) | 4 validações O(V+E) mantidas (decisão da Fase 8) + `calcularCPM` + 2 contagens + comparações |
| Build-heap | O(V) | `construirHeap`: sift-down de V/2 − 1 até 0 |
| Ordenação completa por ES | O(V log V); memória O(V) | build-heap + V extrações O(log V) |
| Enumeração dos caminhos | **não é O(V+E)**: O(V + E + Σ_prefixos(1 + grau de saída)) + custo de saída O(Σ L_i · \|id\|) | DFS iterativa; P pode ser 2^k |
| Relatório texto / HTML | O(V log V) da ordenação + O(V + S) (S = bytes de ids/descrições) + enumeração acima | `2_`, `4_` |
| Gantt texto / SVG | O(V · 81) = O(V) / O(V + S) | largura fixa |

A aplicação inteira **não** é linear: inclui a ordenação O(V log V) e, fora do `--resumo`, a
enumeração e a saída proporcionais aos caminhos.
