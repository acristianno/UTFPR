# Fase 9C — Benchmark definitivo de Kahn e CPM

> **Status: EXECUTADA** (2026-12-05), aguardando revisão. Fase 10 **não iniciada**.

Escopo exclusivo: medir a ordenação topológica (Kahn), o cálculo do CPM e o tempo combinado
em projetos gerados de 1.000 a 100.000 tarefas, com gráfico e análise do crescimento.
Nenhum código de produção alterado; nenhuma funcionalidade, otimização ou refatoração.

## 1. Ferramentas reaproveitadas

| Ferramenta | Uso nesta fase | Alteração |
|---|---|---|
| `Ferramentas/GeradorProjeto.c` | projetos `build/projeto_{1000,10000,50000,100000}.txt` (regra do `Makefile`: 3 dependências por tarefa, semente 1, mesmos parâmetros em todos os tamanhos) | nenhuma |
| `Ferramentas/desempenhoCPM.c` | medição (já media Kahn e `calcularCPM` em intervalos separados, 5 repetições, mediana) | **ajuste só de saída** (abaixo) |
| alvo `build/desempenhoCPM.exe` do `Makefile` | compilação `-O2` | nenhuma |
| `build/ProjetoApp.exe` | conferência independente do caso de 100k (`--resumo`) | nenhuma |

**Ajuste em `desempenhoCPM.c`** (D119): opção `--bruto <arquivo.csv>` que grava, para cada
repetição, `vertices,arestas,repeticao,kahn_ms,cpm_ms,total_ms`, com `total_ms` = Kahn + CPM
**da mesma repetição**. A gravação acontece entre repetições, fora dos intervalos medidos; os
trechos medidos, as validações e a saída no console sem a opção ficam como estavam (conferido:
`desempenhoCPM 1000` → saída 0 e a mesma tabela; sem argumentos ou só `--bruto <arq>` → uso, 2,
nenhum arquivo criado). Compilação: 0 avisos. MD5 `9d2c36fb…` → `a5b8c1ee…`.

O gráfico foi gerado com o controle de gráficos do .NET Framework do próprio Windows
(`System.Windows.Forms.DataVisualization`, via Windows PowerShell 5.1), lendo
`benchmark_consolidado.csv`; o script está em `grafico_desempenho.ps1` (Python não está
instalado; nada foi instalado).

## 2. Ambiente

| Item | Valor |
|---|---|
| Processador | Intel Core i3-N305 (8 núcleos, 8 threads; clock base informado 1.800 MHz) |
| Memória RAM | 7,6 GB |
| Sistema operacional | Windows 11 Home 64 bits, versão 10.0.26300 (build 26300) |
| Compilador | GCC 14.2.0 (MinGW-W64 x86_64-ucrt-posix-seh, WinLibs r3) |
| Compilação | `gcc -std=c11 -Wall -Wextra -Wpedantic -O2 Ferramentas/desempenhoCPM.c` (alvo do `Makefile`) |
| Temporizador | `timespec_get(TIME_UTC)` (`relogioProjeto`); menor incremento observado nesta máquina: **100 ns** (programa à parte no diretório temporário da sessão) |
| Unidade | tempos em **milissegundos (ms)**; tempo por elemento em **microssegundos (µs)** |
| Condições | execução única, um processo, tamanhos em sequência, mesma sessão (2026-12-05 21:12); notebook **na bateria** (52%, descarregando); outros programas do usuário abertos (não controlados) |

## 3. Metodologia

- Cenários: uma família de DAGs (gerador existente, k = 3, semente 1). Quantidades reais lidas
  do grafo pela ferramenta e conferidas no cabeçalho dos arquivos:

  | Tarefas (V) | Dependências (E) | V+E |
  |---:|---:|---:|
  | 1.000 | 2.994 | 3.994 |
  | 10.000 | 29.994 | 39.994 |
  | 50.000 | 149.994 | 199.994 |
  | 100.000 | 299.994 | 399.994 |

- Em cada uma das **5 repetições** por tamanho: `lerProjeto` (fora da medição principal) →
  intervalo 1: `ordenacaoTopologica` (Kahn) → intervalo 2: `calcularCPM` completo (validação da
  ordenação, alocação, ida, volta, folgas). Fora dos intervalos: conferência dos códigos de
  retorno, comparação do CPM com as etapas chamadas uma a uma (`memcmp` dos tempos), liberação
  dos resultados e destruição do projeto. Leitura, Heap, caminhos críticos, relatório, Gantt,
  console e simulação **não** entram nos tempos.
- Combinado: `total = kahn + cpm` em cada repetição; a mediana do combinado é calculada sobre
  esses 5 totais (não é a soma das medianas: em 100k, 303,56 ms ≠ 134,77 + 175,29 = 310,06 ms).
- Resultado principal: **mediana** das 5 repetições (3º valor ordenado), calculada a partir de
  `benchmark_bruto.csv`.
