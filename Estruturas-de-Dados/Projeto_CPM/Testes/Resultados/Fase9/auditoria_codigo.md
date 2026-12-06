# Fase 9A — Auditoria técnica do código

Data: 2026-12-05. Escopo: todo o código de produção (`Bibliotecas/`, `Projeto/`, `CPM/`,
`Relatorio/`, `Simulacao/`, `ProjetoApp.c`), lido integralmente; testes existentes; execução
da suíte a partir de compilação limpa (`testes_windows.txt`). **Nenhum arquivo de produção
foi modificado** (MD5 de 163 arquivos igual no início e no fim, `integridade_arquivos.txt`).
Não executados nesta etapa (por determinação): ASan, UBSan, Valgrind, Linux, benchmarks.

## 1. Resumo

| Gravidade | Quantidade |
|---|---|
| Crítico | 0 |
| Alto | 0 |
| Médio | 0 |
| Baixo | 2 (A1 reproduzido; A2 documentação) |
| Limitação conhecida | 9 (todas já documentadas e aceitas) |
| Sugestão opcional / observação não confirmada | 3 |

Nenhum defeito que comprometa a correção dos resultados (RF1–RF6) foi encontrado.

## 2. Módulos inspecionados

| Módulo | Arquivos | Linhas | Pontos conferidos |
|---|---|---|---|
| `Bibliotecas/Cap3` (Lista) | 21 | 758 | `incluirInfo` O(1) com `ultimo`; `excluirInfo`/`excluirInfoPos` atualizam `primeiro`/`ultimo` em todos os casos (único, primeiro, meio, último); destruição iterativa; listas não liberam infos |
| `Bibliotecas/Cap4` (Fila, Pilha) | 16 | 255 | FIFO/LIFO O(1); `filaVazia`/`pilhaVazia` devolvem a **quantidade** (semântica do original, usada corretamente com comentário no Kahn); destruição sem liberar infos |
| `Bibliotecas/Cap6` (Grafo) | 17 | 1.257 | `incluirVertice`/`incluirAresta` desfazem tudo em falha (hash → lista, sucessor → predecessor); repetidas recusadas pela tabela de arestas; Kahn sobre cópia dos graus com conferência de índices; ciclo por predecessores não processados com guarda `tamanho < restantes`; `destruirGrafo` libera cada vértice uma vez (dona = `listaVertices`) |
| `Bibliotecas/Hash` | 11 | 377 | encadeamento com listas do Cap3; carga ≤ 3/4 verificada em `long long`; redimensionamento em 2 etapas (alocação antes de mover nós, nunca pela metade); limite `tamanho < (INT_MAX−1)/2`; tabela de vértices só referencia, a de arestas é dona |
| `Bibliotecas/Heap` | 9 | 287 | `2i+1` só calculado com `i < n/2` (sem overflow); build-heap de `n/2−1` a 0; extração guarda o mínimo na posição liberada (vetor permanece permutação); só o descritor é do heap |
| `Projeto/` | 13 | 868 | linha de tamanho arbitrário (buffer dobrado com limite); byte nulo; BOM (acesso a `linha[1..2]` protegido pelo curto-circuito); 4 campos; `converterDuracao` com saturação antes de `INT_MAX`; em qualquer erro `lerProjeto` libera projeto e lista temporária |
| `CPM/` | 16 | 1.277 | validação O(V+E) (permutação, identidade de ponteiros, arestas respeitadas); ida/volta/folgas conforme o PDF; overflow defensivo; validação das entradas antes de contar/enumerar (intervalos antes de subtrações); DP saturada; DFS com `quadros[V]`/`caminho[V]` e guarda `topo >= V` |
| `Relatorio/` | 11 | 1.398 | ordenação (ES, posição topológica) com Heap; buffers fixos do Gantt (`linha[82]`, `eixo[112]`) com limites conferidos para todos os índices (ver §4); `multiplicarDividirRelatorio` sem overflow; UTF-8 estrito sem ler além do `'\0'`; escape `& < > " '`; gravação via temporário + rename |
| `Simulacao/` | 9 | 880 | validação completa antes de alterar; `aplica; chamada única; restaura` em `simularAtraso` e na listagem "depois"; `k > INT_MAX − d` sem somar; comparação exata (prova conferida); resultado dono só de `cpmSimulado.tempos` |
| `ProjetoApp.c` | 1 | 456 | gramática de argumentos (2 para inválidos); proteção do `--html` antes da leitura; códigos 0–6; liberação de ordenação antes do projeto; `fflush(stdout)` final só promove sucesso a 6 |

## 3. Verificação dos aspectos prioritários

| Aspecto | Resultado da inspeção |
|---|---|
| Vazamentos | Todos os caminhos de erro liberam o que alocaram (Kahn, ciclo, CPM, contagem, enumeração, ordenação por ES, HTML, simulação, leitura). Confirmado pelo verificador próprio: 0 blocos vivos nos 12 programas, com falha forçada em cada alocação. |
| Double-free / free inválido | Propriedade única e documentada (grafo dono dos vértices; tarefa dona das strings; resultados donos só dos vetores); funções `liberar*` zeram os ponteiros (repetição segura). Verificador: 0 erros. |
| Use-after-free | Nenhum encontrado por inspeção: `liberarResultadoOrdenacao` e `liberarOrdemRelatorio` vêm antes de `destruirProjeto` no app; o vetor `caminho` da enumeração não é guardado por nenhuma `ProcessarCaminho`. (Confirmação por ferramenta: 9B.) |
| Acessos fora dos limites | Índices de vértices sempre conferidos (`0..V−1`) antes de indexar vetores auxiliares; buffers fixos do Gantt com limite provado; `sequenciaUTF8` não lê após o terminador. Nenhum acesso indevido encontrado. (Confirmação por ferramenta: 9B.) |
| Ponteiros inválidos / não inicializados | Todos os resultados são iniciados (`iniciar*`) antes de qualquer retorno; `ResultadoLeitura` preenchido em todos os retornos; nenhuma leitura de variável não inicializada encontrada. |
| Overflow numérico | Tempos em `long long` (EF ≤ INT_MAX² < 2⁶²); contagens saturadas com indicador; escala sem `t·W`; carga do hash em `long long`; `duracao + k` conferido sem somar; eixo do SVG `t + passo < 2T < 2⁶³`. |
| Conversões inseguras | Sem `atoi`/`sscanf`/`strtol`; `(int) strlen` só em ids limitados pelo buffer de linha (< 2³⁰); `%llu` com `ULLONG_MAX` (GCC/UCRT em modo C11: saída correta nos testes). |
| Restauração de estado | `simularAtraso` e `mostrarSimulacao` restauram na instrução seguinte à única chamada com a duração simulada; testado com falha em cada alocação e erro de escrita durante a listagem "depois". |
| Contratos entre módulos | CPM não roda Kahn; Relatório e Simulação não reimplementam CPM/DFS (grep); D63 conferido em tempo de execução (EF − ES = duração ativa). |
| Complexidade | Conforme `validacao_requisitos.md` §4; nenhuma operação acima do documentado; nenhum `buscarInfoPos`/`contemInfo`/`existeCaminho`/`getCaminho`/`qsort` em produção. |

## 4. Verificação dos buffers fixos do Gantt em texto (`3_mostrarGanttTexto.h`)

- `linha[GANTT_TEXTO_LARGURA_MAXIMA + 2] = linha[82]`; `colunas = W + extra ≤ 81`; o maior
  índice escrito é `colunas` (terminador) ≤ 81.
- Barra: `inicio = floor(ES·W/T) ≤ W−1` (ES < T), `fim ≤ W`; marco em T usa a coluna `W`,
  que só existe quando `extra = 1` (a mesma condição `ES == EF == T` que liga `extra`);
  folga limitada a `W`.
- `eixo[112]`: rótulos em `c ≤ 80`, com até 2 algarismos (escala exata) ou 19 (aproximada,
  só em `c = 80` além de 0/20/40/60); maior índice escrito 98; `eixo[111]` é sempre espaço,
  logo o corte `eixo[i + 1] = '\0'` usa `i + 1 ≤ 111`.

## 5. Achados

### A1 — Baixo (reproduzido): arquivo preexistente `<saida>.tmp` é sobrescrito e, em falha, apagado

- **Arquivo/linha:** `Relatorio/Operacoes/5_gravarRelatorioHTML.h:108` (`fopen(temporario, "wb")`),
  `:117–123` (`rename`/`remove(temporario)`).
- **Operação:** `gravarRelatorioHTML` (`ProjetoApp <arq> --html <saida>`).
- **Descrição:** o nome do temporário é fixo (`<saida>.tmp`). Se já existir um arquivo do
  usuário com esse nome, ele é truncado sem aviso; em sucesso desaparece (renomeado para
  `<saida>`), em falha é removido. A política documentada garante a preservação do
  **destino** e da **entrada**, mas não menciona o temporário.
- **Condições:** existir `<saida>.tmp` que não seja um temporário deixado pelo próprio programa.
- **Impacto:** perda do conteúdo desse arquivo. Não afeta cálculos, a entrada (protegida por
  identidade) nem o destino. Probabilidade baixa (nome incomum).
- **Evidência (diretório temporário da sessão, fora do projeto):**
  ```text
  $ echo "dados do usuario" > rel.html.tmp
  $ ProjetoApp Testes/exemplo_enunciado.txt --html rel.html   -> codigo 0
    resultado: rel.html criado; rel.html.tmp (dados do usuario) desapareceu
  $ mkdir dir.html; echo dados > dir.html.tmp
  $ ProjetoApp Testes/exemplo_enunciado.txt --html dir.html   -> codigo 6
    resultado: dir.html.tmp (dados) removido
  ```