- Validação dos resultados (fora da medição), em todas as repetições de todos os tamanhos: Kahn
  com `GRAFO_SUCESSO` (os V vértices), `calcularCPM` com `CPM_SUCESSO`, etapas idênticas ao
  `calcularCPM`. Caso de 100k: duração total **378**, **56** tarefas críticas — iguais às do
  `ProjetoApp --resumo` (executado nesta fase: T = 378, 56 críticas, 1 caminho) e às da 9A/9B.

Comando: `./build/desempenhoCPM.exe --bruto Testes/Resultados/Fase9/benchmark_bruto.csv 1000 10000 50000 100000`
(saída do console em `benchmark_console.txt`).

## 4. Resultados consolidados (medianas de 5 repetições)

| Vértices | Arestas | Kahn (ms) | CPM (ms) | Kahn + CPM (ms) | Tempo por elemento (µs/(V+E)) |
|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,1416 | 0,1392 | 0,2809 | 0,0703 |
| 10.000 | 29.994 | 4,9055 | 5,8892 | 11,2228 | 0,2806 |
| 50.000 | 149.994 | 54,8089 | 84,2371 | 138,5098 | 0,6926 |
| 100.000 | 299.994 | 134,7692 | 175,2872 | 303,5562 | 0,7589 |

Dispersão do combinado (mínimo–máximo das 5 repetições): 1k 0,27–0,55 ms; 10k 10,79–13,11 ms;
50k 131,77–154,84 ms; 100k 292,95–379,50 ms. Dados brutos: `benchmark_bruto.csv` (20 linhas);
consolidados: `benchmark_consolidado.csv`.

## 5. Gráfico

`Testes/Resultados/Fase9/grafico_desempenho.png` — "Tempo de execução do Kahn e CPM": linhas
Kahn, CPM e Kahn + CPM (medianas), um ponto por tamanho medido, eixo horizontal numérico
proporcional (0 a 100.000 tarefas), eixo vertical em ms, legenda.

## 6. Análise

### 6.1 Complexidade teórica (análise do código; confirmada na auditoria 9A)

- **Kahn — O(V+E):** copia os graus de entrada (O(V)); enfileira os vértices de grau zero
  (O(V)); cada vértice entra e sai da fila uma única vez (O(V)) e, ao sair, sua lista de
  adjacências é percorrida uma vez, decrementando o grau de cada sucessor — cada aresta é
  examinada uma vez (O(E)).
- **CPM — O(V+E):** `calcularCPM` = validação da ordenação (posição de cada vértice num vetor
  indexado por `indice`, cada aresta conferida uma vez: O(V+E)) + ida na ordem topológica (cada
  vértice uma vez, cada aresta uma vez) + volta na ordem inversa (idem) + folgas (O(V)). Não
  há busca por id nem recursão; os acessos são O(1) por vetores indexados.
- **Combinação — O(V+E):** duas etapas sequenciais, O(V+E) + O(V+E) = O(V+E). Nos projetos
  medidos E ≈ 3V, logo V+E ≈ 4V e o crescimento **teórico** é linear na quantidade de tarefas.
- Isso vale para Kahn + CPM, **não** para a aplicação inteira: a ordenação do relatório por ES
  (Heap) custa O(V log V), a enumeração dos caminhos críticos depende da quantidade P e do
  comprimento L dos caminhos (P pode ser exponencial), e leitura e saída dependem do tamanho do
  texto.

### 6.2 Crescimento medido

| Intervalo | V+E cresce | Kahn cresce | CPM cresce | Kahn + CPM cresce | Tempo por elemento |
|---|---:|---:|---:|---:|---:|
| 1k → 10k | 10,01× | 34,64× | 42,31× | 39,95× | 3,99× |
| 10k → 50k | 5,00× | 11,17× | 14,30× | 12,34× | 2,47× |
| 50k → 100k | 2,00× | 2,46× | 2,08× | 2,19× | 1,10× |
| 1k → 100k | 100,15× | 951,8× | 1.259,3× | 1.080,7× | 10,79× |

Tempo por elemento (µs/(V+E)) por etapa: Kahn 0,0355 → 0,1227 → 0,2741 → 0,3369;
CPM 0,0349 → 0,1473 → 0,4212 → 0,4382.

Leitura dos resultados:
- O crescimento medido é **superior ao proporcional** na faixa medida: V+E cresce 100× de 1k
  para 100k e o tempo combinado cresce ~1.081×; o tempo por elemento aumentou ~10,8× (não é
  constante, como seria numa curva perfeitamente linear).
- O excesso diminui com o tamanho: 3,99× (1k→10k), 2,47× (10k→50k) e 1,10× (50k→100k). No último
  intervalo o tempo combinado acompanha quase proporcionalmente o dobro de V+E (2,19× para 2,00×);
  o CPM isolado, 2,08×; o Kahn, 2,46×.