- **Proposta mínima (escolher uma, mediante aprovação):**
  1. *Só documentação* (sem mudar código): registrar no README e no comentário do
     `5_gravarRelatorioHTML.h` que `<saida>.tmp` é reservado e será sobrescrito.
  2. *Código (3–5 linhas):* antes do `fopen`, se `<saida>.tmp` já existir (`fopen(temporario,
     "rb") != NULL`), devolver `RELATORIO_ERRO_ABERTURA` sem tocar em nada (mensagem do app
     já cita o temporário). Exige atualizar `testeRelatorio` com 1 caso. Efeito colateral: um
     `.tmp` órfão de uma execução interrompida passa a bloquear a geração até ser removido.

### A2 — Baixo (documentação): itens desatualizados no planejamento da Fase 9

- **Arquivo:** `Documentacao/PLANEJAMENTO.md`, seção "Fase 9 — Testes e desempenho".
- **Descrição:** a seção ainda pede "Projeto real com ≥ 15 tarefas (tema a escolher)" (já
  cumprido na Fase 7, D77) e cita `Ferramentas/Benchmark.c` (inexistente; as medições estão
  em 8 ferramentas `desempenho*.c`).
- **Impacto:** nenhum no código; pode confundir as etapas 9B/9C e o relatório.
- **Proposta:** anotar na seção (feito nesta etapa, só texto) que o caso real é o D77 e que a
  forma das medições (ferramenta única ou as existentes) será decidida na 9C.

### Limitações conhecidas (já documentadas e aceitas; continuam válidas)

| # | Limitação | Onde está documentada |
|---|---|---|
| L1 | Enumeração de caminhos pode ser exponencial (2^k); `--resumo` só conta | ARQUITETURA §4.8, D57/D58 |
| L2 | Um `ResultadoCPM` de outro projeto idêntico (mesmo V e durações por índice) não é detectável | D46, D63 |
| L3 | Verificador próprio não detecta use-after-free, estouro de bloco nem memória não inicializada | §7.1, N6 (→ 9B) |
| L4 | Erros de escrita por disco cheio (`ENOSPC`) e pipe fechado (`EPIPE`) não testados | §4.8–4.10 |
| L5 | HTML de 100k tarefas ~39–47 MB (46.544.955 bytes nesta suíte); abertura não medida | §4.9 |
| L6 | Escalas aproximadas: texto com T > 80; barras SVG < 2 px alargadas e contadas | D72 |
| L7 | Identificação do mesmo arquivo pode falhar em unidades de rede sem índice de arquivo | §4.9 |
| L8 | Tarefa cujo id começa com `--` não pode ser usada em `--atraso` (gramática estrita) | N8 |
| L9 | Formato: "Sim/Nao" (ASCII) em vez de "sim/não"; `=` para não críticas no Gantt texto | CLAUDE.md, D73 |

### Sugestões opcionais e observações não confirmadas

- **S1 — observação não reproduzida** (`5_gravarRelatorioHTML.h:117–121`): no Windows, se o
  1º `rename` falhar, o destino antigo é removido e o `rename` repetido; se o 2º também falhar
  (ex.: outro processo segurando o temporário entre as duas chamadas), o relatório anterior e
  o novo temporário completo são ambos removidos, o que contradiz o item 3 da política do
  próprio comentário ("o destino NAO e tocado"). Não reproduzido (exige falha entre duas
  chamadas consecutivas); **não** é apresentado como defeito. Alternativa, se desejado:
  `MoveFileExA(tmp, destino, MOVEFILE_REPLACE_EXISTING)` no ramo `_WIN32`, ou manter o
  temporário e informar o nome quando o 2º `rename` falhar.
- **S2 — observação:** o comentário de exemplo em `Bibliotecas/Hash/Operacoes/7_hashString.h`
  menciona `pTarefa`; é só documentação (a biblioteca não depende do Projeto). Nenhuma ação.
- **S3 — observação:** `filaVazia`/`pilhaVazia` devolvem a quantidade (≠ 0 = não vazia), nome
  invertido herdado do original e preservado ("C"). Uso correto e comentado no Kahn. Nenhuma ação.

## 6. Complexidade

Confirmada por inspeção (detalhes e hipóteses do hash em `validacao_requisitos.md` §4):
Kahn, ciclo, CPM, contagem, comparação de caminhos e simulação sem enumeração O(V+E);
build-heap O(V); ordenação por ES O(V log V); memória auxiliar O(V) em todas as operações
principais (comparação: O(1)). Enumeração e saída dependem de P, L, adjacências revisitadas
e volume de saída — não lineares. A aplicação inteira **não** é classificada como linear.

## 7. Limitações desta auditoria

- Inspeção manual + testes existentes; sem ferramentas dinâmicas (ASan/UBSan/Valgrind — 9B).
  Use-after-free, leitura não inicializada e estouro de bloco foram avaliados só por inspeção.
- Apenas Windows/MinGW-UCRT; portabilidade (Linux, `long` de 64 bits, `%llu`) fica para a 9B.
- Sem medições de desempenho (9C); tempos citados são de execução única e só indicativos.
- A1 foi reproduzido manualmente, sem teste automatizado (nenhuma bateria nova criada).
- A referência de integridade não usa MD5 históricos (não registrados); usa o zip original,
  cópias "C", datas e reprodução das saídas (ver `integridade_arquivos.txt`).