- No gráfico, as curvas parecem quase retas porque os pontos de 1k e 10k ficam próximos de zero
  na escala de 0–350 ms; a tabela de tempo por elemento mostra que a inclinação não é constante.
- Conclusão: a complexidade O(V+E) é estabelecida pela análise do código (§6.1); o benchmark
  mostra tempos da ordem de 0,3 s para 100.000 tarefas e 300.000 dependências e um crescimento
  próximo do proporcional apenas entre 50k e 100k, mas **não** demonstra, sozinho, custo
  constante por elemento em toda a faixa. A causa do aumento do tempo por elemento **não foi
  investigada** (nenhum contador de hardware ou experimento isolado foi feito nesta fase);
  por isso nenhuma causa (cache, alocação, ordem das arestas, frequência do processador etc.)
  é afirmada.

## 7. Limitações observadas

- **Variabilidade:** a amplitude das 5 repetições chega a ~29% da mediana em 100k
  (292,95–379,50 ms) e, em 1k, as duas primeiras repetições levaram cerca do dobro das demais
  (0,55 e 0,54 ms contra 0,27–0,28 ms). A mediana reduz, mas não elimina, esse efeito.
- **Variação entre execuções:** uma execução preliminar, feita com a primeira versão do ajuste
  (que só diferia na ordem de abertura do CSV, corrigida antes da medição definitiva; trechos
  medidos idênticos), foi descartada para que os dados correspondessem à ferramenta entregue;
  nela a mediana do combinado em 100k foi 350,6 ms (vs. 303,6 ms na definitiva, ~15% de
  diferença). Seus dados brutos foram sobrescritos e não fazem parte dos resultados.
- Condições não controladas: notebook na bateria, plano de energia e frequência do processador
  não fixados, outros programas abertos; uma única máquina, uma única família de grafos
  (E ≈ 3V, arestas aleatórias de índice menor para maior), um único dia.
- Valores de 1k (~0,1 ms por etapa) estão a ~1.000 incrementos do relógio (100 ns): medíveis,
  mas mais sensíveis a ruído relativo.
- Tempos de `lerProjeto` aparecem no `benchmark_console.txt` (coluna `carregar`), só como
  registro; não fazem parte da análise.

## 8. Integridade

Referência: linha de base final de `integridade_9B.txt` (seção "ENCERRAMENTO").

| Conjunto | Resultado |
|---|---|
| código, testes, entradas, ferramentas, materiais e documentação (163 arquivos da linha de base) | **162 OK**, 1 diferente: `Ferramentas/desempenhoCPM.c` (ajuste D119, autorizado pelo escopo da 9C) — conferido **antes** da atualização da documentação abaixo |
| código de produção (`Bibliotecas/`, `Projeto/`, `CPM/`, `Relatorio/`, `Simulacao/`, `ProjetoApp.c`), `Makefile`, `GeradorProjeto.c` e demais ferramentas | inalterados |
| `Testes/Entradas/projeto_rastreamento.txt` e demais entradas | inalterados |
| resultados anteriores (30 arquivos de `Testes/Resultados/`) | 30 OK |
| `../8_Grafo` (70 arquivos da linha de base 9A) | 70 OK, 70 arquivos — intacta |
| projetos gerados (`build/`, não versionados) | MD5 `8aa59e2b…` (1k), `0051d558…` (10k), `bb6d0ee7…` (50k), `98c32f9f…` (100k); não regenerados nesta fase |

Depois da conferência, atualizados só na documentação: `CLAUDE.md`, `README.md`,
`Documentacao/ARQUITETURA.md` (status e D119) e `Documentacao/PLANEJAMENTO.md` (seção 9C).
Suíte de testes não reexecutada: nenhum código de produção nem teste mudou; o
`desempenhoCPM.c` não faz parte da suíte e foi verificado pela compilação sem avisos e pelas
execuções descritas em §1.

Arquivos novos (`Testes/Resultados/Fase9/`):

| Arquivo | MD5 |
|---|---|
| `benchmark_bruto.csv` | `605e0bec7b69c5fddb6fb6d3371d2dc8` |
| `benchmark_consolidado.csv` | `9c8a3903ea428d241505f888af82e83e` |
| `benchmark_console.txt` | `9dbfe006ac07089f736e3848afa59ea1` |
| `grafico_desempenho.png` | `364371cf1483fdcde838e767c8af411c` |
| `grafico_desempenho.ps1` | `edfd145d88e2767bd4ed1373bdc0d224` |
| `encerramento_9C.md` | (este arquivo) |

Arquivo modificado: `Ferramentas/desempenhoCPM.c` (`9d2c36fb4a2960120b9679adfa5d0dd9` →
`a5b8c1ee9ee666f95ae44248b41bcf27`).

## 9. Pendências

- Nenhuma pendência de correção.
- Fase 10 (relatório acadêmico e entrega): **não iniciada**, aguarda autorização. A tabela do
  §4 e o `grafico_desempenho.png` estão prontos para uso no relatório.
