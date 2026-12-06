# Arquitetura — Gerenciador de Projetos com Caminho Crítico (CPM)

> **Fase 9C (benchmark definitivo) executada**, aguardando revisão: Kahn e CPM medidos com
> 1k–100k tarefas (E ≈ 3V), mediana de 5 repetições; 100k: Kahn 134,8 ms, CPM 175,3 ms,
> combinado 303,6 ms; tempo por elemento crescente na faixa medida (0,07 → 0,76 µs/(V+E)),
> causa não investigada. Único ajuste: saída CSV no `desempenhoCPM.c` (D119); produção
> inalterada. `Testes/Resultados/Fase9/encerramento_9C.md`. Fase 10 só com autorização.
>
> Status: **Fase 9B (encerramento das correções) encerrada** — D114–D117 aprovadas; D118 (correção
> de S1) autorizada e implementada (§8):
> A1 corrigido (`<saida>.tmp` preexistente é recusado, nunca sobrescrito), A2 (planejamento
> atualizado), S1 corrigido (`MoveFileExA` com `MOVEFILE_REPLACE_EXISTING` no Windows), escopo
> reduzido (Linux/ASan/UBSan/Valgrind dispensados; N6 não realizada). Evidências em
> `Testes/Resultados/Fase9/` (`encerramento_9B.md`); suíte final: 12 programas, 11.415 verificações, 0 falhas. 9A executada e
> revisada (D97, D98, D99, D103, D113). Antes:
> **Fase 8 encerrada e aprovada** (RF6 simulação de atraso de uma tarefa no módulo
> `Simulacao/` — §4.10, §7.7; D81–D96 e N7–N12 **aprovadas** na revisão da Fase 8; D7 superada e
> menu interativo retirado, aprovado). Fases 1–8 encerradas e aprovadas: **RF1 a RF6
> implementados**. Próximas: 9C (desempenho) e 10 (relatório e entrega), só com autorização.

## 1. Visão geral

O projeto é modelado como um DAG: cada tarefa é um vértice e a aresta `u → v`
significa "u precisa terminar antes de v começar".

```text
arquivo .txt ──► Projeto (leitura) ──► Grafo com hash (Cap6) ──► ordenacaoTopologica (Kahn, Cap6)
                                                                       │
                                              ciclo? ──sim──► exibe ciclo concreto e para
                                                                       │ não
                                                                       ▼
                                                  CPM (ida + volta, folgas, críticas)
                                                                       │
                                   ┌───────────────────────────────────┼──────────────────────┐
                                   ▼                                   ▼                      ▼
                      Relatorio (tabela/Gantt)            todos os caminhos críticos   Simulação de atraso
```

Regra do enunciado: **a ordenação topológica pertence à biblioteca de grafo; o CPM
fica fora dela**. A biblioteca de grafo não conhece `Tarefa`, durações nem tempos.

## 2. Organização de diretórios

```text
Projeto_CPM/
├── 24_Projeto_Grafos_CPM_Caminho_Critico.pdf
├── Bibliotecas/                 header-only, CRLF
│   ├── Cap3/                    lista encadeada genérica (adaptada)
│   ├── Cap4/                    pilha e fila (adaptadas)
│   ├── Cap6/                    grafo dirigido com listas de adjacência (adaptado);
│   │                            Fase 4: 15_ordenacaoTopologica, 15_1_identificarCiclo,
│   │                            15_2_liberarResultadoOrdenacao
│   ├── Hash/                    tabela hash genérica (CRIADA na Fase 2)
│   └── Heap/                    Heap Binário mínimo genérico sobre vetor (CRIADO na Fase 7):
│                                Heap.h, TAD_Heap.h, Operacoes/0_structs, 1_criarHeap,
│                                2_construirHeap, 2_1_peneirarAbaixo, 3_extrairMinimo,
│                                4_heapVazio, 5_destruirHeap
├── Projeto/                     módulo Projeto (Fase 3), header-only, LF
│   ├── Projeto.h                agregador (inclui o Grafo)
│   ├── TAD_Projeto.h            tipos, códigos PROJETO_*, protótipos
│   └── Operacoes/
│       ├── 0_struct_Tarefa.h  0_struct_Projeto.h
│       ├── 1_criarProjeto.h         criarProjeto + funções passadas ao grafo
│       ├── 2_incluirTarefa.h        copiarTrecho, incluirTarefa
│       ├── 3_incluirDependencia.h
│       ├── 4_1_textoLeitura.h       lerLinhaArquivo, apararTexto, idTarefaValido, converterDuracao
│       ├── 4_lerProjeto.h           leitura em duas passadas (RF1)
│       ├── 5_buscarTarefa.h         buscarTarefa, buscarVerticeTarefa, quantidades
│       ├── 6_mostrarProjeto.h       listagem preliminar
│       ├── 7_destruirProjeto.h
│       └── 8_mostrarSequenciaTarefas.h  ids das tarefas de uma ordem/ciclo (Fase 4)
├── CPM/                         módulo CPM (Fase 5), header-only, LF; FORA da biblioteca (D31)
│   ├── CPM.h                    agregador (inclui o Projeto e, por ele, o grafo)
│   ├── TAD_CPM.h                tipos, códigos CPM_*, protótipos
│   └── Operacoes/
│       ├── 0_structs.h              TemposTarefa, ResultadoCPM
│       ├── 1_calcularCPM.h          CPM completo + iniciarResultadoCPM
│       ├── 1_1_validarOrdenacaoCPM.h   confere a ordenação recebida, O(V+E)
│       ├── 1_2_calcularIdaCPM.h     ES, EF, duração total
│       ├── 1_3_calcularVoltaCPM.h   LF, LS
│       ├── 1_4_calcularFolgasCPM.h  folga
│       ├── 2_buscarTemposTarefa.h   consultas (vértice, id, críticas, contagem)
│       ├── 3_liberarResultadoCPM.h
│       ├── 4_mostrarTabelaCPM.h     tabela preliminar (não é o RF4)
│       ├── 5_arestaCritica.h        Fase 6: arestaCritica, inicio/fimCaminhoCritico (O(1))
│       ├── 5_1_validarEntradasCaminhosCPM.h  projeto x ordenação x CPM, O(V+E)
│       ├── 6_contarCaminhosCriticos.h        DP + aritmética saturada (ContagemCaminhos)
│       ├── 7_enumerarCaminhosCriticos.h      DFS iterativa + ProcessarCaminho
│       └── 8_mostrarCaminhosCriticos.h       impressão dos caminhos e da contagem
├── Relatorio/                   módulo Relatorio (Fase 7, RF4/RF5), header-only, LF, ASCII (D67)
│   ├── Relatorio.h              agregador (inclui CPM.h e Heap.h)
│   ├── TAD_Relatorio.h          tipos, códigos RELATORIO_*, constantes, protótipos
│   └── Operacoes/
│       ├── 0_structs.h              ItemOrdenacaoRelatorio, OrdemRelatorio, SaidaHTML
│       ├── 1_ordenarTarefasES.h     registros auxiliares + Heap: ordem por ES (D68–D70)
│       ├── 2_mostrarRelatorio.h     tabela RF4 + totais + todos os caminhos (texto)
│       ├── 3_1_escalarTempoRelatorio.h  floor/teto(t·W/T) exato, sem overflow nem double
│       ├── 3_mostrarGanttTexto.h    Gantt em texto (≤ 80 colunas)
│       ├── 4_2_escapeHTML.h         escape, UTF-8/Latin-1, controles
│       ├── 4_1_gerarGanttSVG.h      Gantt em SVG (blocos de 500 tarefas)
│       ├── 4_gerarRelatorioHTML.h   documento HTML completo (CSS embutido, sem JS)
│       └── 5_gravarRelatorioHTML.h  temporário + rename; proteção do arquivo de entrada
├── Simulacao/                   módulo Simulacao (Fase 8, RF6), header-only, LF, ASCII (D81)
│   ├── Simulacao.h              agregador (inclui CPM.h)
│   ├── TAD_Simulacao.h          tipos, códigos SIMULACAO_*, protótipos, contrato
│   └── Operacoes/
│       ├── 0_structs.h              ComparacaoCriticas, ResultadoSimulacao
│       ├── 1_1_validarSimulacao.h   validarSimulacao, converterAtrasoSimulacao, codigoSimulacaoCPM
│       ├── 1_simularAtraso.h        aplicar → recalcular (calcularCPM) → restaurar; comparações
│       ├── 2_compararCaminhosCriticos.h  comparação exata dos conjuntos, O(V+E), com prova
│       ├── 3_compararTarefasCriticas.h   tornaram/deixaram/mantidas, tempos alterados, O(V)
│       ├── 4_mostrarSimulacao.h     saída completa (caminhos antes/depois) ou resumo
│       └── 5_liberarResultadoSimulacao.h
├── Testes/
│   ├── Apoio/                   Verificacao.h (asserções), ContadorMemoria.h (verificador de memória)
│   ├── Unitarios/               testeAssinaturas, testeLista, testeFilaPilha, testeHash, testeGrafo, testeProjeto,
│   │                            testeOrdenacaoTopologica (Fase 4), testeCPM (Fase 5), testeCaminhosCriticos (Fase 6),
│   │                            testeHeap e testeRelatorio (Fase 7), testeSimulacao (Fase 8)
│   ├── Entradas/                arquivos de demonstração (fora de ordem, ciclo, autodependência,
│   │                            ciclo com tarefa bloqueada, inválido, múltiplos caminhos) e
│   │                            projeto_rastreamento.txt (estudo de caso realista, 18 tarefas, §4.9)
│   ├── Resultados/              saídas reais dos testes e das medições
│   └── exemplo_enunciado.txt
├── Ferramentas/
│   ├── desempenhoGrafo.c        medição do grafo (Fase 2)
│   ├── GeradorProjeto.c         gera projetos acíclicos (Fase 3; reaproveitado na Fase 9)
│   ├── desempenhoLeitura.c      medição do carregamento (Fase 3)
│   ├── desempenhoOrdenacao.c    medição do Kahn e da identificação de ciclos (Fase 4)
│   ├── desempenhoCPM.c          medição do CPM: validação, ida, volta, folgas (Fase 5)
│   ├── desempenhoCaminhosCriticos.c  contagem x enumeração, escadas 2^k, Pilha Cap4 x vetor (Fase 6)
│   ├── desempenhoRelatorio.c    ordenação por ES (preparar/construir/extrair), texto, Gantt, HTML (Fase 7)
│   └── desempenhoSimulacao.c    validação, recálculo, comparações, contagens, apresentação (Fase 8)
├── Documentacao/
├── ProjetoApp.c                 programa principal (Fases 3–8: carregamento, Kahn, CPM, caminhos, relatório, Gantt, HTML, --atraso)
├── Makefile                     saída em build/
├── README.md
└── CLAUDE.md
```

## 3. Modelo de compilação (D2 — aprovada)

- Bibliotecas header-only (funções definidas nos `.h`, como no material do professor).
- **Uma unidade de tradução por executável**: cada teste, cada ferramenta e, no
  futuro, `ProjetoApp.c`.
- Includes relativos ao arquivo (`../../Bibliotecas/Cap6/Grafo.h`): compila sem `-I`,
  também pelo Code::Blocks.
- Flags: `-std=c11 -Wall -Wextra -Wpedantic`; testes em `-O0 -g`, desempenho em `-O2`.
  Resultado atual: **zero avisos**, sem `-Wno-error=implicit-function-declaration`.
- Compilador configurável: `mingw32-make CC=...` (padrão `gcc` do PATH). O Makefile
  usa `mkdir -p`/`rm -rf`, por isso deve ser executado a partir de um shell POSIX
  (Git Bash).

## 4. Estruturas de dados definitivas

### 4.1 Lista (Cap3) — inalterada na forma

```c
struct noh   { void *info; struct noh *prox; };
struct dLista{ int quantidade; struct noh *primeiro; struct noh *ultimo; };
```

Inclusão no fim O(1) (ponteiro `ultimo`), confirmada por medição (razão 3,9 entre
1.000.000 e 250.000 inclusões; linear ≈ 4).

### 4.2 Pilha e fila (Cap4)

Ambas sobre `DLista`. **Pilha: topo no início da lista** (D5), então empilhar e
desempilhar são O(1). Fila: entra no fim, sai do início, ambas O(1).

### 4.3 Tabela hash (Hash) — D1

```c
typedef unsigned long (*FuncaoHash)(void *);

struct dTabelaHash{
   int               tamanho;     /* número de baldes */
   int               quantidade;  /* número de infos */
   pDLista          *baldes;      /* listas do Cap3; NULL = balde vazio (criado sob demanda) */
   FuncaoHash        fh;
   FuncaoComparacao  fc;          /* 0 = iguais */
};
```

- Encadeamento separado; cada balde é uma `DLista`; busca no balde com `buscarNohInfo`.
- Fator de carga máximo **3/4**; ao ultrapassar, o tamanho passa a `2·tamanho + 1`.
- Redimensionamento em duas etapas: primeiro aloca tudo o que será necessário
  (se falhar, desfaz e a tabela fica intacta); depois **move os nós existentes**
  religando ponteiros, sem alocar nem copiar. Custo O(n + tamanho), amortizado O(1)
  por inclusão.
- Duplicados (segundo `fc`) são recusados com `HASH_JA_EXISTE`.
- `hashString` (djb2) para chaves textuais.
- Complexidade: busca, inclusão e exclusão **O(1) esperado**, supondo boa dispersão.
  **Pior caso O(n)** (todas as chaves no mesmo balde — testado com hash constante).
- Medido com 100.000 ids `T0..T99999`: 147.455 baldes, carga 0,678, média 1,23 por
  balde ocupado, **maior balde 3**.

### 4.4 Grafo (Cap6) — D3

```c
struct dGrafo{
   pDLista       listaVertices;      /* DONA dos vértices, ordem de inclusão */
   pDTabelaHash  tabelaVertices;     /* índice id → vértice (só referências); NULL = sequencial */
   pDTabelaHash  tabelaArestas;      /* DONA das structs Aresta; NULL = sem hash */
   int           quantidadeArestas;
};

struct vertice{
   void    *id;                      /* pertence a quem usa o grafo */
   int      grau;                    /* grau de SAÍDA == listaAdjacencias->quantidade */
   int      grauEntrada;             /* == listaPredecessores->quantidade */
   int      indice;                  /* 0..V-1, ordem de inclusão, estável */
   pDLista  listaAdjacencias;        /* SUCESSORES */
   pDLista  listaPredecessores;      /* PREDECESSORES */
};

struct aresta{ pVertice origem; pVertice destino; };   /* chave da tabelaArestas */
```

**Campo `grau` original:** o comentário do professor diz que "o grau pode ser obtido
do descritor da lista de adjacências". Num grafo dirigido isso é o **grau de saída**.
A semântica foi preservada; a diferença é que agora `incluirAresta` mantém o campo
atualizado (no original ele ficava sempre 0).

**Índice estável:** como não existe exclusão de vértices (`excluirVertice` é stub no
original e não foi implementada), `indice` nunca muda. O Kahn (Fase 4) usa um vetor
`grauEntrada[V]` indexado por `indice`, **cópia** dos graus — o grafo não é alterado.

**Arestas repetidas (sem busca quadrática):**
- grafo com hash: consulta `tabelaArestas` (chave = par de ponteiros; hash = combinação
  dos índices) — O(1) esperado;
- grafo sem hash (compatibilidade): percorre a **menor** entre sucessores da origem e
  predecessores do destino — O(min(grau, grauEntrada)).

Laços `v → v` são aceitos (representam ciclos e serão detectados no Kahn).

**Dois modos:** `criarGrafo()` mantém a busca sequencial original;
`criarGrafoComHash(...)` usa as tabelas. **O projeto CPM deve usar obrigatoriamente
`criarGrafoComHash`.**

### 4.5 Projeto (Fase 3) — D10, D11

```c
struct tarefa{
    char *id;              /* DONA (cópia) */
    char *descricao;       /* DONA (cópia), bytes preservados (UTF-8/Latin-1) */
    int   duracaoOriginal; /* valor lido; nunca muda depois da leitura */
    int   duracao;         /* valor atual; a Fase 8 altera e restaura a partir da original */
};

struct dProjeto{
    pDGrafo grafo;         /* DONO; criado com criarGrafoComHash */
};

struct resultadoLeitura{   /* preenchido por lerProjeto, também em erro */
    int codigo, linha; char mensagem[512];
    int linhasLidas, avisos;
    double segundosTarefas, segundosDependencias;
};
```

- **Tarefa = id do vértice** (`vertice->id` aponta para a `Tarefa`). O grafo continua
  genérico: só o módulo Projeto conhece o tipo, por meio de `comparaVerticeTarefa`
  e `hashVerticeTarefa` (comparam/espalham `((pTarefa) vertice->id)->id`). Para buscar,
  monta-se uma `Tarefa` "chave" na pilha com apenas o `id`.
- **Sem cópias redundantes:** não há vetor paralelo de tarefas nem contadores
  próprios. `quantidadeTarefas` = `listaVertices->quantidade`, `quantidadeDependencias`
  = `quantidadeArestas`; da tarefa ao vértice: `buscarVerticeTarefa` (O(1) esperado);
  do vértice à tarefa: `vertice->id` (O(1)). As próximas fases usam vetores indexados por
  `vertice->indice` (estável, ordem de declaração).
- **Aresta `u → v`** = "v depende de u" (linha `v ; ... ; u`).

**Leitura (`lerProjeto`) em duas passadas, sem reler o arquivo:**
1. Lê cada linha (buffer dinâmico, sem limite de tamanho), ignora linhas vazias e
   comentários, separa exatamente 4 campos por `;`, apara espaços, valida id,
   descrição e duração e chama `incluirTarefa` (duplicidade detectada pela hash). O
   campo de dependências não vazio é copiado, com o número da linha, para uma
   **lista temporária** (Cap3; um bloco por item, texto embutido).
2. Percorre a lista temporária, separa por `,`, apara e cria cada aresta com
   `incluirDependencia` (as duas pontas localizadas pela hash). Repetida → aviso;
   inexistente → erro.

Justificativa da lista temporária: evita abrir, ler e revalidar o arquivo de novo e
preserva a linha de cada erro; custa memória proporcional ao texto das dependências,
liberada ao fim da leitura. Complexidade (análise do código):
**O(tamanho do arquivo + V + E) esperado**.

**Regras de validação** (códigos em `TAD_Projeto.h`; mensagens com `Linha N:`):

| Situação | Resultado |
|---|---|
| linha vazia / só brancos / primeiro caractere não branco `#` | ignorada |
| espaços e tabulações nas bordas dos campos | removidos |
| quantidade de campos ≠ 4 | `PROJETO_ERRO_CAMPOS` |
| id vazio / com espaço, vírgula, `;` ou controle | `ERRO_ID_VAZIO` / `ERRO_ID_INVALIDO` |
| descrição vazia | `ERRO_DESCRICAO_VAZIA` |
| duração vazia ou não inteira (`3.5`, `3d`, `3 4`, `-`) | `ERRO_DURACAO_INVALIDA` |
| duração negativa | `ERRO_DURACAO_NEGATIVA` (também em `incluirTarefa` direta, desde a Fase 5 — D48) |
| duração > `INT_MAX` | `ERRO_DURACAO_EXCEDIDA` |
| duração `0`, `+7`, `007`, `-0` | aceitas (0, 7, 7, 0) |
| id repetido | `ERRO_ID_DUPLICADO` (linha da 2ª ocorrência) |
| item de dependência vazio (`A,,B`, `A,`) | `ERRO_DEPENDENCIA_VAZIA` |
| dependência inexistente (ids diferenciam maiúsculas) | `ERRO_DEPENDENCIA_INEXISTENTE` |
| dependência repetida | aviso, ignorada (`resultado.avisos`) |
| ciclo / autodependência | aceitos (Fase 4) |
| arquivo inexistente / erro de leitura | `ERRO_ARQUIVO` |
| arquivo vazio ou só comentários | `ERRO_ARQUIVO_VAZIO` |
| byte nulo (0x00) em qualquer linha (arquivo binário, UTF-16) | `ERRO_ARQUIVO_INVALIDO`, com a linha |
| falta de memória | `ERRO_MEMORIA` |

LF, CRLF, mistura dos dois e última linha sem `\n` são aceitos (arquivo aberto em
`"rb"`; o `\r` final é removido). A marca BOM UTF-8 no início é ignorada. Em qualquer
erro, `lerProjeto` libera tudo e devolve `NULL` (nunca um projeto parcial).

### 4.6 Ordenação topológica e ciclos (Fase 4) — D16–D25

Operações da **biblioteca de grafo** (`Bibliotecas/Cap6/Operacoes/15_*.h`), genéricas:
não conhecem tarefas nem durações e não imprimem nada.

```c
struct resultadoOrdenacao{        /* declarado por quem chama (ex.: variável local) */
   pVertice *ordem;               /* vetor DONO; aponta para vértices DO GRAFO */
   int       quantidadeOrdenada;
   int       quantidadeVertices;  /* V no momento da ordenação */
   pVertice *ciclo;               /* vetor DONO; primeiro == último */
   int       quantidadeCiclo;     /* inclui o vértice repetido no fim */
};

#define GRAFO_SUCESSO          1   /* ordenação completa */
#define GRAFO_ERRO_MEMORIA    -2
#define GRAFO_CICLO           -3   /* ordem parcial + um ciclo concreto */
#define GRAFO_ERRO_PARAMETRO  -4   /* ponteiro NULL / nada a procurar */
#define GRAFO_ERRO_ESTRUTURA  -5   /* índices dos vértices incoerentes */

int  ordenacaoTopologica      (pDGrafo, pResultadoOrdenacao);
int  identificarCiclo         (pDGrafo, pResultadoOrdenacao);
void liberarResultadoOrdenacao(pResultadoOrdenacao);
```

**Validade dos campos por retorno de `ordenacaoTopologica`:**

| Retorno | `ordem` / `quantidadeOrdenada` | `ciclo` / `quantidadeCiclo` |
|---|---|---|
| `GRAFO_SUCESSO` | os V vértices em ordem topológica (`quantidadeOrdenada == quantidadeVertices`; com V = 0 o vetor existe e está vazio) | `NULL` / 0 |
| `GRAFO_CICLO` | ordem **parcial preservada**: os vértices que o Kahn processou, numa ordem válida entre si (`quantidadeOrdenada < quantidadeVertices`) | ciclo concreto, `quantidadeCiclo ≥ 2` |
| qualquer erro | `NULL` / 0 | `NULL` / 0 — nada fica alocado |

**Propriedade e tempo de vida:** os dois vetores pertencem ao resultado e são liberados
por `liberarResultadoOrdenacao` (que não libera a struct, nem os vértices; deixa o
resultado vazio; chamar de novo, ou com `NULL`, é seguro). Os vértices continuam do
grafo: libere o resultado antes de destruir o grafo, ou ao menos não leia os vértices
depois disso (liberar os vetores depois do grafo não toca nos vértices — testado). O
conteúdo anterior do resultado é sobrescrito sem ser liberado: libere antes de
reutilizar a mesma variável.

**Kahn (`15_ordenacaoTopologica.h`), sem recursão (D20):**
1. aloca `grausRestantes[V]` (cópia, D17) e `ordem[V]` (D18), mínimo 1 posição;
2. percorre `listaVertices` copiando `grauEntrada` para `grausRestantes[indice]`. Na
   mesma passada confere que cada `indice` está em `0..V-1` e não se repete: o acesso
   direto ao vetor fica seguro sem presumir a propriedade (ela é garantida por
   `incluirVertice`, que atribui `indice = quantidade` e não há exclusão de vértices);
3. cria a fila do Cap4 (D16) e enfileira, na ordem de inclusão, os de grau zero;
4. enquanto a fila não estiver vazia: desenfileira `v`, grava em `ordem`, percorre a
   lista de sucessores **por ponteiro**, decrementa `grausRestantes[w->indice]` e
   enfileira `w` quando chega a zero;
5. se `quantidadeOrdenada == V`, sucesso; senão chama `identificarCiclo`.

O grafo não é modificado (D21): só o vetor auxiliar é decrementado; nenhum campo de
vértice, lista ou tabela é alterado (testes comparam uma assinatura com todos os
índices, graus, ponteiros de nós e ordem das listas antes e depois).

**Desempate (D24):** fila FIFO, sem ordenação alfabética. Vértices iniciais na ordem
de inclusão; os demais entram quando o último predecessor é processado, na ordem da
lista de sucessores. Exemplo do PDF: `A, B, C, D, E, F`.

**Ciclo concreto (`15_1_identificarCiclo.h`, D19):** quando o Kahn para antes, cada
vértice não processado tem **pelo menos um predecessor não processado** (se todos os
predecessores tivessem sido processados, seu grau auxiliar teria chegado a zero e ele
teria entrado na fila). Então:
1. marca os processados (a partir de `ordem`) num vetor `posicao[V]`;
2. começa no primeiro vértice não processado da ordem de inclusão;
3. segue sempre o **primeiro predecessor não processado** da lista, registrando em
   `posicao[indice]` o passo em que cada vértice apareceu;
4. para ao chegar a um vértice já visitado. Como só há `V − quantidadeOrdenada`
   vértices pendentes e nunca falta predecessor pendente, isso acontece em no máximo
   esse número de passos (o código também confere o limite, para nunca estourar o vetor);
5. o trecho entre as duas ocorrências é o ciclo, percorrido **contra** as arestas;
   o resultado é montado começando no vértice repetido, seguido do trecho de trás
   para frente, e fechado com o vértice repetido.

Exemplo: percurso `E, D, C, B, D` → `E` está só bloqueado e fica de fora; ciclo
`D → B → C → D`. Autodependência: percurso `A, A` → `A → A`. Arquivo do PDF
(`ciclo.txt`): `C → E → C`. Garantias (verificadas nos testes): primeiro = último,
cada par consecutivo é uma aresta existente, sem repetição intermediária, só vértices
não ordenados. Um ciclo, não todos (RF2).

`identificarCiclo` também é pública: recebe um resultado com a ordem parcial e
`ciclo == NULL` e devolve `GRAFO_CICLO`; se a ordem não for coerente com o grafo
(vértice pendente sem predecessor pendente), devolve `GRAFO_ERRO_ESTRUTURA`.

**Complexidade (análise do código):**
- Kahn: cada vértice entra e sai da fila no máximo uma vez (O(1) cada: inclusão no fim
  com `ultimo`, remoção da posição 1); cada aresta é examinada uma vez na lista de
  sucessores de sua origem; cópia e enfileiramento inicial O(V). **Tempo O(V + E).**
- Ciclo: marcação e escolha do início O(V); no percurso cada vértice é visitado no
  máximo uma vez e só a lista de predecessores do vértice visitado é percorrida (no
  máximo até o primeiro pendente) — total ≤ E. **Tempo O(V + E).**
- Total da ordenação com ciclo: O(V + E). Nenhuma busca por posição em lista, nenhum
  `contemInfo`, nenhuma consulta à tabela hash (tudo por ponteiro ou por `indice`).
- **Memória auxiliar O(V):** `grausRestantes`, `ordem`, até V nós da fila; no ciclo,
  `posicao[V]`, `percurso[V − ordenados]` e `ciclo[k + 1]`. Pilha de execução O(1).
- Alocações: 2 vetores + 2 (fila) + 1 por vértice enfileirado; o ciclo, mais 3.

Conversão para texto: fora da biblioteca, em `mostrarSequenciaTarefas` (módulo
Projeto), que lê `((pTarefa) v->id)->id`.

### 4.7 CPM — tempos e folgas (Fase 5) — D31–D47

Módulo `CPM/`, **fora** da biblioteca de grafo (D31). Recebe o projeto e a ordenação
topológica já calculada pela biblioteca e não executa o Kahn de novo (D34). A biblioteca
de grafo **não foi alterada** (conferido por MD5).

```c
struct temposTarefa{            /* tempos de UMA tarefa */
    long long ES, EF, LS, LF, folga;
};

struct resultadoCPM{            /* declarado por quem chama (ex.: variável local) */
    pTemposTarefa tempos;       /* vetor DONO, indexado por vertice->indice (D32) */
    int           quantidadeTarefas;   /* V no momento do cálculo */
    long long     duracaoTotal; /* maior EF */
};
```

- Tempos, folgas e duração total em `long long` (D13, D33); a duração da tarefa continua
  `int`. As passadas usam a duração **atual** (`duracao`), nunca `duracaoOriginal`.
- **Sem campo `critica`**: tarefa crítica ⇔ `folga == 0` (D36), derivada nas consultas.
- Nada é gravado em `Tarefa`, `Vertice` ou na ordenação (D35); o resultado guarda apenas
  números. Vários resultados podem coexistir sobre o mesmo projeto (D38) — por exemplo, o
  CPM antes e depois de alterar uma duração (testado).
- O resultado **não guarda ponteiro para o projeto** (D46): consultas por vértice
  acessam `tempos[vertice->indice]` em O(1). Os índices só valem para o projeto do
  cálculo: **nunca** consulte com vértices de outro projeto (só o intervalo do índice é
  conferido; um vértice estranho com índice válido devolveria tempos errados sem erro).
  Os tempos representam as durações **do momento do cálculo**: alterar uma duração não
  atualiza o resultado.

**Códigos (D41):** `CPM_SUCESSO` (1), `CPM_ERRO_MEMORIA` (−1), `CPM_ERRO_PARAMETRO` (−2),
`CPM_ERRO_ORDENACAO_INCOMPLETA` (−3: parcial, com ciclo registrado ou de tamanho diferente),
`CPM_ERRO_ORDENACAO_INVALIDA` (−4: índice inválido/repetido, vértice de outro projeto,
dependência desrespeitada), `CPM_ERRO_DURACAO_INVALIDA` (−5: duração atual negativa),
`CPM_ERRO_OVERFLOW` (−6, defensivo — ver abaixo).

**`calcularCPM(projeto, ordenacao, resultado)`** = validar → alocar `tempos[V]` → ida →
volta → folgas. É a única operação que o programa principal usa (D43). As etapas são
públicas só para testes e medição e **não conferem** suas pré-condições:

| Etapa | Pré-condições |
|---|---|
| `validarOrdenacaoCPM` | nenhuma (confere tudo; não altera nada) |
| `calcularIdaCPM` | ordenação aprovada por `validarOrdenacaoCPM` para **este** projeto, sem mudanças depois; `tempos` alocado com `quantidadeTarefas == V` |
| `calcularVoltaCPM` | as anteriores e `calcularIdaCPM` concluída no mesmo resultado |
| `calcularFolgasCPM` | ida e volta concluídas no mesmo resultado |

| Situação | Estado do resultado |
|---|---|
| `CPM_SUCESSO` | `tempos` com V posições (V = 0: vetor de 1 posição, `duracaoTotal` 0) |
| qualquer erro | vazio: `tempos == NULL`, quantidades 0, nada alocado |

- **Pré-condições:** ordenação devolvida por `ordenacaoTopologica` com `GRAFO_SUCESSO`
  sobre o mesmo projeto, sem alterações no projeto desde então (o que é **conferido**). O
  conteúdo anterior de `resultado` é sobrescrito sem ser liberado (mesmo padrão da Fase 4).
- **Validade:** o resultado continua legível depois de liberar a ordenação (testado), mas
  só descreve o projeto enquanto ele não mudar; nova tarefa, dependência ou duração exigem
  recalcular (uma ordenação antiga também passa a ser recusada — testado).
- **Liberação:** `liberarResultadoCPM` libera só o vetor `tempos` e deixa o resultado vazio;
  chamar de novo ou com `NULL` é seguro. Não toca no projeto, nas tarefas, no grafo, na
  ordenação nem em outros resultados.

**Validação da ordenação (`1_1`, D42)** — sem corrigir nada, em O(V + E):
1. ponteiros não nulos (`CPM_ERRO_PARAMETRO`);
2. sem ciclo registrado, `quantidadeVertices == quantidadeOrdenada == V`, vetor presente
   (`..._INCOMPLETA`);
3. cada posição: vértice não nulo, índice em 0..V−1 e ainda não visto; preenche
   `posicao[indice]` (vetor temporário de V inteiros). V índices distintos = permutação;
4. cada vértice de `listaVertices` deve ser **o mesmo ponteiro** que está na ordem com o
   seu índice (`ordem[posicao[u->indice]] == u`): rejeita vértices de outro projeto mesmo
   com índices válidos (`..._INVALIDA`);
5. para cada aresta u → v (lista de sucessores): `posicao[u] < posicao[v]` — inclui o laço
   u → u (`..._INVALIDA`).

As listas de predecessores são o espelho das de sucessores (invariante de `incluirAresta`),
por isso basta conferir uma delas. Custo medido: ~40% do CPM completo (§7.4); mantida completa, sem otimizações (revisão).

**Passada de ida (`1_2`):** percorre `ordem[0..V−1]`. Para cada `v`: `ES = 0`; para cada
predecessor `u` (lista `listaPredecessores`, por ponteiro) `ES = max(ES, tempos[u->indice].EF)`;
`EF = ES + d(v)`; `duracaoTotal = max(duracaoTotal, EF)`. Quando `v` é processado, todos
os predecessores já vieram antes na ordem — por isso a ordem topológica é necessária.

**Passada de volta (`1_3`):** percorre a **mesma** ordem de `V−1` a `0`. Para cada `v`:
`LF = duracaoTotal`; para cada sucessor `w` (`listaAdjacencias`) `LF = min(LF, tempos[w->indice].LS)`;
`LS = LF − d(v)`. Todas as tarefas finais partem da **mesma** duração total global; não há
vértices artificiais de início/fim (D37). Num componente mais curto que o projeto, as
tarefas ficam com folga > 0 (ex.: independentes 10 e 3 → folgas 0 e 7).

**Folgas (`1_4`):** `folga = LS − ES` (igual a `LF − EF`), percorrendo o vetor. O(V).

**Aritmética e overflow (D33, D41):** a duração (`int`) é convertida para `long long`
**antes** da soma, e a ida confere `ES > LLONG_MAX − d` antes de somar
(`CPM_ERRO_OVERFLOW`). Com os tipos atuais esse erro é **inalcançável**: EF é a soma das
durações de um caminho com no máximo V ≤ `INT_MAX` tarefas de duração ≤ `INT_MAX`, logo
EF ≤ `INT_MAX`² < 2⁶² < `LLONG_MAX`. Na volta, 0 ≤ LS ≤ LF ≤ `duracaoTotal`. Testado: cadeia
de 100.000 tarefas com `INT_MAX` → 214.748.364.700.000; 3 × `INT_MAX` = 6.442.450.941
(> 2³² − 1), inclusive pelo `ProjetoApp`.

**Complexidade (análise do código):**
- validação: passos 3 e 4 O(V); passo 5 visita cada aresta uma vez — **O(V + E)**;
- ida: cada vértice uma vez e cada aresta uma vez (na lista de predecessores do destino) — **O(V + E)**;
- volta: idem, nas listas de sucessores — **O(V + E)**;
- folgas: **O(V)**; total do `calcularCPM`: **O(V + E)**;
- memória adicional **O(V)**: `posicao[V]` (temporário, liberado na validação) e `tempos[V]`
  (40 bytes por tarefa); pilha O(1), **sem recursão** (D39);
- nenhuma consulta à tabela hash, nenhuma busca por posição em lista, nenhum laço aninhado
  sobre vértices (a hash só é usada por `buscarTemposTarefa`, quando a consulta parte do id);
- alocações: exatamente 2 (`posicao` e `tempos`); cada uma testada com falha forçada.

**Consultas (`2_`):** `buscarTemposVertice` (O(1), por índice), `buscarTemposTarefa` (O(1)
esperado, pelo id via hash), `verticeCritico`/`tarefaCritica` (1, 0 ou
`CPM_ERRO_PARAMETRO` — negativo: compare com `== 1`), `contarTarefasCriticas` (O(V)).

**Tabela preliminar (`4_`, D44, aprovada temporariamente):** `mostrarTabelaCPM` imprime as tarefas na ordem de
declaração, com as larguras do exemplo (crescem com o id mais longo e com os algarismos da
duração total). Serve só para conferir os cálculos; o relatório do RF4 (ordenado por ES) é
da Fase 7.

### 4.8 Caminhos críticos (Fase 6) — D49–D66

Ainda no módulo `CPM/` (fora da biblioteca). Recebe o projeto, a ordenação topológica e o
`ResultadoCPM` já existentes: **não** executa o Kahn nem recalcula o CPM (D59). Nenhuma
biblioteca nem o módulo Projeto foram alterados (MD5 antes/depois); no CPM, só
`CPM.h`, `TAD_CPM.h` e `0_structs.h` ganharam adições.

```c
struct contagemCaminhos{          /* declarada por quem chama */
    unsigned long long quantidade;  /* exata se overflow == 0 (inclusive ULLONG_MAX) */
    int                overflow;    /* 1: real > ULLONG_MAX; quantidade saturada em ULLONG_MAX */
};
struct quadroDFS{                 /* interno da enumeração: um por profundidade */
    pVertice vertice;
    pNoh     proximo;             /* próximo nó NÃO examinado da lista de sucessores */
    int      expandiu;            /* já saiu por alguma aresta crítica? */
};
struct impressaoCaminhos{ FILE *saida; ContagemCaminhos numero; };   /* contexto da impressão */
typedef int (*ProcessarCaminho)(pVertice const *caminho, int quantidade, void *contexto);
```

**Definições (D49)** — todas O(1), por `vertice->indice`:

| Conceito | Condição | Por que não basta menos |
|---|---|---|
| aresta crítica `u → v` (aresta **existente**) | `folga(u) = 0`, `folga(v) = 0` e `EF(u) = ES(v)` | `A(1)→C(1)`, `A→B(5)→C`: A e C críticas, mas `EF(A)=1 ≠ ES(C)=6` |
| início de caminho crítico | sem predecessores, folga 0, `ES = 0` | `A(0)→B`: B tem `ES = 0` mas tem predecessor |
| fim de caminho crítico | sem sucessores, folga 0, `EF = T` | `X→Z(0)`: X tem `EF = T` mas tem sucessor |

`arestaCritica(cpm, u, v)` tem como **pré-condição** que `u → v` exista (não é conferido:
ela olha só os tempos). Nos percursos internos isso é garantido, pois `v` vem da lista de
sucessores de `u`. Caminho crítico = início → … → fim só por arestas críticas; pela
continuidade, a soma das durações é exatamente `T` (equivale a "caminho fonte→sumidouro de
duração máxima", que é como a referência dos testes os encontra). Sem vértices
artificiais (D37): vários inícios/fins, componentes desconectados e tarefas isoladas são
naturais; com `T = 0`, todos os caminhos fonte→sumidouro são críticos.

**Propriedade usada pela enumeração:** numa tarefa crítica `v` com sucessores,
`LF(v) = min LS(w) = EF(v)`, então existe `w` com `LS(w) = EF(v) ≤ ES(w) ≤ LS(w)`: `w` é
crítica e `v → w` é crítica. Uma crítica sem sucessores tem `EF = LF = T`: é fim. Logo,
partindo de um início, seguir arestas críticas **sempre** chega a um fim (nenhum ramo
morto), e toda aresta crítica está em algum caminho crítico completo.

**Validação das entradas (`5_1_validarEntradasCaminhosCPM`, D63)** — chamada pela contagem e
pela enumeração antes de qualquer outra coisa:

| Conferido em tempo de execução | Código |
|---|---|
| ponteiros não nulos | `CPM_ERRO_PARAMETRO` |
| ordenação completa, do próprio projeto (identidade dos ponteiros), coerente com toda aresta — `validarOrdenacaoCPM` da Fase 5, O(V+E) | `_ORDENACAO_INCOMPLETA` / `_INVALIDA` |
| `cpm` não vazio e com V posições | `CPM_ERRO_RESULTADO_INCOMPATIVEL` |
| por tarefa: `0 ≤ ES ≤ EF ≤ LF ≤ T`, `0 ≤ LS ≤ T`, `EF − ES =` duração **atual**, `folga = LS − ES ≥ 0` (intervalos conferidos antes das subtrações: sem estouro mesmo com valores adulterados) | `CPM_ERRO_RESULTADO_INCOMPATIVEL` |

`EF − ES = duração atual` recusa um resultado **desatualizado** (duração alterada depois do
cálculo — testado; restaurada a duração, volta a ser aceito). **Pré-condição não
conferível:** um `cpm` de **outro** projeto com o mesmo V e as mesmas durações por índice
passa nas verificações (o resultado não guarda referência ao projeto, D46) — teste
documenta esse limite. Na enumeração, tempos incoerentes que passem pela validação são
detectados durante a busca (crítica com sucessores sem saída crítica, ou ramo crítico que
termina fora de um fim) → `CPM_ERRO_RESULTADO_INCOMPATIVEL`.

**Contagem por programação dinâmica (`6_`, D52, D56):** vetor `parcial[V]` de
`ContagemCaminhos` (16 bytes por tarefa), indexado por `indice`; percorre a ordenação
**recebida**:

```text
para cada v na ordem topológica:
    se v é início crítico: parcial[v] = 1         (sem predecessores: nada a apagar)
    se parcial[v] > 0:
        se v é fim crítico: total += parcial[v]
        para cada sucessor w (por ponteiro): se v → w é crítica: parcial[w] += parcial[v]
```

Quando `v` é processado, todos os seus predecessores já foram (ordem topológica), então
`parcial[v]` está completo antes de ser propagado. Cada caminho é contado uma única vez, no
seu fim.

**Overflow (D56):** antes de cada soma confere `a > ULLONG_MAX − b`; se excederia, ou se a
parcela já estava em overflow, o resultado vira `{ULLONG_MAX, overflow = 1}` (nunca volta a
zero). `{ULLONG_MAX, 0}` = exatamente `ULLONG_MAX`; `{ULLONG_MAX, 1}` = "mais de". O
controle vale nas contagens intermediárias (`parcial[w]`) e na soma final. O overflow é
"contagioso", o que é correto porque todo prefixo crítico se completa (total ≥ qualquer
parcial). Testado com `ULLONG_MAX` obtido de `<limits.h>` (largura B contada no teste, não
presumida): `2^(B−1)` exato; `2^0 + … + 2^(B−1) = ULLONG_MAX` exato; `ULLONG_MAX + 1` (só na
soma final); dois fins com `2^(B−1)` cada (só na soma final); `2^B` e `2^(B+3)` (overflow
intermediário propagado). Sem biblioteca de precisão arbitrária.

**Enumeração por DFS iterativa (`7_`, D50, D51, D54, D57):**
- `quadros[V]` (a pilha) e `caminho[V]` (o caminho atual, entregue à função) — **2
  alocações**, feitas antes do primeiro caminho; profundidade ≤ V num DAG (conferido).
- Para cada início crítico (ordem de declaração): empilha; no topo, se o vértice não tem
  sucessores entrega `caminho[0..topo]` (ou acusa incoerência se não for fim); senão avança
  `proximo` até a próxima aresta **crítica**, empilha o sucessor e guarda o irmão seguinte;
  esgotados os sucessores, desempilha (volta ao último ponto de ramificação).
- Sem conjunto de visitados: um vértice aparece em vários caminhos. Sem recursão. Ao descer,
  só `caminho[topo]` é escrito (o caminho nunca é copiado); retomar um quadro é O(1) (sem
  busca por posição).
- Ordem de saída: inícios na ordem de declaração; ramos na ordem das listas de sucessores.

**Pilha em vetor em vez da Pilha do Cap4 (D51 → D65):** a Pilha do professor guarda `void*`
numa lista encadeada: cada empilhar faz `malloc` (nó) e cada desempilhar `free`; os quadros
precisariam de outro `malloc` cada; e, sem "consultar o topo", avançar o `proximo` do quadro
do topo exige desempilhar e reempilhar. A variante com a Pilha, implementada só na
ferramenta de desempenho, fez ~12 alocações por caminho na escada (12.582.902 para 2²⁰
caminhos) e foi **15–44× mais lenta** (§7.5); além disso, uma falta de memória poderia
ocorrer no **meio** da enumeração, com caminhos já entregues. Com vetores: 3 alocações no
total (2 + a da validação), todas antes do primeiro caminho. A Pilha do Cap4 continua
intacta e disponível.

**Processamento por ponteiro para função (D55):** a função recebe `(caminho, quantidade,
contexto)`; o **vetor é reutilizado** (vale só durante a chamada; para guardar, copie); ela
não deve alterar caminho, grafo, tarefas/durações, ordenação nem CPM. Retornos:
`CPM_CAMINHO_CONTINUAR` (1), `CPM_CAMINHO_INTERROMPER` (0) → enumeração devolve
`CPM_ENUMERACAO_INTERROMPIDA` (2, **não** é sucesso), qualquer outro valor →
`CPM_ERRO_PROCESSAMENTO` (−8). `processados` informa quantos caminhos foram entregues
(saturado, com overflow). Em todos os retornos os vetores são liberados.

**Apresentação (`8_`):** `imprimirCaminhoCritico` (uma `ProcessarCaminho`) escreve
`Caminho N: A -> C -> E -> F`, numerando com `ContagemCaminhos` (depois de `ULLONG_MAX`
escreve `Caminho >ULLONG_MAX`, nunca volta a 1) e devolve erro se `fprintf`/`fputs`
falharem ou o arquivo ficar com indicador de erro; `mostrarCaminhosCriticos` liga a
enumeração à impressão e confere `fflush`/`ferror` no fim; `escreverContagemCaminhos`
escreve o número exato ou `mais de 18446744073709551615 (excede o limite representavel)`.

**Complexidade (análise do código):**

| Operação | Tempo | Memória auxiliar |
|---|---|---|
| `arestaCritica`, `inicio/fimCaminhoCritico` (aresta existente) | O(1) | O(1) |
| validação das entradas | O(V + E) | O(V) temporária (a da Fase 5) |
| contagem (DP) | O(V + E) com contadores de tamanho fixo (cada vértice e cada aresta uma vez) | O(V): `parcial[V]` |
| enumeração | O(V + E) + Σ sobre os nós da árvore da DFS de (1 + grau de saída) ≤ O(V + E + P·(L + Σ graus do caminho)), mais o custo da função (imprimir: O(P·L)) | O(V): `quadros[V]`, `caminho[V]`; nenhum caminho guardado |

P = número de caminhos, L = maior comprimento. A enumeração **não** é O(V + E): k
ramificações binárias sucessivas dão 2^k caminhos (10 → 1.024; 20 → 1.048.576;
30 → 1.073.741.824; 64 → 2⁶⁴). Qualquer enumeração explícita custa ao menos o tamanho da
saída (Σ comprimentos). Ao revisitar um vértice por prefixos diferentes, sua lista de
sucessores — **inclusive as arestas não críticas** — é percorrida de novo a cada visita; não
há ramos mortos (propriedade acima), então todo vértice empilhado está em algum caminho
entregue. A contagem não depende de P: 2⁶⁴ caminhos são contados em ~10 µs (§7.5).

**Integração (`ProjetoApp`):** depois da tabela e dos totais, conta (DP); no modo padrão
escreve `CAMINHOS CRITICOS`, um aviso **antes** da listagem se houver ≥ 100.000 caminhos ou
overflow (D64), todos os caminhos sem limite (D57), `Duracao: T` e
`Total de caminhos criticos: N` (ou "mais de …"); confere que o número listado é igual ao
contado. `--resumo` mostra o tempo da contagem e `Caminhos criticos (contados, nao listados):
N`, sem enumerar (D58). Erro de escrita na listagem → mensagem de listagem **incompleta** em
`stderr` e código de saída **6** (D61); falta de memória → 3; demais erros → 5.

**Contrato do `ResultadoCPM` (D63, aprovada):** o resultado recebido pela contagem e pela
enumeração **deve pertencer ao projeto correspondente e ter sido produzido por
`calcularCPM`** (sobre as durações atuais). A validação acima é mantida como está; não há
mecanismo de identificação do projeto nem validações adicionais do resultado.

**Erros de escrita (D61, aprovada; revisão da Fase 6):**
- `imprimirCaminhoCritico` confere cada `fprintf`/`fputs`/`fputc` e `ferror`;
  `mostrarCaminhosCriticos` confere `fflush` + `ferror` no fim. Assim, um erro que só aparece
  ao **descarregar o buffer** também vira `CPM_ERRO_PROCESSAMENTO` → saída 6 com a mensagem
  de listagem incompleta.
- Correção pontual da revisão: no fim do `main`, uma execução que terminaria com 0 descarrega
  o `stdout`; se falhar, sai com **6** ("Erro de escrita na saida padrao"). Antes, o
  `--resumo` (cuja saída cabe toda no buffer) saía com 0 sem ter escrito nada. Códigos 1–5 são
  preservados (ex.: ciclo continua 4).
- **O que foi testado:** stdout redirecionado para um arquivo aberto **somente para leitura**
  (`1<arquivo`): as escritas vão para o buffer e a falha só aparece no descarregamento — modo
  padrão → 6 com "INCOMPLETA"; `--resumo` → 6; ciclo → 4. Na função: `FILE` aberto em
  `"rb"` → `CPM_ERRO_PROCESSAMENTO` no 1º caminho.
- **Limitações (não testado):** disco cheio, pipe fechado pelo leitor e falhas no meio de uma
  listagem longa com o buffer já descarregado várias vezes; o texto impresso **antes** da
  seção de caminhos (tabela, totais) não é conferido linha a linha — uma falha ali só é
  percebida pelo `ferror` na listagem ou no descarregamento final.

### 4.9 Relatório definitivo e Gantt (Fase 7) — D67–D80

**Responsabilidade (D67, D79).** O módulo `Relatorio/` **só apresenta**: recebe o projeto, a
ordenação topológica e o `ResultadoCPM` já calculados. Não executa Kahn, não recalcula o CPM,
não altera tarefas, grafo, ordenação nem resultados (verificado por assinatura antes/depois em
`testeRelatorio`). Caminhos críticos: contados e enumerados pelas operações da Fase 6 por meio
de funções `ProcessarCaminho` (D76) — nenhuma DFS nova. `Bibliotecas/` (exceto o novo `Heap/`),
`Projeto/` e `CPM/` ficaram **idênticos** (MD5 de 94 arquivos antes/depois).

**Heap Binário (D69) — `Bibliotecas/Heap/`, genérico (`void*` + `FuncaoComparacao`).**
Algoritmos da apresentação `apresentacao_heaps_exemplos.pdf`: usos e heapsort (p. 5); chave
composta para empates, pois heaps não são estáveis (p. 6); propriedade `pai ≤ filho` (p. 8);
vetor com raiz em 0, filhos `2i+1`/`2i+2` (p. 10); extração com *sift-down* (p. 13);
*build-heap* linear (p. 15). A inserção com *sift-up* (p. 11) **não** foi implementada: todos
os elementos já existem quando o heap é construído (sem inserção, `decrease-key` ou união).
- `construirHeap`: `peneirarAbaixo(i)` para `i = n/2 − 1 … 0` → O(n) (soma das alturas).
  Medido: 1,00–1,01·V comparações nos projetos ordenados por Kahn (ES quase em ordem) e
  1,87·n (aleatório) a 2,00·n (decrescente) no `testeHeap` — sempre ≤ 2n.
- `peneirarAbaixo`: enquanto `i < n/2` (tem filho esquerdo), escolhe o menor filho (o direito
  só se **estritamente** menor), para se o pai é ≤ e senão troca e desce. O(log n), iterativo.
  `2i+1` só é calculado com `i < n/2`: sem overflow de índice.
- `extrairMinimo`: guarda `e[0]`, move o último para a raiz, coloca o mínimo na posição que
  saiu do heap e peneira → O(log n). O vetor continua uma permutação dos mesmos ponteiros
  (termina em ordem não crescente, como no heapsort). Medido: 1,50–1,70·n·log₂n comparações (≤ 2).
- **Memória (propriedade):** o heap é dono **apenas do próprio descritor** (única alocação).
  O **vetor** e os **elementos** pertencem a **quem chama**: o heap não os copia, não os
  aloca e não os libera (`destruirHeap` libera só o descritor). O heap **modifica a ordem**
  dos ponteiros no vetor recebido (constrói e extrai reorganizando as posições; ao fim, o
  vetor é uma permutação dos mesmos ponteiros, em ordem não crescente); os elementos
  apontados nunca são alterados. Enquanto o heap estiver em uso, quem chama não deve alterar
  nem liberar o vetor.

**Ordenação por ES (D68, D70) — `ordenarTarefasES`.** Registros auxiliares
`{vertice, ES, posicaoTopologica}` (posição = índice em `ordenacao.ordem`), um vetor de ponteiros
para eles, heap mínimo com `compararItensRelatorio` (ES crescente; empate: posição topológica
crescente; só comparações relacionais). Constrói (O(V)) e extrai V vezes (O(V log V)) para um
vetor **novo** `OrdemRelatorio.vertices`; a ordenação topológica não é tocada. Memória
auxiliar O(V): 4 alocações (registros, ponteiros, resultado, descritor); em qualquer falha,
nada fica alocado e a ordem fica vazia. O desempate é determinístico e respeita a precedência
mesmo entre tarefas de duração zero com o mesmo ES (u → v ⇒ posição(u) < posição(v)). A mesma
ordem é usada pela tabela, pelo Gantt em texto e pelo HTML. Substitui a ideia anterior de
Merge Sort; não há `qsort`/Merge/Quick Sort em produção (o `qsort` aparece só nos testes,
como referência independente, e na mediana das ferramentas).

**Relatório em texto (RF4) — `mostrarRelatorio`.** Cabeçalho (`RELATORIO DO PROJETO (CPM)`,
tarefas, dependências, critério de ordem), tabela `Tarefa ES EF LS LF Folga Critica Duracao
Descricao` (as sete primeiras colunas como no enunciado; larguras crescem com os valores),
duração total, nº de críticas e não críticas e a seção `CAMINHOS CRITICOS` no formato da
Fase 6 (D64), com aviso prévio se ≥ 100.000 caminhos ou overflow. Confere listados = contados
(`RELATORIO_ERRO_CAMINHOS`), `fflush` e `ferror`. A tabela preliminar da Fase 5
(`mostrarTabelaCPM`) continua na biblioteca, usada só nos testes (D44 superada).

**Gantt em texto (RF5, D71–D74) — `mostrarGanttTexto`.** Escala proporcional (D72):
W = T colunas se T ≤ 80 (**exata**, 1 coluna = 1 unidade), senão W = 80 (**aproximada**, avisada).
Coluna c = floor(t·W/T) por `escalarTempoRelatorio`, exata para qualquer T ≤ INT_MAX·V
(Horner sobre os bits do multiplicador, `unsigned long long`, sem `double`, sem overflow).
Barra de floor(ES) a teto(EF)−1, no mínimo 1 coluna: `#` crítica (D73), `=` não crítica;
folga total `.` até teto(LF); duração zero (D74) `*` na coluna de ES — se algum marco tem
ES = T, uma coluna extra representa o instante final. Eixo com rótulos exatos a cada 10
(exata) ou 20 colunas (aproximada). Ids cortados em 20 caracteres com `...` (sem partir
sequências UTF-8); sufixo `CRITICA` ou `folga N`. A legenda explica que folgas de tarefas do
mesmo caminho não se somam.

**HTML/SVG (RF5, D71, D75) — `gerarRelatorioHTML`, `gravarRelatorioHTML`.** Um único arquivo,
gerado em C, sem JavaScript, CDN nem recursos externos; CSS embutido. Conteúdo: título,
cartões (tarefas, dependências, duração, críticas, não críticas), tabela RF4 (críticas
destacadas), legenda, Gantt em SVG, notas, contagem e lista de **todos** os caminhos críticos
(`<ol>`, enumeração da Fase 6) e a marca final "Fim do relatório.".
- **Escala (D72):** x(t) = 180 + floor(t·1000/T) px (mesma função exata); T = 0 → tudo em x = 180.
  Linha i: y = 36 + 24i; barras de 14 px. Barra vermelha `#d92d20` (crítica) / azul `#2f6fb2`;
  folga total em cinza tracejado de x(EF) a x(LF); duração zero = losango em x(ES). Barras
  < 2 px são desenhadas com 2 px e **contadas** ("representação aproximada: N barra(s)"); os
  valores exatos ficam na tabela e no `<title>` (dica) de cada tarefa. Eixo com passo redondo
  (1, 2 ou 5 × 10^k, ≤ 11 marcas) e sempre o valor exato de T.
- **Projetos grandes:** blocos `<svg>` de 500 tarefas, todos com a mesma escala e eixo;
  nenhuma tarefa é omitida (100.000 tarefas → 200 blocos, ~39–47 MB).
- **Codificação:** o documento é sempre UTF-8 válido (`<meta charset="utf-8">`). Se todos os
  ids e descrições forem UTF-8 válido, são copiados; senão o documento inteiro é tratado como
  Latin-1/Windows-1252 e cada byte ≥ 0x80 vira referência numérica (`&#xE7;`; 0x80–0x9F pela
  tabela do Windows-1252; indefinidos → U+FFFD), com aviso no relatório. Escape de
  `& < > " '`; controles (C0, DEL, C1) → U+FFFD; tabulação/quebras → espaço.
- **Gravação segura:** escreve em `<destino>.tmp`, confere cada escrita, `fflush`, `ferror` e
  `fclose`, e só então substitui o destino numa única operação (`rename` em POSIX; no Windows,
  `MoveFileExA(..., MOVEFILE_REPLACE_EXISTING)` — S1, D118). Em qualquer falha o
  temporário é removido e um HTML anterior com o mesmo nome fica intacto — nunca sobra um
  documento parcial com aparência de final. Destino ou temporário iguais ao arquivo de
  **entrada** são recusados antes de abrir qualquer coisa, comparando a **identidade** do
  arquivo (Windows: volume + índice do arquivo; POSIX: `st_dev`/`st_ino`): pega caminhos
  relativos/absolutos, maiúsculas, `.`/`..`, barra invertida e links físicos.
- **Temporário preexistente (Fase 9B, A1, D114):** o `<destino>.tmp` é criado com abertura
  **exclusiva** (`fopen(..., "wbx")`, C11). Se já existir — de outro programa ou de uma execução
  interrompida — a gravação é recusada com `RELATORIO_ERRO_TEMPORARIO_EXISTE` (app: código 6 e
  mensagem com o nome do arquivo) sem abrir, truncar nem remover nada: o temporário, um relatório
  anterior e a entrada ficam intactos. Só o temporário criado pela própria chamada é removido.
  Consequência aceita: um `.tmp` deixado por uma execução interrompida precisa ser removido à mão.
- **Substituição no Windows (Fase 9B, S1, D116 confirmado, D118 corrigido):** antes, como o
  `rename` do Windows não substitui, o destino era removido e o `rename` repetido; se a 2ª
  tentativa falhasse (ex.: outro processo segurando o temporário), o relatório anterior era
  perdido. Agora a substituição é uma única chamada `MoveFileExA(temporario, destino,
  MOVEFILE_REPLACE_EXISTING)`: se falhar, o destino não é tocado, o temporário próprio é removido
  (se estiver em uso e não puder ser removido, ele permanece e o app avisa com o nome e pede a
  remoção manual) e o erro é informado (código 6). Evidência e testes em
  `Testes/Resultados/Fase9/encerramento_9B.md` §3.

**Complexidade do relatório e do HTML (análise do código; revisão da Fase 7).** Notação:
V tarefas, E dependências, S = Σ (|id| + |descrição|) em bytes, P caminhos críticos,
Lᵢ comprimento do caminho i, B = bytes escritos. A contagem (O(V+E), Fase 6) e a ordenação
por ES (O(V log V)) são feitas **antes**, uma única vez, e não entram abaixo.

| Parte do `gerarRelatorioHTML` | Tempo |
|---|---|
| decisão UTF-8 × Latin-1 (`projetoLatin1HTML`: valida todos os ids e descrições) | O(V + S) |
| cabeçalho, CSS, cartões, legenda, notas | O(1) |
| tabela (V linhas; id e descrição escapados uma vez) | O(V + S) |
| SVG: V tarefas (`<title>` com id + descrição, rótulo ≤ 22 caracteres) + eixo de ≤ 12 marcas por bloco de 500 | O(V + S) |
| lista de caminhos — **enumeração da Fase 6** (`enumerarCaminhosCriticos`): validação das entradas O(V+E) + DFS. Cada vértice é revisitado uma vez por **prefixo** que o alcança, e a cada visita sua lista de sucessores é percorrida **inteira** (inclusive arestas não críticas, rejeitadas por `arestaCritica`) | O(V + E) + Σ sobre os nós da árvore da DFS de (1 + grau de saída) ≤ O(V + E + Σᵢ (Lᵢ + Σ graus de saída do caminho i)) |
| escrita dos caminhos (`escreverCaminhoHTML`: id escapado + `&rarr;` por vértice) | O(Σᵢ Σ_{v ∈ caminho i} (1 + \|id(v)\|)) = O(Σᵢ Lᵢ · ℓ), ℓ = maior id |

Total: **O(V + E + S + Σᵢ(Lᵢ + Σ graus do caminho i) + Σᵢ Lᵢ·ℓ)**. O volume de saída é
B = Θ(V + S + Σᵢ Lᵢ·ℓ), com fator constante de expansão por byte de texto: escape (`&quot;`
até 6 bytes por caractere) e Latin-1 (`&#xHH;`, 6 bytes por byte ≥ 0x80). P pode ser
exponencial em V (k ramificações binárias → 2^k caminhos de 2k+1 tarefas), então o HTML
**não** é polinomial em V no pior caso; ele é proporcional ao tamanho da saída mais o
trabalho da DFS, como a enumeração da Fase 6 (§4.8). Em `gravarRelatorioHTML`: + O(|destino|)
e operações de arquivo O(1) (abrir, fechar, `rename`, identificação do arquivo). O relatório em
texto (`mostrarRelatorio`) tem a mesma estrutura: tabela O(V + S) + enumeração + escrita dos
caminhos O(Σᵢ Lᵢ·ℓ). Memória auxiliar: O(V) da enumeração (`quadros[V]`, `caminho[V]`);
nenhum caminho guardado.

**`ProjetoApp` (D78).** Opções mutuamente exclusivas; desconhecida, repetida ou incompleta →
uso e saída 2.

| Chamada | Saída |
|---|---|
| `ProjetoApp arq` | carregamento, ordem topológica, relatório RF4 e todos os caminhos críticos |
| `ProjetoApp arq --gantt` | o mesmo + Gantt em texto |
| `ProjetoApp arq --html saida.html` | console: totais e "Relatorio HTML gerado: …"; tabela, Gantt SVG e caminhos no arquivo |
| `ProjetoApp arq --resumo` | **inalterado** (sem heap, sem enumeração, sem Gantt) |

Códigos: 0 ok; 1 arquivo; 2 uso, ou `--html` sobre o próprio arquivo de entrada (conferido
antes de carregar); 3 memória; 4 ciclo (nenhum relatório nem HTML); 5 interno; **6** erro de
saída (texto incompleto, HTML não gerado/diretório inexistente, ou `fflush(stdout)` final).
Ordem das etapas: Kahn → CPM → contagem → ordenação por ES → saída (a contagem vem antes de
qualquer texto do relatório, para o aviso prévio).

**Estudo de caso realista (D77) — `Testes/Entradas/projeto_rastreamento.txt`.** Plataforma de
rastreamento veicular (software + integração com rastreadores GPS): 18 tarefas, 24
dependências, durações em dias **estimadas para fins acadêmicos** (não são medições). Modela as
três frentes típicas desse projeto — backend/servidor TCP do protocolo do rastreador,
aplicativo e infraestrutura — que convergem na integração, testes e implantação. Foi escolhido
porque: (a) tem mais de um ramo paralelo com folgas diferentes (1 a 6 dias); (b) a ordem
topológica do Kahn (`A B C D E F G J H I L K M O N P Q R`) é **diferente** da ordem por ES
(`… I K L …`: K tem ES 13 e L tem ES 14), exercitando a ordenação do RF4; (c) tem um único
caminho crítico longo (10 tarefas), fácil de conferir à mão.

Valores calculados **à mão** (ida e volta) e conferidos com a saída do programa e no
`testeRelatorio` (T = 34; críticas: A B E H L M N P Q R; caminho
A→B→E→H→L→M→N→P→Q→R):

| Tarefa | Dur | ES | EF | LS | LF | Folga | | Tarefa | Dur | ES | EF | LS | LF | Folga |
|---|---:|---:|---:|---:|---:|---:|---|---|---:|---:|---:|---:|---:|---:|
| A | 3 | 0 | 3 | 0 | 3 | 0 | | J | 6 | 7 | 13 | 12 | 18 | 5 |
| B | 2 | 3 | 5 | 3 | 5 | 0 | | K | 3 | 13 | 16 | 19 | 22 | 6 |
| C | 2 | 3 | 5 | 9 | 11 | 6 | | L | 4 | 14 | 18 | 14 | 18 | 0 |
| D | 4 | 3 | 7 | 8 | 12 | 5 | | M | 4 | 18 | 22 | 18 | 22 | 0 |
| E | 3 | 5 | 8 | 5 | 8 | 0 | | N | 3 | 22 | 25 | 22 | 25 | 0 |
| F | 2 | 5 | 7 | 6 | 8 | 1 | | O | 3 | 18 | 21 | 22 | 25 | 4 |
| G | 3 | 5 | 8 | 11 | 14 | 6 | | P | 4 | 25 | 29 | 25 | 29 | 0 |
| H | 6 | 8 | 14 | 8 | 14 | 0 | | Q | 3 | 29 | 32 | 29 | 32 | 0 |
| I | 5 | 8 | 13 | 14 | 19 | 6 | | R | 2 | 32 | 34 | 32 | 34 | 0 |

**Limitações da Fase 7.**
- O estudo de caso `projeto_rastreamento.txt` (18 tarefas, 24 dependências) é **preservado
  sem alterações**: será usado na Fase 8 (simulação de atrasos) e na Fase 9 (validação final).
- Gantt em texto com T > 80: escala aproximada (uma coluna cobre várias unidades; barras
  curtas ocupam 1 coluna). No SVG, barras < 2 px são alargadas e contadas. Valores exatos
  sempre na tabela.
- HTML de 100.000 tarefas: ~39–47 MB; abre nos navegadores, mas lentamente (não medido).
- A identificação do mesmo arquivo pode falhar em unidades de rede sem índice de arquivo.
- Erros de escrita testados com `FILE` sem escrita, diretório inexistente e stdout somente
  leitura; disco cheio e pipe fechado **não** testados.
- Tempo de abertura/renderização do HTML não medido; renderização inspecionada visualmente em
  Chrome *headless* (capturas de tela) para o exemplo, o projeto realista, UTF-8 e Latin-1.

### 4.10 Simulação de atrasos (Fase 8, RF6) — D81–D96

**Escopo (RF6 do PDF):** escolher **uma** tarefa existente e um atraso inteiro `k ≥ 0`,
aumentar temporariamente a duração dela, recalcular o CPM, comparar prazo, caminhos críticos e
tarefas críticas, mostrar o resultado e **restaurar** o planejamento. Não há atrasos
acumulativos, várias tarefas por operação, histórico, menu, edição do arquivo nem Gantt
comparativo. Isso **supera D7** (Fase 1: "atrasos acumulativos com opção de restaurar") e o
"menu" previsto no PLANEJAMENTO: a simulação é sempre de uma tarefa e sempre restaurada
(D82–D88), pela linha de comando.

**Módulo:** `Simulacao/` (D81), separado do `CPM/` e do `Relatorio/`. Usa só operações já
aprovadas: `calcularCPM`, `validarEntradasCaminhosCPM`, `arestaCritica`,
`inicio/fimCaminhoCritico`, `verticeCritico`, `contarCaminhosCriticos`,
`mostrarCaminhosCriticos`, `escreverContagemCaminhos` (CPM) e `buscarVerticeTarefa`,
`converterDuracao` (Projeto). Nenhum arquivo de `Bibliotecas/`, `Projeto/`, `CPM/` ou
`Relatorio/` foi alterado (MD5, §8 D84).

**Estruturas** (`Simulacao/Operacoes/0_structs.h`):

```c
struct comparacaoCriticas{ int antes, depois, mantidas, tornaram, deixaram, temposAlterados; };
struct resultadoSimulacao{
    pVertice vertice;                         /* tarefa simulada (do grafo; não é dono) */
    int duracaoAnterior, atraso, duracaoSimulada;
    long long prazoAnterior, prazoSimulado, aumentoPrazo;
    int caminhosMudaram;                      /* 1 = conjuntos diferentes, 0 = iguais */
    ComparacaoCriticas criticas;
    ContagemCaminhos caminhosAntes, caminhosDepois;   /* DP da Fase 6, com overflow */
    ResultadoCPM cpmSimulado;                 /* vetor próprio; o CPM original não é tocado */
};
```

Dono: o resultado é declarado por quem chama; só `cpmSimulado.tempos` é alocado e é liberado
por `liberarResultadoSimulacao` (aceita `NULL` e repetição). Nenhuma lista de caminhos é
guardada (D90). Os índices de `cpmSimulado` valem só para o projeto da simulação (D46).

**Semântica do atraso:** base = `duracao` **atual** (nunca `duracaoOriginal`, D82);
`duracaoSimulada = duracao + k`. Propriedade verificada nos testes:
`aumento do prazo = max(0, k − folga total da tarefa)`.

**Validação (D94)**, antes de alterar qualquer coisa (`validarSimulacao`, nesta ordem):
ponteiros → `validarEntradasCaminhosCPM` (ordenação completa e coerente; CPM do tamanho certo e
compatível com as durações atuais — projeto cíclico nunca tem ordenação completa) → tarefa
existe (hash) → `k ≥ 0` → `k > INT_MAX − duracao` recusado **sem calcular a soma**. O texto do
atraso é convertido por `converterAtrasoSimulacao` (reaproveita `converterDuracao`; sem
`atoi`): recusa vazio, `3abc`, decimal, sinal sozinho, negativo e `> INT_MAX`.

**Estratégia de aplicação e restauração (D82, D88):**

```c
tarefa->duracao = sim->duracaoSimulada;               /* 4) aplica              */
codigo = calcularCenarioSimulado(projeto, ordenacao, sim);  /* 5) calcularCPM + contagem */
tarefa->duracao = sim->duracaoAnterior;               /* 6) restaura, SEMPRE    */
```

A restauração é a instrução seguinte à única chamada feita com a duração simulada e não
depende do retorno: sucesso, falta de memória no CPM ou na contagem e erro interno passam por
ela. Antes do passo 4 nada foi alterado (validação e contagem "antes" só leem); depois do 6
nada mais é alterado (comparações só leem vetores e o grafo). O mesmo padrão aparece em
`mostrarSimulacao`, que reativa a duração simulada **só** durante a listagem dos caminhos
"depois" e restaura logo em seguida. A pré-condição de `mostrarSimulacao` é a duração anterior
ativa; se não estiver, devolve `SIMULACAO_ERRO_PARAMETRO` sem escrever nada. A linha final
"Planejamento anterior preservado..." só é escrita depois de conferir a restauração.

**Compatibilidade CPM × duração ativa (contrato da Fase 6, D63):** `validarEntradasCaminhosCPM`
recusa um `ResultadoCPM` cujo `EF − ES` difere da duração atual. Por isso cada operação da Fase
6 é chamada com a duração **correspondente** ao CPM que recebe: CPM original ↔ duração
anterior; `cpmSimulado` ↔ duração simulada. Nenhuma validação foi enfraquecida nem duplicada
fora do CPM.

**Recálculo (D85, D86, D87):** a mesma `ResultadoOrdenacao` do Kahn original é reaproveitada
(o grafo não muda, só um peso); `calcularCPM` grava num vetor novo; o CPM original continua
válido e coexiste com o simulado. O Kahn **não** é executado de novo.

**Comparação exata dos caminhos (D89, D90) — `compararCaminhosCriticos`:**
percorre `listaVertices` e, para cada vértice, compara entre antes e depois `verticeCritico`,
`inicioCaminhoCritico`, `fimCaminhoCritico` e, para cada sucessor, `arestaCritica`. Retorna 1
na primeira diferença (saída antecipada), 0 se nada difere. O(V + E), memória O(1), sem
enumeração, sem guardar caminhos, sem hash probabilístico e sem grafo crítico auxiliar.

*Prova.* Seja um cenário com tempos do CPM, `I` = conjunto dos vértices início (sem
predecessores, folga 0, ES 0), `F` = fins (sem sucessores, folga 0, EF = T), `A` = arestas
críticas (`folga(u) = folga(v) = 0` e `EF(u) = ES(v)`). Pela Fase 6, um caminho crítico é
exatamente uma sequência `v1 … vm` com `v1 ∈ I`, `vm ∈ F` e `(vi, vi+1) ∈ A`.
(⇐) Se `I`, `F` e `A` são iguais nos dois cenários, o conjunto de sequências que satisfazem
essa definição é o mesmo: os conjuntos de caminhos são iguais.
(⇒) Suponha os conjuntos de caminhos iguais. Todo vértice crítico e toda aresta crítica estão
em algum caminho crítico completo: para a frente, um vértice crítico `u` que não é fim tem
`LF(u) = EF(u)` e `LF(u) = min LS(s)` dos sucessores; o sucessor que atinge o mínimo tem
`LS(s) = EF(u) ≤ ES(s) ≤ LS(s)`, logo folga 0 e `ES(s) = EF(u)`: aresta crítica; para trás,
um vértice crítico `u` que não é início tem `ES(u) = max EF(p)`; o predecessor que atinge o
máximo tem `EF(p) = ES(u) = LS(u) ≥ LF(p) ≥ EF(p)`, logo é crítico e a aresta é crítica. Como
o grafo é finito e acíclico, estender nos dois sentidos termina num início e num fim. Assim
`A` = arestas que aparecem em algum caminho, `I` = primeiros vértices, `F` = últimos — todos
determinados pelo conjunto de caminhos; caminhos iguais ⇒ `I`, `F`, `A` iguais. ∎

Casos de contorno cobertos pela definição e testados: durações zero (início/fim não são
inferidos só por ES = 0/EF = T — exige o grau, D49), tarefa isolada (é início **e** fim; seu
"caminho" tem um vértice), componentes desconectados (cada componente contribui com seus
caminhos de duração T), duração total 0. Consequência: comparar início/fim é **redundante**
dado o conjunto de vértices críticos e as arestas (um vértice crítico sem predecessores é
sempre início, etc.); a comparação é mantida por ser O(1) e documentar a prova — o mutante que
a remove (M7) é **equivalente** e passou em todos os testes, como previsto.

Comparar só as **contagens** não basta (mesma quantidade, caminhos diferentes: mutante M2, 174
falhas); comparar só as **tarefas críticas** também não (mesmas tarefas, outra aresta: M6, 10
falhas).

**Tarefas críticas (D91) — `compararTarefasCriticas`:** O(V) sobre os índices; conta antes,
depois, mantidas, tornaram-se, deixaram de ser e tarefas com algum tempo alterado. Os ids que
mudaram são lidos do projeto só na apresentação, na ordem topológica, sem listas auxiliares.

**Complexidade (análise do código):**

| Etapa | Tempo | Memória extra |
|---|---|---|
| conversão/validação do atraso | O(comprimento do texto) | O(1) |
| `validarSimulacao` | O(V + E) (inclui `validarOrdenacaoCPM`) + O(1) esperado (hash) | O(V), liberada |
| contagem antes | O(V + E) | O(V), liberada |
| aplicar / restaurar | O(1) | — |
| `calcularCPM` simulado | O(V + E) (sua própria validação O(V+E) + ida + volta + folgas) | O(V) do resultado |
| contagem depois | O(V + E) | O(V), liberada |
| `compararCaminhosCriticos` | O(V + E) no pior caso; para na 1ª diferença | O(1) |
| `compararTarefasCriticas` | O(V) | O(1) |
| `simularAtraso` (total) | **O(V + E)**, independente do número de caminhos P (mesmo 2^64) | O(V) |
| apresentação `--resumo` | O(V) (ids das mudanças) + texto | O(1) |
| apresentação completa | O(V) + duas enumerações da Fase 6 (dependem de P e do comprimento L, **não** O(V+E)) + texto | O(V) por enumeração |

Cada simulação faz **4** validações O(V + E) da ordenação (validação, contagem antes,
`calcularCPM`, contagem depois). É redundância consciente: cada operação reaproveitada confere
as próprias pré-condições (D42, D63) e não foi enfraquecida; o custo está medido em §7.7.

**Alocações:** `simularAtraso` = 7 (validação 1; contagem antes 2; `calcularCPM` 2; contagem
depois 2), das quais 4 com a duração simulada ativa; apresentação completa = 6 (3 por
`mostrarCaminhosCriticos`); resumo = 0. Falha forçada em cada uma: código correto, duração
restaurada, nada vivo.

**Códigos** (`TAD_Simulacao.h`): `SIMULACAO_SUCESSO` 1; erros `_MEMORIA` −1, `_PARAMETRO` −2,
`_TAREFA_INEXISTENTE` −3, `_ATRASO_INVALIDO` −4, `_ATRASO_NEGATIVO` −5, `_ATRASO_EXCEDIDO` −6
(texto > INT_MAX), `_DURACAO_EXCEDIDA` −7 (duração + atraso > INT_MAX), `_ORDENACAO_INCOMPLETA`
−8, `_ORDENACAO_INVALIDA` −9, `_CPM_INCOMPATIVEL` −10, `_CALCULO` −11 (defensivo), `_ESCRITA`
−12, `_CAMINHOS` −13 (listados ≠ contados, defensivo). `compararCaminhosCriticos` devolve 1/0
ou `_PARAMETRO`.

**Linha de comando (D92, D93):**

```text
ProjetoApp <arquivo> --atraso <ID> <k> [--resumo]
```

Ordem fixa (posições 2–5); `--atraso` não combina com `--html` nem `--gantt` (→ 2). Fluxo:
carregar → Kahn (ciclo → 4, sem simular) → CPM original → simulação → apresentação; o
relatório RF4 e a listagem da Fase 6 **não** são impressos nesse modo. Modo completo: dados da
tarefa, impacto no prazo, tabela "TEMPOS ALTERADOS" (ES/EF/folga `antes -> depois`, só tarefas
alteradas), caminhos antes e depois (aviso prévio se ≥ 100.000 ou overflow), mudanças nas
tarefas críticas com ids. `--resumo`: só contagens (sem enumeração) e o tempo da simulação.
Saídas: 0 ok; 2 argumentos inválidos, tarefa inexistente ou duração resultante > INT_MAX; 3
memória; 4 ciclo; 5 erro interno; 6 erro de escrita (inclusive detectado só no `fflush`). Os
modos anteriores (`arq`, `--resumo`, `--gantt`, `--html`) não mudaram (saídas comparadas
pelos testes).

**Limitações (Fase 8):**
- Erro de **escrita** durante a listagem "depois" (duração simulada ativa): **testado** na
  revisão (`testeSimulacao`, seção "erro de escrita SO na listagem 'depois'"; exemplo D +3,
  rastreamento F +1, escada 2^12). Técnica, só no teste: um observador de alocações (macro
  `malloc` local ao `testeSimulacao.c`, sem mudar bibliotecas, módulos nem o
  `ContadorMemoria`) detecta a 1ª alocação feita com a duração simulada ativa (a 1ª de
  `mostrarCaminhosCriticos` no cenário simulado) e troca, com `dup2`, o descritor do `FILE`
  de saída por um descritor somente leitura. Resultado: `SIMULACAO_ERRO_ESCRITA`, duração
  restaurada, nada restante, arquivo só com a parte "antes", resultado reutilizável.
  Mutantes: sem restaurar após a listagem "depois" → 10 falhas na seção; ignorar o erro da
  listagem "depois" → ainda `ERRO_ESCRITA` pela conferência final (`fflush`/`ferror`),
  detectado por 2 falhas em outra seção. Limite: emula `EBADF` (descritor sem escrita);
  **não** reproduz disco cheio (`ENOSPC`) nem pipe fechado (`EPIPE`).
- Disco cheio e pipe fechado continuam **não** testados (como nas Fases 6–7); pendência
  registrada para a Fase 9.
- Um `ResultadoCPM` de outro projeto idêntico continua pré-condição não conferível (D63).
  O pareamento CPM × duração ativa é conferido nos testes: CPM original com a duração
  simulada ativa (e o simulado com a anterior) → `CPM_ERRO_RESULTADO_INCOMPATIVEL` na
  contagem e na enumeração, nada enumerado.
- Mutante M7 (sem comparar início/fim) é equivalente — ver prova acima. A comparação de
  vértices críticos, inícios, fins e arestas críticas é **mantida integralmente** (decisão da
  revisão da Fase 8: não remover para otimizar).
- As 4 validações O(V + E) por simulação são redundantes entre si e **mantidas** (revisão da
  Fase 8: sem novas otimizações); só a primeira (`validarSimulacao`, ~15–20% de
  `simularAtraso` em 100k) foi medida isoladamente — as outras três estão dentro de
  "recalc" e "contagem" (§7.7).

## 5. Interfaces das operações novas ou alteradas

```c
/* Cap3 — inclusões passam a retornar 1 (incluiu) ou 0 (falha); antes void */
int      incluirInfo        (pDLista, void *);
int      incluirInfoInicio  (pDLista, void *);
int      incluirInfoMeio    (pDLista, void *, int);     /* protótipo antes: incluirInfoNoMeio */
int      incluirInfoOrdenada(pDLista, void *, FuncaoComparacao);
void*    excluirInfoPos     (pDLista, int);             /* só ganhou protótipo no TAD */
void     destruirLista      (pDLista);                  /* agora iterativa */
void     destruirListaNormal(pDLista);                  /* nome corrigido */
void     destruirListaInfo  (pDLista, FuncaoLiberacao); /* corrigida; aceita fl NULL */
pDLista  duplicarLista      (pDLista, FuncaoAlocacao);  /* assinatura original; NULL em falha */
pDLista  duplicarListaInfo  (pDLista, FuncaoAlocacao, FuncaoLiberacao); /* NOVA: desfaz tudo em falha */

/* Cap4 */
int      empilharInfo  (pDPilha, void *);   /* 1/0; antes void */
int      enfileirarInfo(pDFila,  void *);   /* 1/0; antes void */
void     destruirPilha (pDPilha);           /* NOVA: nós + descritores, não as infos */
void     destruirFila  (pDFila);            /* NOVA */

/* Hash (NOVA) */
pDTabelaHash criarTabelaHash        (int tamanhoInicial, FuncaoHash, FuncaoComparacao);
int          incluirInfoHash        (pDTabelaHash, void *);  /* HASH_SUCESSO | HASH_JA_EXISTE | HASH_ERRO_MEMORIA */
void*        buscarInfoHash         (pDTabelaHash, void *);  /* info armazenada ou NULL */
void*        excluirInfoHash        (pDTabelaHash, void *);  /* info removida ou NULL; não libera */
int          redimensionarTabelaHash(pDTabelaHash, int);     /* 1 ok, 0 sem memória (tabela intacta) */
void         destruirTabelaHash     (pDTabelaHash);          /* não libera as infos */
void         destruirTabelaHashInfo (pDTabelaHash, FuncaoLiberacao);
unsigned long hashString            (const char *);

/* Cap6 */
#define GRAFO_SUCESSO          1
#define GRAFO_JA_EXISTE        0
#define GRAFO_NAO_ENCONTRADO  -1
#define GRAFO_ERRO_MEMORIA    -2
pDGrafo  criarGrafo       ();                                        /* NULL se faltar memória */
pDGrafo  criarGrafoComHash(int tamanhoInicial, FuncaoHash, FuncaoComparacao);   /* NOVA */
int      incluirVertice   (pDGrafo, void *id, FuncaoComparacao);     /* antes void; não imprime mais */
int      incluirAresta    (pDGrafo, void *idOrig, void *idDest, FuncaoComparacao); /* antes void */
pVertice buscarVertice    (pDGrafo, void *id, FuncaoComparacao);     /* usa o hash se existir */
void     destruirGrafo    (pDGrafo, FuncaoLiberacao liberaId);       /* NOVA; liberaId pode ser NULL */
void     destruirVertice  (pVertice);                                /* NOVA (interna) */

/* Cap6 — operações herdadas corrigidas (N3, N4) */
int      existeCaminho    (pDGrafo, void*, void*, FuncaoComparacao); /* 1, 0 ou GRAFO_ERRO_MEMORIA; sem vazamentos */
pDLista  getCaminho       (pDGrafo, void*, void*, FuncaoComparacao, FuncaoAlocacao);
         /* sempre termina (controle de visitados, N5) e devolve caminho simples;
            sem vazamentos; resultado: TODOS os elementos são cópias feitas por fa
            (fa == NULL: referências); NULL = sem caminho, vértice inexistente ou falta de memória */
pDLista  buscarVerticesIncidentes(pDGrafo, pVertice, FuncaoComparacao);
         /* via listaPredecessores; mesma ordem do original (ordem de inclusão dos vértices);
            aceita vértice temporário só com id; NULL se faltar memória */
```

**Compatibilidade (N1):** as funções que passaram de `void` para `int` continuam
aceitando chamadas que ignoram o retorno. Nenhuma delas era usada como ponteiro
para função no material copiado; o teste `testeAssinaturas.c` atribui cada operação
alterada a um ponteiro do tipo declarado (no GCC 14, incompatibilidade é erro de
compilação — confirmado com um caso negativo à parte).

```c
/* Projeto (NOVO, Fase 3) */
pDProjeto criarProjeto       (void);                         /* NULL sem memória */
int       incluirTarefa      (pDProjeto, const char *id, const char *descricao, int duracao);
          /* PROJETO_SUCESSO | PROJETO_ERRO_ID_DUPLICADO | PROJETO_ERRO_MEMORIA; copia os textos */
int       incluirDependencia (pDProjeto, const char *idAnterior, const char *idPosterior);
          /* aresta idAnterior -> idPosterior: PROJETO_SUCESSO | PROJETO_AVISO_DEPENDENCIA_REPETIDA |
             PROJETO_ERRO_TAREFA_INEXISTENTE | PROJETO_ERRO_MEMORIA */
pDProjeto lerProjeto         (const char *caminho, pResultadoLeitura, FILE *avisos);
          /* NULL em erro (resultado com código, linha e mensagem); resultado e avisos podem ser NULL */
pTarefa   buscarTarefa       (pDProjeto, const char *id);    /* O(1) esperado; NULL se não existe */
pVertice  buscarVerticeTarefa(pDProjeto, const char *id);
int       quantidadeTarefas      (pDProjeto);                /* O(1) */
int       quantidadeDependencias (pDProjeto);                /* O(1) */
void      mostrarProjeto     (pDProjeto, FILE *);            /* listagem preliminar, O(V+E) */
void      destruirProjeto    (pDProjeto);                    /* aceita NULL */
```

```c
/* Cap6 — Fase 4 (NOVAS; ver §4.6). Nenhuma imprime; nenhuma altera o grafo. */
int   ordenacaoTopologica      (pDGrafo, pResultadoOrdenacao);
      /* GRAFO_SUCESSO | GRAFO_CICLO | GRAFO_ERRO_MEMORIA | GRAFO_ERRO_PARAMETRO | GRAFO_ERRO_ESTRUTURA */
int   identificarCiclo         (pDGrafo, pResultadoOrdenacao);
      /* GRAFO_CICLO | GRAFO_ERRO_MEMORIA | GRAFO_ERRO_PARAMETRO | GRAFO_ERRO_ESTRUTURA */
void  liberarResultadoOrdenacao(pResultadoOrdenacao);        /* só os vetores; aceita NULL */
void  iniciarResultadoOrdenacao(pResultadoOrdenacao, int);   /* interna: resultado vazio */

/* Projeto — Fase 4 (NOVA) */
void  mostrarSequenciaTarefas(pVertice *vertices, int quantidade, int limite, FILE *);
      /* "A -> B -> C"; limite > 0 abrevia: (limite-1) primeiros, "...", último */
```

```c
/* CPM — Fase 5 (NOVO, fora da biblioteca; ver §4.7). Nenhuma altera projeto, grafo ou ordenação. */
int   calcularCPM        (pDProjeto, const ResultadoOrdenacao *, pResultadoCPM);
      /* CPM_SUCESSO | CPM_ERRO_PARAMETRO | _ORDENACAO_INCOMPLETA | _ORDENACAO_INVALIDA |
         _DURACAO_INVALIDA | _OVERFLOW | _MEMORIA; em erro: resultado vazio */
int   validarOrdenacaoCPM(pDProjeto, const ResultadoOrdenacao *);   /* etapa; O(V+E) */
int   calcularIdaCPM     (const ResultadoOrdenacao *, pResultadoCPM); /* etapa; ordenação já validada */
void  calcularVoltaCPM   (const ResultadoOrdenacao *, pResultadoCPM); /* etapa */
void  calcularFolgasCPM  (pResultadoCPM);                             /* etapa */
void  iniciarResultadoCPM(pResultadoCPM);                             /* interna: resultado vazio */
const TemposTarefa* buscarTemposVertice(const ResultadoCPM *, pVertice);            /* NULL se inválido */
const TemposTarefa* buscarTemposTarefa (pDProjeto, const ResultadoCPM *, const char *id);
int   verticeCritico     (const ResultadoCPM *, pVertice);           /* 1 | 0 | CPM_ERRO_PARAMETRO */
int   tarefaCritica      (pDProjeto, const ResultadoCPM *, const char *id);
int   contarTarefasCriticas(const ResultadoCPM *);                    /* O(V) */
void  liberarResultadoCPM(pResultadoCPM);                             /* só o vetor; aceita NULL e repetição */
int   mostrarTabelaCPM   (pDProjeto, const ResultadoCPM *, FILE *);  /* preliminar */
```

```c
/* CPM — Fase 6 (NOVO; ver §4.8). Nenhuma altera projeto, grafo, durações, ordenação ou CPM. */
#define CPM_ERRO_RESULTADO_INCOMPATIVEL -7   /* cpm vazio/outro tamanho/desatualizado/incoerente */
#define CPM_ERRO_PROCESSAMENTO          -8   /* a função de processamento devolveu erro */
#define CPM_ENUMERACAO_INTERROMPIDA      2   /* parada voluntária: NÃO é sucesso */
#define CPM_CAMINHO_CONTINUAR 1 / CPM_CAMINHO_INTERROMPER 0 / CPM_CAMINHO_ERRO -1   /* retornos da função */
int  arestaCritica           (const ResultadoCPM *, pVertice origem, pVertice destino); /* PRE: aresta existe; 1|0|ERRO_PARAMETRO; O(1) */
int  inicioCaminhoCritico    (const ResultadoCPM *, pVertice);   /* O(1) */
int  fimCaminhoCritico       (const ResultadoCPM *, pVertice);   /* O(1) */
int  validarEntradasCaminhosCPM(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *); /* O(V+E) */
void iniciarContagemCaminhos (pContagemCaminhos);
void somarContagemCaminhos   (pContagemCaminhos, const ContagemCaminhos *);   /* saturada */
void incrementarContagemCaminhos(pContagemCaminhos);
int  contarCaminhosCriticos  (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *, pContagemCaminhos);
     /* CPM_SUCESSO | erros da validação | CPM_ERRO_MEMORIA; em erro a contagem fica {0, 0} */
int  enumerarCaminhosCriticos(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                              ProcessarCaminho, void *contexto, pContagemCaminhos processados);
     /* CPM_SUCESSO | CPM_ENUMERACAO_INTERROMPIDA | CPM_ERRO_PROCESSAMENTO | CPM_ERRO_MEMORIA (antes
        do 1º caminho) | CPM_ERRO_RESULTADO_INCOMPATIVEL | erros da validação; processados pode ser NULL */
int  imprimirCaminhoCritico  (pVertice const *, int, void *);   /* uma ProcessarCaminho */
int  mostrarCaminhosCriticos (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *, FILE *, pContagemCaminhos);
int  escreverContagemCaminhos(FILE *, const ContagemCaminhos *); /* exato ou "mais de ULLONG_MAX (...)" */

/* Heap (NOVA, Fase 7) — Bibliotecas/Heap/TAD_Heap.h */
#define HEAP_SUCESSO 1 / HEAP_ERRO_PARAMETRO -1
pDHeap criarHeap     (FuncaoComparacao);                 /* NULL se faltar memória ou fc NULL; O(1) */
int    construirHeap (pDHeap, void **elementos, int n);  /* build-heap sobre o vetor do chamador; O(n) */
void   peneirarAbaixo(pDHeap, int indice);               /* sift-down; O(log n) */
void*  extrairMinimo (pDHeap);                           /* NULL se vazio; O(log n) */
int    heapVazio     (pDHeap);                           /* 1 vazio (ou NULL) / 0 */
void   destruirHeap  (pDHeap);                           /* só o descritor; aceita NULL */

/* Relatorio (NOVO, Fase 7) — Relatorio/TAD_Relatorio.h */
#define RELATORIO_SUCESSO 1 / _ERRO_MEMORIA -1 / _ERRO_PARAMETRO -2 / _ERRO_ESCRITA -3 /
        _ERRO_ENTRADAS -4 / _ERRO_MESMO_ARQUIVO -5 / _ERRO_ABERTURA -6 / _ERRO_CAMINHOS -7 /
        _ERRO_TEMPORARIO_EXISTE -8 (Fase 9B, A1: "<destino>.tmp" já existe, nada alterado)
int  ordenarTarefasES      (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *, pOrdemRelatorio);
void liberarOrdemRelatorio (pOrdemRelatorio);            /* só o vetor; aceita NULL e repetição */
int  compararItensRelatorio(void *, void *);             /* ES, depois posição topológica */
int  prepararItensRelatorio(const ResultadoOrdenacao *, const ResultadoCPM *, pItemOrdenacaoRelatorio);
int  mostrarTabelaRelatorio(pDProjeto, const ResultadoCPM *, const OrdemRelatorio *, FILE *);
int  mostrarRelatorio      (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *, const OrdemRelatorio *,
                            const ContagemCaminhos *, FILE *, pContagemCaminhos listados);
int  escalarTempoRelatorio (long long t, long long total, int largura, int arredondarCima);
int  mostrarGanttTexto     (pDProjeto, const ResultadoCPM *, const OrdemRelatorio *, FILE *);
int  gerarRelatorioHTML    (FILE *, pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                            const OrdemRelatorio *, const ContagemCaminhos *, const char *titulo, pContagemCaminhos);
int  gravarRelatorioHTML   (const char *destino, const char *entrada, pDProjeto, const ResultadoOrdenacao *,
                            const ResultadoCPM *, const OrdemRelatorio *, const ContagemCaminhos *, pContagemCaminhos);
int  mesmoArquivoRelatorio (const char *, const char *); /* identidade do arquivo, não texto do caminho */
int  textoUTF8Valido       (const char *);

/* Simulacao (NOVO, Fase 8) — Simulacao/TAD_Simulacao.h; códigos em §4.10 */
void iniciarResultadoSimulacao (pResultadoSimulacao);
int  converterAtrasoSimulacao  (const char *texto, int *atraso);
int  validarSimulacao          (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                                const char *id, int atraso, pVertice *vertice);
int  simularAtraso             (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *cpmOriginal,
                                const char *id, int atraso, pResultadoSimulacao);   /* restaura sempre */
int  compararCaminhosCriticos  (pDProjeto, const ResultadoCPM *antes, const ResultadoCPM *depois); /* 1/0/erro */
int  compararTarefasCriticas   (const ResultadoCPM *antes, const ResultadoCPM *depois, pComparacaoCriticas);
int  mostrarSimulacao          (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *cpmOriginal,
                                const ResultadoSimulacao *, int listarCaminhos, FILE *);
void liberarResultadoSimulacao (pResultadoSimulacao);  /* só cpmSimulado; aceita NULL e repetição */
int  codigoSimulacaoCPM        (int codigoCPM);
```

`Grafo.h` passou a incluir `../Cap4/Fila.h` (a fila do professor, usada pelo Kahn).

Convenção mantida: a `FuncaoComparacao` (e a `FuncaoHash`) do grafo recebem
**vértices** (`pVertice`) e devem olhar só para `vertice->id`, como no `GrafoApp.c`.
A mesma `fc` deve ser passada a `criarGrafoComHash` e às demais operações.

Em qualquer retorno de erro, a estrutura fica exatamente como estava (verificado
injetando falha em cada alocação possível).

## 6. Propriedade dos ponteiros e ciclo de vida

| Estrutura | É dona de | Só referencia | Quem libera |
|---|---|---|---|
| `DLista` | nós | `info` | `destruirLista` (nós) / `destruirListaInfo` (nós + infos); o descritor é liberado por quem o criou |
| `DPilha`, `DFila` | lista interna | infos | `destruirPilha` / `destruirFila` |
| `DTabelaHash` | vetor, baldes, nós | infos | `destruirTabelaHash` / `destruirTabelaHashInfo` |
| `DGrafo.listaVertices` | **vértices** | — | `destruirGrafo` (cada vértice liberado uma única vez) |
| `DGrafo.tabelaVertices` | sua estrutura | vértices | `destruirGrafo` |
| `DGrafo.tabelaArestas` | estrutura + structs `Aresta` | vértices | `destruirGrafo` |
| `vertice` | suas duas listas | sucessores/predecessores | `destruirVertice` |
| `vertice->id` | — | — | quem usa o grafo, ou `destruirGrafo(g, liberaId)` |
| `DProjeto` | grafo | — | `destruirProjeto` |
| `Tarefa` (= `vertice->id` no projeto) | `id`, `descricao` | — | `destruirProjeto` → `destruirGrafo(g, liberarTarefa)` |
| lista temporária da leitura | itens pendentes | tarefas | a própria `lerProjeto`, sempre antes de retornar |
| `ResultadoOrdenacao` (struct) | vetores `ordem` e `ciclo` | vértices do grafo | struct: quem a declarou; vetores: `liberarResultadoOrdenacao` (antes de destruir o grafo) |
| fila e vetores auxiliares do Kahn / do ciclo | nós da fila, vetores | vértices | a própria operação, em todos os retornos |
| `ResultadoCPM` (struct) | vetor `tempos` | — (só números; nenhum ponteiro para tarefas ou vértices) | struct: quem a declarou; vetor: `liberarResultadoCPM` (pode ser antes ou depois da ordenação e do projeto) |
| vetor `posicao` da validação do CPM | o vetor | — | `validarOrdenacaoCPM`, em todos os retornos |
| `ContagemCaminhos` (struct) | — (só números) | — | quem a declarou; nada alocado |
| `parcial[V]` da contagem | o vetor | — | `contarCaminhosCriticos`, em todos os retornos |
| `quadros[V]`, `caminho[V]` da enumeração | os vetores | vértices e nós do grafo | `enumerarCaminhosCriticos`, em todos os retornos (inclusive interrupção e erro da função) |
| vetor entregue à `ProcessarCaminho` | — | vértices do grafo | do enumerador; vale só durante a chamada (copie para guardar) |
| contexto da `ProcessarCaminho` | — | — | quem chama a enumeração |
| `DHeap` (descritor) | — | vetor de elementos e elementos (do chamador; trabalha **sobre** o vetor, sem cópia) | `destruirHeap` (só o descritor) |
| registros, vetor de ponteiros e heap de `ordenarTarefasES` | os três | vértices do grafo | a própria operação, em todos os retornos |
| `OrdemRelatorio` (struct) | vetor `vertices` | vértices do grafo | struct: quem a declarou; vetor: `liberarOrdemRelatorio` (antes de destruir o projeto) |
| nome do temporário `<destino>.tmp` e o `FILE` do HTML | ambos | — | `gravarRelatorioHTML`, em todos os retornos (o arquivo temporário **criado pela chamada** é removido em erro; um `.tmp` preexistente nunca é aberto nem removido — 9B, A1) |
| `ResultadoSimulacao` (struct) | `cpmSimulado.tempos` | vértice da tarefa simulada | struct: quem a declarou; vetor: `liberarResultadoSimulacao` (independente do CPM original) |
| `tarefa->duracao` durante a simulação | — | — | alterada só entre "aplica" e "restaura" em `simularAtraso`/`mostrarSimulacao`; sempre restaurada antes de retornar |

Em `incluirTarefa`, a tarefa só passa a pertencer ao grafo se `incluirVertice` tiver
sucesso; caso contrário, é liberada ali mesmo.

Um vértice aparece em `listaVertices`, na `tabelaVertices` e nas listas de outros
vértices, mas só `listaVertices` é dona; as demais são destruídas sem liberar o vértice.
Isso foi verificado com o verificador de memória (nenhuma liberação dupla).

Estruturas parcialmente criadas: `criarGrafo`, `criarGrafoComHash`, `criarTabelaHash`,
`criarPilha`, `criarFila`, `criarLista*` desfazem o que alocaram e retornam `NULL`;
`destruirGrafo` e `destruirVertice` aceitam campos `NULL`.

## 7. Desempenho medido (Fase 2)

GCC 14.2.0, `-O2`, E ≈ 3V arestas aleatórias, menor de 3 repetições
(`Testes/Resultados/fase2_desempenho.txt`):

| modo | V | E | vértices (s) | arestas (s) | destruir (s) |
|---|---:|---:|---:|---:|---:|
| hash | 1.000 | 2.977 | 0,0009 | 0,0025 | 0,0011 |
| hash | 10.000 | 29.971 | 0,0051 | 0,0316 | 0,0120 |
| hash | 50.000 | 149.963 | 0,0262 | 0,3122 | 0,1070 |
| hash | 100.000 | 299.963 | 0,0582 | 0,8706 | 0,2756 |
| sem hash | 1.000 | 2.977 | 0,0068 | 0,0298 | 0,0010 |
| sem hash | 10.000 | 29.971 | 0,6175 | 2,9429 | 0,0066 |

**Complexidade teórica (análise do código):** com a tabela hash, cada inclusão de
vértice e de aresta faz um número constante de buscas em baldes, de alocações e de
inserções em lista. Sob a hipótese de boa dispersão (custo **esperado** O(1) por
operação de hash; pior caso O(n)) e com o redimensionamento amortizado, construir o
grafo custa O(V + E) esperado, e destruí-lo, O(V + E). Isso é uma afirmação sobre o
**número de operações**, não sobre o tempo de relógio.

**Desempenho empírico (medições):**
- Com hash, de 10k para 100k (10×): vértices 11×, arestas 28×, destruição 23×.
  Sem hash, de 1k para 10k (10×): vértices 91×, arestas 99×, compatível com o
  comportamento quadrático esperado da busca sequencial.
- Portanto o **tempo por aresta não foi constante** na faixa medida: subiu de ~0,8 µs
  (1k) para ~2,9 µs (100k). Num diagnóstico à parte (`-O2`, mesma carga), o tempo por
  aresta ficou em ~5,6 µs tanto com 400.000 quanto com 800.000 vértices, ou seja, parou
  de crescer nesse intervalo.
- Fatores verificados que **não** explicam o aumento: a dispersão do hash é estável
  (maior balde entre 3 e 6, média ~1,2 a 1,6 por balde ocupado) e o custo do `malloc`
  medido isoladamente é ~100 ns por bloco, sem crescer com o número de blocos vivos.
- **Hipótese não comprovada:** efeitos da hierarquia de memória (o volume de dados
  passa de dezenas de KB para dezenas de MB, e o acesso aos vértices é aleatório). Ela é
  coerente com as medições — inclusive com as buscas de vértice, que executam o mesmo
  número de comparações e ainda assim ficam mais lentas —, mas **não foi medida
  diretamente** (não houve uso de contadores de hardware, p. ex. de falhas de cache).
  Outras causas não foram descartadas (comportamento do alocador com heap grande,
  frequência da CPU, outros processos).
- Os tempos variam ~±30% entre execuções (ruído do sistema).
- Conclusão possível com o que foi medido: o número de operações é linear por
  construção; o tempo empírico cresce mais que linearmente até ~100k e se mostrou
  aproximadamente linear entre 400k e 800k. Uma confirmação mais rigorosa exigiria
  mais pontos, repetições e medições de cache — deixada para a Fase 9, se necessário.

## 7.1 Verificação de memória — limitações

Não há Valgrind, Dr. Memory nem AddressSanitizer/UBSan nesta máquina (MinGW sem
`libasan`/`libubsan`; Docker inativo). Os testes usam o verificador próprio
`Testes/Apoio/ContadorMemoria.h`, que redireciona `malloc`/`free` das bibliotecas.
Ele está presente em **11 dos 12 programas de teste**; o `testeAssinaturas` só confere
assinaturas de funções em tempo de compilação e não o usa (registro corrigido na 9B: a 9A
dizia "nos 12 programas").

O que ele detecta: vazamentos (blocos vivos), `free` de ponteiro desconhecido ou já
liberado (sem executá-lo) e o comportamento sob falha de alocação (injeção da N-ésima
falha).

O que ele **não** detecta:
- leitura ou escrita em memória já liberada (*use-after-free*);
- estouro de vetor ou de bloco (*buffer overflow*), leitura de memória não inicializada;
- alocações feitas fora das bibliotecas incluídas depois dele (ex.: dentro da libc,
  `calloc`/`realloc`/`strdup`, que não são redirecionados);
- erros em código compilado sem o verificador (o programa principal das próximas fases
  só será verificado pelos seus testes).

**N6 — validação complementar NÃO realizada, dispensada do escopo de entrega (Fase 9B,
D117).** Estava prevista a execução da suíte em Linux com **Valgrind**
(`valgrind --leak-check=full --error-exitcode=1`) e/ou **AddressSanitizer + UBSan**
(`-fsanitize=address,undefined -fno-omit-frame-pointer`). O PDF do professor não exige
Linux, portabilidade nem ferramentas externas de análise de memória, e o revisor retirou
esses itens do planejamento obrigatório. A verificação **não foi executada** e o problema
técnico **não está resolvido**: as limitações acima continuam válidas (use-after-free,
estouro de bloco e memória não inicializada foram avaliados só por inspeção na auditoria
9A). A portabilidade para outros sistemas também não foi validada (só Windows/MinGW-UCRT).

## 7.2 Desempenho do carregamento (Fase 3, preliminar)

`mingw32-make desempenho-leitura`: `GeradorProjeto` (semente fixa, 3 dependências
por tarefa, linhas embaralhadas) + `desempenhoLeitura` (GCC 14.2.0, `-O2`, menor de 5
repetições, sem impressão; `Testes/Resultados/fase3_desempenho.txt`):

| V | E | 1ª passada (s) | 2ª passada (s) | total (s) | destruir (s) | µs por (V+E) |
|---:|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,0021 | 0,0014 | 0,0035 | 0,0006 | 0,88 |
| 10.000 | 29.994 | 0,0213 | 0,0283 | 0,0502 | 0,0101 | 1,26 |
| 50.000 | 149.994 | 0,1421 | 0,2712 | 0,4182 | 0,0859 | 2,09 |
| 100.000 | 299.994 | 0,3538 | 0,8174 | 1,1920 | 0,2418 | 2,98 |

Tabela medida após a correção do byte nulo (leitura de linha com `getc`). Antes dela
(`fgets`), a 1ª passada com 100k levava 0,2341 s; agora 0,3538 s (+0,12 s), e o total
ficou equivalente (1,1968 s → 1,1920 s; a 2ª passada variou dentro do ruído). A causa
provável é a chamada de `getc` por byte, mas não foi medida isoladamente. Nenhuma
otimização foi feita (orientação da revisão).

**Teórico:** O(tamanho do arquivo + V + E) esperado (cada linha e cada dependência
fazem um número constante de operações de hash, alocações e inserções em lista);
nenhum laço aninhado sobre tarefas ou dependências.

**Empírico:** de 10k para 100k (10×), o total cresceu 24× (27× antes da troca
para `getc`) — bem abaixo das 100× de um comportamento quadrático, mas acima de linear.
A 2ª passada responde por ~70–80% do tempo e seu custo por aresta (~2,7–3,2 µs a 100k) coincide com o de `incluirAresta`
medido isoladamente na Fase 2 (0,87 s para 300k arestas, §7): o crescimento vem da
biblioteca de grafo, já caracterizado ali, e **não** de algo novo na leitura. A mesma
hipótese não comprovada da §7 (hierarquia de memória) se aplica; nada aqui a confirma.
Execuções isoladas do `ProjetoApp --resumo` variam ~±20% (ex.: 0,97 s e 1,05 s).

## 7.3 Desempenho da ordenação topológica (Fase 4)

`mingw32-make desempenho-ordenacao` (`Ferramentas/desempenhoOrdenacao.c`, GCC 14.2.0,
`-O2`, **mediana de 5 repetições**, nenhuma impressão nos trechos medidos; projetos do
`GeradorProjeto`, E ≈ 3V; saída completa em `Testes/Resultados/fase4_desempenho.txt`).

**A) DAG gerado** — carregamento, Kahn e liberação medidos separadamente:

| V | E | carregar (s) | Kahn (s) | liberar (s) | Kahn µs/(V+E) |
|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,0069 | 0,0002 | < 0,000001 | 0,05 |
| 10.000 | 29.994 | 0,0834 | 0,0061 | < 0,000001 | 0,15 |
| 50.000 | 149.994 | 0,7994 | 0,0635 | 0,000001 | 0,32 |
| 100.000 | 299.994 | 1,8989 | 0,1464 | 0,000011 | 0,37 |

**Com ciclo** — "total" = `ordenacaoTopologica` (Kahn + ciclo); "ciclo" =
`identificarCiclo` isolado sobre o mesmo resultado parcial; "Kahn*" = total − ciclo
(**estimativa**: o Kahn não é medido isolado quando há ciclo, porque a operação chama
`identificarCiclo` — D28):

| cenário | V | E | total (s) | ciclo (s) | Kahn* (s) | ordenados | \|ciclo\| |
|---|---:|---:|---:|---:|---:|---:|---:|
| B1: DAG + aresta última→T1 (tudo bloqueado) | 100.000 | 299.995 | 0,0154 | 0,000037 | 0,0154 | 0 | 10 |
| B2: DAG + aresta última→predecessor (bloqueio no fim) | 10.000 | 29.995 | 0,0059 | 0,000119 | 0,0058 | 9.998 | 2 |
| B2 | 100.000 | 299.995 | 0,1643 | 0,003140 | 0,1612 | 99.996 | 2 |
| C: anel (todos no ciclo, E = V) | 10.000 | 10.000 | 0,0013 | 0,0006 | 0,0007 | 0 | 10.000 |
| C | 50.000 | 50.000 | 0,0123 | 0,0080 | 0,0043 | 0 | 50.000 |
| C | 100.000 | 100.000 | 0,0285 | 0,0175 | 0,0110 | 0 | 100.000 |

Liberação do resultado: ≤ 0,0003 s em todos os casos (dois `free`).

**Teórico (§4.6):** O(V + E) para o Kahn e para a identificação do ciclo; memória O(V).
É uma afirmação sobre o número de operações, não sobre o tempo de relógio.

**Empírico:**
- O Kahn é pequeno diante do carregamento: com 100k tarefas, ~0,15 s contra ~1,9 s
  (~8%). Com 100.000 vértices, todos os cenários terminaram e nenhum usa recursão.
- De 10k para 100k vértices, V + E cresceu 10× (39.994 → 399.994). O **tempo total**
  do Kahn no DAG cresceu ~24× (0,0061 → 0,1464 s); o **tempo por elemento**
  (µs por V+E) cresceu ~2,4× (0,15 → 0,37 µs). Numa rodada anterior, com o mesmo
  código: total ~17× (0,0097 → 0,1679 s), por elemento ~1,7× (0,24 → 0,42 µs).
  No anel (V + E também 10×): total ~22× (por elemento ~2,2×) e ciclo isolado ~29×
  (por elemento ~2,9×; o tempo de 10k, 0,0006 s, tem só 1 algarismo significativo).
- Ou seja, o tempo por elemento **não foi constante** na faixa medida, embora tenha
  crescido bem menos que o tamanho: o comportamento empírico ficou acima de linear,
  enquanto o número de operações é linear por construção (análise teórica acima, que
  continua válida). Mesmo padrão já observado na construção do grafo
  (Fase 2, §7) e no carregamento (§7.2). A hipótese de hierarquia de memória (vértices
  e `grausRestantes[indice]` acessados em ordem dispersa) continua **não comprovada**:
  não houve medição de cache.
- B1 mostra o custo mínimo O(V) da ordenação (copiar os graus percorrendo
  `listaVertices`) quando nada é processado; B2 mostra que a identificação de um ciclo
  curto custa o piso O(V) da marcação (~3 ms para 100k), e não O(V + E).
- **Variação entre rodadas e entre dias:** neste dia a máquina estava mais lenta que
  na Fase 3 — a própria ferramenta da Fase 3 (`desempenhoLeitura`, código de
  carregamento inalterado) mediu 1,71 s para 100k (era 1,19 s), com a CPU em 21% de uso
  por outros processos e ~820 MB de RAM livre. Por isso o "carregar" acima não deve ser
  comparado com a §7.2. Entre duas rodadas seguidas, as medianas do Kahn variaram até
  ~35% (ex.: 50k: 0,0760 e 0,0635 s).

## 7.4 Desempenho do CPM (Fase 5)

`mingw32-make desempenho-cpm` (`Ferramentas/desempenhoCPM.c`, GCC 14.2.0, `-O2`, **mediana
de 5 repetições**, sem impressão nos trechos medidos; projetos do `GeradorProjeto`, E ≈ 3V;
saída completa, com duas rodadas seguidas, em `Testes/Resultados/fase5_desempenho.txt`).
Carregamento, Kahn e CPM medidos **separadamente** (D40).

**A) etapas do programa** (1ª rodada):

| V | E | carregar (s) | Kahn (s) | CPM completo (s) | liberar (s) | CPM µs/(V+E) |
|---:|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,0052 | 0,0002 | 0,0002 | < 0,000001 | 0,04 |
| 10.000 | 29.994 | 0,1109 | 0,0076 | 0,0126 | 0,000174 | 0,32 |
| 50.000 | 149.994 | 0,9372 | 0,0753 | 0,1036 | 0,000323 | 0,52 |
| 100.000 | 299.994 | 2,1424 | 0,1635 | 0,2215 | 0,000689 | 0,55 |

**B) etapas do CPM chamadas uma a uma** (mesma rodada; o resultado é comparado com o do
`calcularCPM` e é idêntico):

| V | validar (s) | ida (s) | volta (s) | folgas (s) | ida µs/(V+E) | volta µs/(V+E) |
|---:|---:|---:|---:|---:|---:|---:|
| 1.000 | 0,0001 | 0,0000 | 0,0001 | 0,000001 | 0,011 | 0,014 |
| 10.000 | 0,0032 | 0,0016 | 0,0032 | 0,000036 | 0,040 | 0,081 |
| 50.000 | 0,0419 | 0,0249 | 0,0384 | 0,000232 | 0,125 | 0,192 |
| 100.000 | 0,0830 | 0,0454 | 0,0787 | 0,000582 | 0,114 | 0,197 |

**Teórico (§4.7):** O(V + E) para validação, ida e volta; O(V) para as folgas; memória O(V).
É uma afirmação sobre o número de operações, não sobre o tempo de relógio.

**Empírico:**
- Com 100.000 tarefas o CPM completo levou ~0,20–0,22 s, ~10% do carregamento (~2,0–2,1 s)
  e ~1,3× o Kahn. A soma das etapas isoladas (0,083 + 0,045 + 0,079 + 0,0006 ≈ 0,21 s)
  coincide com o CPM completo. A validação responde por ~40% do tempo; ida ~20%; volta ~35%.
- De 10k para 100k (V + E 10×): **tempo total** do CPM cresceu ~18× na 1ª rodada
  (0,0126 → 0,2215 s) e ~28× na 2ª (0,0073 → 0,2021 s); o **tempo por elemento** cresceu
  ~1,8× (0,32 → 0,55 µs) e ~2,8× (0,18 → 0,51 µs). De 50k para 100k (V + E 2×): total
  ~2,1× e ~2,3×; por elemento ~1,07× e ~1,15×.
- Portanto o tempo por elemento **não foi constante** entre 1k e 50k, e praticamente se
  estabilizou entre 50k e 100k — o mesmo padrão do Kahn (§7.3), da construção do grafo (§7)
  e do carregamento (§7.2). O número de operações é linear por construção (análise acima).
  A hipótese de hierarquia de memória (tempos acessados por `indice` em ordem dispersa,
  listas encadeadas espalhadas no heap) continua **não comprovada**: não houve medição de
  cache. Também não foi investigado por que a volta mede mais que a ida.
- A 1.000 tarefas os tempos ficam no limite de resolução do relógio (4 casas decimais na
  tabela); µs/(V+E) foi calculado com o valor sem arredondamento.
- Variação: entre as duas rodadas seguidas, a mediana do CPM variou até ~40% em 10k
  (0,0126 e 0,0073 s) e ~9% em 100k (0,2215 e 0,2021 s). Liberar o resultado é um único
  `free` (≤ 0,0007 s).
- Nenhuma otimização foi feita nas bibliotecas anteriores.

## 7.5 Desempenho dos caminhos críticos (Fase 6)

`mingw32-make desempenho-caminhos` (`Ferramentas/desempenhoCaminhosCriticos.c`, GCC 14.2.0,
`-O2`, **mediana de 5 repetições**, duas rodadas seguidas em
`Testes/Resultados/fase6_desempenho.txt`). Nos trechos medidos não há impressão: a enumeração
usa uma função que só conta (D60). As estruturas auxiliares são liberadas dentro das próprias
operações (incluído nos tempos). Contagem e enumeração **incluem** a validação das entradas
(O(V+E)), medida também à parte.

**A) projetos gerados (E ≈ 3V)** — rodada 1 (rodada 2 entre parênteses quando diverge):

| V | E | validar (s) | contagem (s) | enumerar (s) | caminhos | maior | contagem µs/(V+E) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1.000 | 2.994 | 0,000028 | 0,000041 | 0,000042 | 1 | 33 | 0,010 |
| 10.000 | 29.994 | 0,0016 | 0,0016 (0,0019) | 0,0020 (0,0026) | 4 | 45 | 0,039 (0,049) |
| 50.000 | 149.994 | 0,0377 (0,0271) | 0,0337 (0,0248) | 0,0372 (0,0267) | 1 | 62 | 0,169 (0,124) |
| 100.000 | 299.994 | 0,0746 (0,0691) | 0,0739 (0,0744) | 0,0747 (0,0728) | 1 | 56 | 0,185 (0,186) |

- Os projetos gerados têm poucos caminhos críticos (1 a 4): a enumeração custa praticamente o
  mesmo que a contagem.
- Contagem ≈ validação: a DP propriamente dita fica **abaixo do ruído** entre as medições
  (a diferença contagem − validação varia de sinal entre as rodadas). O custo dominante é a
  validação da ordenação reaproveitada da Fase 5 (mantida completa, D42).
- De 10k para 100k (V + E 10×): **tempo total** da contagem ~47× (rodada 1) e ~38× (rodada 2);
  **tempo por elemento** ~4,7× e ~3,8×. De 50k para 100k (2×): total ~2,2× e ~3,0×; por
  elemento ~1,1× e ~1,5×. É o mesmo padrão já medido para a validação, o Kahn e o CPM (§7.3,
  §7.4): o número de operações é linear por construção (§4.8), o tempo por elemento não foi
  constante na faixa medida. A hipótese de hierarquia de memória continua **não comprovada**
  (sem medição de cache).

**B) escadas** (k ramificações binárias: 2^k caminhos de 2k+1 tarefas; V = 3k+1, E = 4k) —
rodada 1:

| k | caminhos | contagem (s) | enumerar (s) | µs/caminho | ns/vértice entregue | Pilha Cap4 (s) | Pilha/vetor | alocações da Pilha | saída (bytes) | enumerar+escrever (s) |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 10 | 1.024 | 0,000011 | 0,000046 | 0,045 | 2,1 | 0,00080 | 17× | 12.278 | 140.205 | 0,0061 |
| 12 | 4.096 | 0,000016 | 0,000154 | 0,038 | 1,5 | 0,0052 | 34× | 49.142 | 678.829 | 0,0243 |
| 14 | 16.384 | 0,000016 | 0,000945 | 0,058 | 2,0 | 0,0189 | 20× | 196.598 | 3.183.774 | 0,0798 |
| 16 | 65.536 | 0,000016 | 0,0039 | 0,060 | 1,8 | 0,0596 | 15× | 786.422 | 14.603.422 | 0,3972 |
| 18 | 262.144 | 0,000006 | 0,0107 | 0,041 | 1,1 | 0,4718 | 44× | 3.145.718 | — | — |
| 20 | 1.048.576 | 0,000009 | 0,0653 | 0,062 | 1,5 | 0,9923 | 15× | 12.582.902 | — | — |

- **Contagem**: constante (~10 µs) — depende de V + E (≤ 81), não do número de caminhos.
- **Enumeração**: de 2¹⁰ para 2²⁰ caminhos (1.024×; vértices entregues ~2.000×), o tempo total
  cresceu ~1.400× (rodada 2: ~1.200×); o tempo **por caminho** ficou entre 0,04 e 0,06 µs e o
  tempo **por vértice entregue** entre 1,1 e 2,1 ns, sem tendência clara. Ou seja: o custo
  acompanha o tamanho da saída, como prevê a análise (§4.8), e não V + E.
- **Volume de saída** (k = 16): 14,6 MB de texto; enumerar+escrever num arquivo levou ~0,38–0,40 s,
  ~100× a enumeração sozinha (~0,004 s). A impressão domina o modo padrão; por isso o `--resumo`
  só conta. No app, a escada 2¹⁷ (131.072 caminhos, ~20 MB) foi listada em ~0,65 s.
- **Pilha do Cap4 × vetor** (D51/D65): mesma DFS, 15–44× mais lenta, ~12 alocações por caminho
  (contra 3 alocações no total). As medições são da mesma execução, mas a razão varia bastante
  entre as linhas e rodadas; a causa provável (um `malloc`/`free` por empilhar/desempilhar,
  medidos na Fase 2 em ~100 ns cada) é coerente com a ordem de grandeza, mas não foi
  decomposta.

**C) cadeia de 100.000 tarefas** (1 caminho de 100.000 vértices): contagem 0,015–0,020 s;
enumeração 0,026–0,031 s (ambas incluem a validação O(V+E)); sem recursão.

**D) contagens impraticáveis de enumerar** (só contagem): 2³⁰ = 1.073.741.824 (3–6 µs),
2⁶³ = 9.223.372.036.854.775.808 (8–15 µs), 2⁶⁴ → "mais de 18446744073709551615" (8–14 µs).

Liberação das estruturas auxiliares: dentro das operações (1 `free` por vetor), não medida à
parte. Nenhuma otimização foi feita nas bibliotecas anteriores.

## 7.6 Desempenho do relatório (Fase 7)

`mingw32-make desempenho-relatorio` (`Ferramentas/desempenhoRelatorio.c`, GCC 14.2.0, `-O2`,
**mediana de 5 repetições**, `Testes/Resultados/fase7_desempenho.txt`). Cada etapa medida
separadamente (D80). Preparar/construir/extrair são as etapas de `ordenarTarefasES`
reproduzidas uma a uma; "ordenar" é a operação completa (inclui alocações e liberações).
Texto, Gantt e HTML são **escritos em arquivos** de `build/` (escrita incluída; o texto inclui
a enumeração de todos os caminhos; o HTML inclui temporário, `fclose` e `rename`).

| entrada | V | E | preparar (s) | construir (s) | extrair (s) | ordenar (s) | ordenar µs/V | texto (s) | Gantt (s) | HTML (s) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| projeto_1000 | 1.000 | 2.994 | 0,00001 | 0,00001 | 0,00019 | 0,00023 | 0,23 | 0,0044 | 0,0087 | 0,0194 |
| projeto_10000 | 10.000 | 29.994 | 0,00009 | 0,00009 | 0,00197 | 0,00222 | 0,22 | 0,0180 | 0,0176 | 0,0943 |
| projeto_50000 | 50.000 | 149.994 | 0,00254 | 0,00084 | 0,02101 | 0,02431 | 0,49 | 0,1880 | 0,2036 | 0,8399 |
| projeto_100000 | 100.000 | 299.994 | 0,00525 | 0,00184 | 0,04804 | 0,05548 | 0,55 | 0,3826 | 0,3396 | 1,7643 |
| cadeia 100k | 100.000 | 99.999 | 0,00266 | 0,00100 | 0,03141 | 0,03449 | 0,34 | 0,2798 | 0,2132 | 1,1902 |
| cadeia 100k INT_MAX | 100.000 | 99.999 | 0,00257 | 0,00085 | 0,03116 | 0,03546 | 0,35 | 0,3333 | 0,2297 | 1,3050 |

Contexto (mesma execução, projeto_100000): carregar 1,98 s; Kahn 0,153 s; CPM 0,206 s;
contagem 0,095 s. Tamanhos (projeto_100000): texto 7,8 MB, Gantt 10,0 MB, HTML 41,6 MB
(cadeia INT_MAX: 13,4 MB / 9,8 MB / 46,5 MB).

- **Complexidade (análise do código):** preparar O(V); construir O(V); extrair O(V log V);
  Gantt O(V·W) com W ≤ 80+1 colunas; relatório em texto e HTML: ver a análise completa em
  §4.9 ("Complexidade do relatório e do HTML") — **não** são O(V) + P: dependem da
  enumeração da Fase 6 (revisitas e adjacências examinadas), do comprimento dos caminhos e
  do volume de texto escrito. Nos projetos medidos, P ≤ 4, então o custo observado é
  dominado pela parte O(V + E + S).
- **Comparações contadas** (execução à parte, não medida): construção 1,00–1,01·V (≤ 2V);
  extrações 1,51–1,70·V·log₂V (≤ 2·V·log₂V). Nos projetos, a ordem topológica já chega
  quase ordenada por ES, por isso a construção quase não troca; em vetores aleatórios o
  `testeHeap` mediu 1,87·n.
- **A ordenação é pequena diante do resto:** em 100k, `ordenarTarefasES` (0,055 s) custa ~1/3
  do Kahn, ~1/4 do CPM, e ~3% do HTML. A extração domina (~87% da ordenação), como previsto.
- **Total × por elemento:** de 10k para 100k (V 10×), o tempo total da ordenação cresceu ~25×
  e o tempo por tarefa ~2,5× (0,22 → 0,55 µs/V); a parte log V explica só ~1,25× (log₂ 10⁵ /
  log₂ 10⁴). O resto do aumento não foi explicado; como nas fases anteriores, a hipótese de
  hierarquia de memória **não** foi comprovada (sem medição de cache). Na cadeia de 100k
  (ES estritamente crescente) o tempo por tarefa foi 0,34–0,35 µs.
- **Saídas:** o HTML é a etapa mais cara (~12–19 µs por tarefa, 4,3–5,2 vezes o texto ou o Gantt),
  coerente com o volume (~400 bytes por tarefa). Durações INT_MAX não mudam o custo da
  ordenação nem do Gantt (escala com inteiros de 64 bits); só aumentam o texto (números
  maiores).
- Medidas de uma única máquina e de uma rodada de 5 repetições; para o benchmark final, ver
  a Fase 9.

## 7.7 Desempenho da simulação de atrasos (Fase 8)

`mingw32-make desempenho-simulacao` (`Ferramentas/desempenhoSimulacao.c`, GCC 14.2.0, `-O2`,
**mediana de 5 repetições**, `Testes/Resultados/fase8_desempenho.txt`). Etapas medidas
separadamente (D96): `validar` (`validarSimulacao`), `recalc` (`calcularCPM` com a duração
simulada), `compCam`, `compTar`, `contagem` (uma contagem DP), `simular` (`simularAtraso`
completa: validação + 2 contagens + recálculo + comparações), `apresR`/`apresC`
(`mostrarSimulacao` resumo/completa, escrevendo em arquivo; `apresC` inclui as **duas
enumerações** da Fase 6, a tabela de tempos e a escrita). Quatro cenários por projeto: tarefa
crítica +5; `k < folga`; `k = folga`; `k > folga`.

| entrada | V + E | simular (s) | µs/(V+E) | validar (s) | recalc (s) | compCam (s) | contagem (s) | apresR (s) | apresC (s) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| projeto_1000 | 3.994 | 0,00029–0,00037 | 0,07–0,09 | 0,00006–0,00032 | 0,00012–0,00021 | 0,00000–0,00007 | 0,00006–0,00010 | 0,0003–0,0004 | 0,0009–0,0029 |
| projeto_10000 | 39.994 | 0,017–0,029 | 0,42–0,73 | 0,0052–0,0058 | 0,0064–0,0097 | 0,0000–0,0049 | 0,0023–0,0047 | 0,0003–0,0004 | 0,012–0,029 |
| projeto_50000 | 199.994 | 0,20–0,25 | 1,00–1,23 | 0,036–0,039 | 0,078–0,091 | 0,0000–0,032 | 0,035–0,041 | 0,0002–0,0004 | 0,088–0,174 |
| projeto_100000 | 399.994 | 0,41–0,55 | 1,04–1,38 | 0,077–0,087 | 0,186–0,199 | 0,0000–0,073 | 0,079–0,096 | 0,0002–0,0003 | 0,20–0,39 |
| cadeia 100k | 199.999 | 0,067 | 0,33 | 0,011–0,012 | 0,014–0,017 | 0,007–0,009 | 0,015–0,018 | 0,0002–0,0003 | 0,11–0,25 |
| cadeia 100k INT_MAX−10, +10 | 199.999 | 0,072 | 0,36 | 0,014 | 0,017 | 0,009 | 0,018 | 0,0002 | 0,31 |
| escada 64 (2^64+ caminhos) | 384 | 0,000027–0,000031 | 0,06–0,07 | 0,00002 | 0,00001 | 0,00000–0,00001 | 0,00001 | 0,0002 | — |
| 2 escadas 64 (overflow) | 774 | 0,000051 | 0,06 | 0,00005 | 0,00002 | 0,000001 | 0,00002 | 0,0003 | — |

Contexto (projeto_100000, mesma execução): carregar 1,75 s; Kahn 0,150 s; CPM original 0,174 s.

- **Complexidade × medida:** `simularAtraso` é O(V + E) e não depende do número de caminhos:
  a escada de 64 ramificações (> `ULLONG_MAX` caminhos) simula em ~30 µs; a completa nem é
  executada para ≥ 2^20 caminhos (a enumeração seria exponencial — por isso `--resumo`).
- **Saída antecipada:** `compCam` ≈ 0 quando os caminhos mudam (diferença encontrada cedo);
  quando não mudam, percorre tudo (0,065–0,073 s em 100k ≈ um terço do recálculo).
- **Total × por elemento:** de 10k para 100k (V + E 10×), `simular` cresceu ~19× no total
  (mediana dos cenários) e ~1,9× por elemento (0,42–0,73 → 1,04–1,38 µs). A causa do aumento
  por elemento **não** foi medida (não se afirma efeito de cache). Na cadeia de 100k o custo
  por elemento é ~4× menor que no projeto gerado com o mesmo V.
- **Comparação com o CPM:** `recalc` ≈ CPM original (0,19 s × 0,17 s em 100k), como esperado
  (mesma operação). `simular` ≈ 2,5–3× `recalc` por causa das duas contagens e da validação
  extra (§4.10, redundância documentada).
- **Apresentação:** resumo ~0,3 ms independente de V (só texto; ids das mudanças em O(V)
  dentro dela); completa 0,2–0,4 s em 100k, dominada pelas enumerações e pelos bytes escritos
  (até 4,6 MB quando a tabela de tempos alterados lista ~100k tarefas).
- No app (`--atraso T50000 1000 --resumo`, 100k, `-O2`) a simulação inteira (linha "Tempo da
  simulação") fica abaixo de 1 s; o carregamento domina o tempo total.
- Medidas de uma única máquina, uma rodada de 5 repetições; benchmark final na Fase 9.

## 8. Decisões

| Id | Decisão | Situação |
|---|---|---|
| D1 | Tabela hash genérica em `Bibliotecas/Hash`, integrada ao grafo | **Implementada** |
| D2 | Header-only, uma unidade de tradução por executável | **Implementada** |
| D3 | `indice`, `grauEntrada`, `listaPredecessores` no vértice | **Implementada** |
| D4 | Limite de caminhos críticos exibidos | **Reprovada**: RF3 exige listar todos (Fase 6: sem limite, D57; `--resumo` só conta, D58; overflow tratado, D56) |
| D5 | Pilha com topo no início | **Implementada** |
| D6 | Durações inteiras ≥ 0; dependência repetida ignorada com aviso; inexistente = erro | **Implementada** (Fase 3) |
| D7 | Atrasos acumulativos, com opção de restaurar | **Superada na Fase 8** por D82–D88 (substituição **aprovada** na revisão; de acordo com o RF6 do PDF): uma tarefa por operação, aumento temporário e sempre restaurado; sem acúmulo nem menu |
| D8 | Correções mínimas marcadas `ADAPTADO` | **Implementada** |
| D9 | Gantt em SVG | Adiada na Fase 1; **substituída por D71** (substituição aprovada na revisão da Fase 7) (Fase 7: Gantt em texto **e** HTML/SVG) |
| N1 | Retorno `int` em vez de `void` nas inclusões e remoção das mensagens impressas pela biblioteca | **Aprovada e verificada** (`testeAssinaturas.c`) |
| N2 | Tabela de arestas para recusar repetidas | **Aprovada** (mantida) |
| N3 | Corrigir vazamentos de `existeCaminho`/`getCaminho` e falhas parciais de `duplicarLista` | **Implementada** |
| N4 | `buscarVerticesIncidentes` via `listaPredecessores`, mesma semântica e ordem | **Implementada** |
| N5 | `getCaminho` não terminava com ciclo alcançável a partir do destino e origem inalcançável (P18) | **Implementada**: controle de visitados reativado (padrão de `existeCaminho`) |
| N6 | Verificação complementar com Valgrind/ASan em Linux | **Não realizada — dispensada do escopo de entrega** (Fase 9B, D117, decisão do revisor: o PDF não exige). Não executada nem tecnicamente resolvida; limitações do verificador próprio mantidas (§7.1) |
| D10 | Tarefa como `vertice->id`; `DProjeto` só com o grafo; quantidades lidas do grafo; sem vetor paralelo de tarefas | **Aprovada e implementada** |
| D11 | 2ª passada sobre lista temporária das dependências (sem reler o arquivo) | **Aprovada e implementada** |
| D12 | Regras complementares: id sem espaço/vírgula/controle; ids diferenciam maiúsculas; `+7`, `007`, `-0` aceitos; item de dependência vazio é erro; BOM ignorado | **Aprovada e implementada**; complemento da revisão: byte nulo = `PROJETO_ERRO_ARQUIVO_INVALIDO` com a linha |
| D13 | Duração lida como `int` (≤ `INT_MAX`); ES, EF, LS, LF, folga e duração total em **`long long`** | **Aprovada** — implementar na Fase 5 (nada alterado agora) |
| D14 | `GeradorProjeto.c` antecipado da Fase 9 para o teste de 100.000 tarefas | **Aprovada e implementada** |
| D15 | Tempos das duas passadas medidos dentro de `lerProjeto` (`resultado.segundos*`) | **Aprovada e implementada**; só informativa: se o relógio falhar devolve 0 sem afetar a leitura; testado que o projeto lido é o mesmo com e sem resultado |
| D16 | Kahn usa a fila FIFO existente do professor (Cap4) | **Aprovada e implementada** (`Grafo.h` inclui `Fila.h`) |
| D17 | Kahn trabalha numa cópia dos graus de entrada | **Aprovada e implementada** (`grausRestantes[indice]`) |
| D18 | Ordenação guardada num vetor de ponteiros para vértices | **Aprovada e implementada** (`resultado->ordem`) |
| D19 | Ciclo identificado seguindo predecessores dos vértices não processados | **Aprovada e implementada** (`identificarCiclo`) |
| D20 | Sem recursão nas novas operações | **Aprovada e implementada** (anel e cadeias de 100.000 vértices em `-O0`) |
| D21 | Grafo preservado integralmente | **Aprovada e implementada**; verificado por assinatura de índices, graus, listas e nós |
| D22 | Resultados genéricos, sem impressão na biblioteca | **Aprovada e implementada**; texto em `mostrarSequenciaTarefas` (Projeto) |
| D23 | Ordenação e identificação do ciclo medidas separadamente | **Aprovada e implementada** (ver D28 sobre o Kahn com ciclo) |
| D24 | Desempate pela ordem de inserção/processamento da fila FIFO, sem ordenação alfabética | **Aprovada e implementada** |
| D25 | Resultado: struct declarada por quem chama (como `ResultadoLeitura`), com campo extra `quantidadeVertices`; ordem parcial **preservada** quando há ciclo; em erro, tudo `NULL`/0; operação `liberarResultadoOrdenacao` libera só os vetores e deixa o resultado vazio | **Aprovada e implementada** |
| D26 | Códigos novos `GRAFO_CICLO` (−3), `GRAFO_ERRO_PARAMETRO` (−4), `GRAFO_ERRO_ESTRUTURA` (−5); o Kahn confere os índices (0..V−1, únicos) na cópia dos graus, em O(V) | **Aprovada e implementada** |
| D27 | Numeração `15_`, `15_1_`, `15_2_` (em vez das sugeridas 17/18/19): o 15 já estava reservado no PLANEJAMENTO/CLAUDE.md e fica antes de `16_destruirGrafo`; subnúmeros como `1_1_criarGrafoComHash` | **Aprovada e implementada** |
| D28 | `ordenacaoTopologica` chama `identificarCiclo` automaticamente (resultado completo numa chamada); `identificarCiclo` também é pública e é medida isoladamente; o Kahn com ciclo é estimado (total − ciclo) | **Aprovada e implementada** |
| D29 | `ProjetoApp`: saída padrão no formato do enunciado da Fase 4 (sem a listagem de tarefas da Fase 3); linha extra "Tarefas que nao puderam ser ordenadas: X de V"; `--resumo` abrevia ordem e ciclo (9 primeiros, `...`, último); código de saída **4** = dependência circular; **5** = erro interno inesperado da ordenação | **Aprovada e implementada** |
| D30 | Conversão vértice → id da tarefa em `Projeto/Operacoes/8_mostrarSequenciaTarefas.h` (fora da biblioteca) | **Aprovada e implementada** |
| D31 | Módulo CPM independente da biblioteca de grafos (`CPM/`) | **Aprovada** (pedido da Fase 5) e **implementada**; biblioteca inalterada (MD5) |
| D32 | Resultados num vetor indexado por `vertice->indice` | **Aprovada e implementada** (`ResultadoCPM.tempos`) |
| D33 | `long long` em tempos, folgas e duração total (D13) | **Aprovada e implementada**; soma feita em `long long` |
| D34 | Reutilizar a ordenação topológica existente, sem executar Kahn de novo | **Aprovada e implementada** (a ordenação é só conferida, §4.7) |
| D35 | Não alterar tarefas, grafo nem a ordenação recebida | **Aprovada e implementada**; verificado por assinaturas antes/depois, inclusive em 100k |
| D36 | Crítica ⇔ `folga == 0`, sem campo redundante | **Aprovada e implementada** |
| D37 | Sem vértices artificiais de início e fim | **Aprovada e implementada**; finais partem da duração total global |
| D38 | Múltiplos resultados CPM independentes sobre o mesmo projeto | **Aprovada e implementada** (testado com duração alterada entre dois cálculos) |
| D39 | Sem recursão | **Aprovada e implementada** (cadeias de 100.000 em `-O0`) |
| D40 | CPM medido separadamente do carregamento e da ordenação | **Aprovada e implementada** (§7.4) |
| D41 | Códigos `CPM_*`: sucesso 1; erros −1 a −6, separando ordenação **incompleta** (parcial/ciclo/tamanho) de **inválida** (índice, pertencimento, dependência); `CPM_ERRO_DURACAO_INVALIDA` (duração atual < 0); `CPM_ERRO_OVERFLOW` mantido como verificação defensiva, inalcançável com os tipos atuais (prova em §4.7) | **Aprovada e implementada** |
| D42 | Validação em operação própria (`validarOrdenacaoCPM`), com vetor temporário `posicao[V]` (1 alocação extra) e conferência de pertencimento por identidade de ponteiro; custa ~40% do CPM | **Aprovada e implementada**; manter a validação completa, sem otimizações adicionais |
| D43 | Etapas públicas (`validarOrdenacaoCPM`, `calcularIdaCPM`, `calcularVoltaCPM`, `calcularFolgasCPM`) para testes e medição separada de ida e volta | **Aprovada e implementada**; pré-condições de cada etapa documentadas em `TAD_CPM.h`; o `ProjetoApp` usa só `calcularCPM` |
| D44 | Tabela preliminar em `CPM/Operacoes/4_mostrarTabelaCPM.h`, na ordem de declaração, larguras que crescem com os valores; `--resumo` mostra só totais e "Tempo do CPM" | **Aprovada temporariamente**; **substituída na Fase 7** (substituição aprovada na revisão): o app mostra o relatório RF4 ordenado por ES (§4.9); `mostrarTabelaCPM` permanece no `CPM/` (módulo aprovado, D79), usada só nos testes |
| D45 | Nenhum código de saída novo no `ProjetoApp`: falta de memória no CPM → 3; outro erro do CPM → 5 (interno, não deve ocorrer após um Kahn bem-sucedido) | **Aprovada e implementada** |
| D46 | `ResultadoCPM` não guarda ponteiro para o projeto; consultas por vértice conferem só o intervalo do índice (pertencimento é pré-condição documentada) | **Aprovada e implementada**; índices válidos só para o projeto do cálculo; tempos refletem as durações do momento do cálculo |
| D47 | Numeração `1_1_validar`, `1_2_ida`, `1_3_volta`, `1_4_folgas` (a validação entrou como 1ª etapa), `2_buscarTemposTarefa` com as 5 consultas, `3_liberar`, `4_mostrarTabelaCPM` | **Aprovada e implementada** |
| D48 | Correção pontual de `incluirTarefa`: duração < 0 devolve o código existente `PROJETO_ERRO_DURACAO_NEGATIVA` antes de qualquer alocação (o contrato já dizia isso, mas não era conferido) | **Aprovada e implementada** (revisão da Fase 5); testado: projeto inalterado, nada alocado |
| D49 | Aresta crítica pela folga zero das duas pontas **e** continuidade `EF(u) = ES(v)`; início/fim também pelo grau (sem predecessores/sucessores), não só por ES = 0 / EF = T | **Aprovada** (pedido da Fase 6) e **implementada** (`5_arestaCritica.h`) |
| D50 | Enumeração por DFS iterativa | **Aprovada e implementada** (`7_`) |
| D51 | Reutilizar a Pilha do professor se a interface for adequada | **Aprovada**; avaliada e **não adequada** — ver D65 |
| D52 | Contagem por programação dinâmica sobre a ordenação topológica recebida | **Aprovada e implementada** (`6_`), sem novo Kahn |
| D53 | Não construir um grafo crítico independente | **Aprovada e implementada**: arestas críticas filtradas nas próprias listas de sucessores |
| D54 | Não guardar todos os caminhos | **Aprovada e implementada**: um único vetor `caminho[V]` reutilizado |
| D55 | Processamento por ponteiro para função | **Aprovada e implementada** (`ProcessarCaminho`, retornos `CPM_CAMINHO_*`) |
| D56 | `unsigned long long` com controle explícito de overflow | **Aprovada e implementada** (`ContagemCaminhos`, soma saturada com indicador) |
| D57 | Modo padrão lista todos os caminhos, sem limite | **Aprovada e implementada** (aviso prévio ≥ 100.000, D64) |
| D58 | `--resumo` só conta | **Aprovada e implementada** |
| D59 | Preservar bibliotecas e módulos aprovados | **Aprovada e cumprida**: `Bibliotecas/` e `Projeto/` idênticos (MD5); no `CPM/`, só adições em `CPM.h`, `TAD_CPM.h`, `0_structs.h` |
| D60 | Medir contagem e enumeração separadamente | **Aprovada e implementada** (§7.5) |
| D61 | Código de saída **6** no `ProjetoApp` = erro de escrita durante a listagem dos caminhos (listagem incompleta); os códigos 0–5 continuam com o mesmo significado | **Aprovada e implementada**. Revisão: verificado o erro detectado só no descarregamento do buffer; correção pontual no `main`: execução que seria bem-sucedida e cujo `fflush(stdout)` falha sai com 6 (antes o `--resumo` saía com 0); códigos 1–5 preservados. Testado com stdout num arquivo somente leitura (ver limitações em §4.8) |
| D62 | Códigos novos `CPM_ERRO_RESULTADO_INCOMPATIVEL` (−7), `CPM_ERRO_PROCESSAMENTO` (−8), `CPM_ENUMERACAO_INTERROMPIDA` (+2, positivo mas ≠ `CPM_SUCESSO`) e retornos da função `CPM_CAMINHO_CONTINUAR`/`_INTERROMPER`/`_ERRO` (1/0/−1; outro valor = erro) | **Aprovada e implementada** |
| D63 | Validação das entradas (`validarEntradasCaminhosCPM`): reaproveita `validarOrdenacaoCPM` (O(V+E), 1 alocação) + conferência O(V) do `cpm` (tamanho, intervalos, `EF − ES =` duração atual, folga); um `cpm` de outro projeto idêntico continua pré-condição. Custo: domina o tempo da contagem (§7.5) | **Aprovada e implementada**; contrato: o `ResultadoCPM` deve pertencer ao projeto e ter sido produzido por `calcularCPM`; sem mecanismos adicionais de identificação |
| D64 | Formato da saída: `CAMINHOS CRITICOS`, `Caminho N: ...`, uma linha `Duracao: T` após a lista (todos os caminhos críticos têm a mesma duração), `Total de caminhos criticos: N` / `mais de ULLONG_MAX (excede o limite representavel)`; aviso antes da listagem se ≥ 100.000 caminhos ou overflow; `--resumo`: `Caminhos criticos (contados, nao listados): N` | **Aprovada e implementada** |
| D65 | Pilha da DFS em **vetores** (`quadros[V]`, `caminho[V]`) em vez da Pilha do Cap4: sem "consultar topo", um `malloc` por empilhar, falha de memória possível no meio da enumeração; medido 15–44× mais lento (§7.5) | **Aprovada e implementada**: justificativa — caminho com no máximo V vértices (vetores de V posições bastam), nenhuma alocação durante a enumeração, medições comparativas (§7.5) |
| D66 | `arestaCritica` só por contrato (pré-condição: a aresta existe), sem consultar a tabela de arestas; não foi criada variante por ids | **Aprovada**; pré-condição mantida |
| D67 | Módulo `Relatorio/` separado do `CPM/` (só apresentação: tabela RF4, Gantt texto, HTML/SVG); não executa Kahn nem recalcula CPM | **Aprovada (revisão da Fase 7) e implementada** (Fase 7, §4.9) |
| D68 | Registros auxiliares `{vertice, ES, posicaoTopologica}`; a ordenação topológica recebida é preservada e o resultado é um vetor novo (`OrdemRelatorio`) | **Aprovada (revisão da Fase 7) e implementada**; verificado (mesmo vetor e conteúdo antes/depois) |
| D69 | Heap Binário **mínimo** sobre vetor, genérico (`Bibliotecas/Heap`), build-heap O(V) + V extrações O(log V); sem inserção/decrease-key/união; substitui a ideia anterior de Merge Sort | **Aprovada (revisão da Fase 7) e implementada**; 51 verificações + 5 mutantes detectados (`testeHeap`) |
| D70 | Desempate de ES pela posição na ordenação topológica (determinístico, respeita precedência entre durações zero) | **Aprovada (revisão da Fase 7) e implementada**; conferido contra referência `qsort` em 600 DAGs aleatórios e projetos de 1k–100k |
| D71 | Gantt em texto (console, `--gantt`) **e** HTML com SVG (`--html`) | **Aprovada (revisão da Fase 7) e implementada** (supera D9) |
| D72 | Escala proporcional: texto exato se T ≤ 80, senão 80 colunas (aproximada, avisada); SVG 1000 px; posições por floor(t·W/T) exato em inteiros | **Aprovada (revisão da Fase 7) e implementada**; barras < 2 px alargadas e contadas |
| D73 | Tarefas críticas em vermelho (SVG `#d92d20`; texto `#`), não críticas em azul (`=`), folga total tracejada (`.`) | **Aprovada (revisão da Fase 7) e implementada** |
| D74 | Tarefas de duração zero como marcos (losango no SVG, `*` no texto; coluna extra para marcos em T) | **Aprovada (revisão da Fase 7) e implementada** |
| D75 | HTML gerado em C, arquivo único, sem JavaScript, CDN nem bibliotecas externas; sempre UTF-8 válido (entrada UTF-8 ou Latin-1/Windows-1252), escape de `& < > " '` e controles | **Aprovada (revisão da Fase 7) e implementada** |
| D76 | Caminhos críticos do relatório pela enumeração da Fase 6 via `ProcessarCaminho` (texto: `imprimirCaminhoCritico`; HTML: `escreverCaminhoHTML`); contagem antes de qualquer saída | **Aprovada (revisão da Fase 7) e implementada**; nenhuma DFS nova |
| D77 | Estudo de caso realista de 18 tarefas / 24 dependências (rastreamento veicular), valores calculados à mão | **Aprovada (revisão da Fase 7) e implementada** (`Testes/Entradas/projeto_rastreamento.txt`, §4.9) |
| D78 | Preservar `--resumo` e os códigos de saída; opções `--gantt` e `--html <arq>` mutuamente exclusivas; argumentos desconhecidos/repetidos/incompletos → 2; `--html` sobre a entrada → 2; falha de saída → 6 | **Aprovada (revisão da Fase 7) e implementada**; `--resumo` idêntico à Fase 6 (6 arquivos, inclusive 100k, exceto as linhas de tempo) |
| D79 | Preservar bibliotecas e módulos aprovados | **Aprovada (revisão da Fase 7) e cumprida**: `Bibliotecas/` (exceto o novo `Heap/`), `Projeto/` e `CPM/` idênticos (MD5 de 94 arquivos); `../8_Grafo` intacto |
| D80 | Medir separadamente ordenação (preparar, construir, extrair, completa), relatório em texto, Gantt e HTML (com escrita) | **Aprovada (revisão da Fase 7) e implementada** (§7.6) |
| D81 | Módulo independente `Simulacao/` | **Aprovada (revisão da Fase 8) e implementada** (§4.10) |
| D82 | Aumento temporário da duração (base = `duracao` atual, nunca `duracaoOriginal`) | **Aprovada (revisão da Fase 8) e implementada**; mutante M4 (base original) detectado |
| D83 | Uma tarefa por operação | **Aprovada (revisão da Fase 8) e implementada** |
| D84 | Grafo preservado | **Aprovada (revisão da Fase 8) e cumprida**: assinaturas de projeto, grafo, ordenação e CPM iguais antes/depois em todos os cenários; `Bibliotecas/`, `Projeto/`, `CPM/`, `Relatorio/`, entradas, exemplo e PDF idênticos (MD5 de 123 arquivos); `../8_Grafo` intacto (70 arquivos) |
| D85 | Reaproveitar a ordenação topológica (sem novo Kahn) | **Aprovada (revisão da Fase 8) e implementada** |
| D86 | Reaproveitar `calcularCPM` | **Aprovada (revisão da Fase 8) e implementada** |
| D87 | Resultados CPM independentes (original e simulado coexistem) | **Aprovada (revisão da Fase 8) e implementada**; independência e contrato D63 (pares CPM × duração ativa) conferidos na revisão |
| D88 | Restaurar mesmo em erro | **Aprovada (revisão da Fase 8) e implementada**: restauração incondicional após a única chamada com a duração simulada; falha forçada em cada alocação; erro de escrita injetado durante a listagem "depois" (revisão); mutantes M3 e M5 detectados |
| D89 | Comparação exata por início, fim, tarefas críticas e arestas críticas | **Aprovada (revisão da Fase 8) e implementada**, com prova (§4.10); mutantes M1, M2, M6 detectados; M7 equivalente |
| D90 | Não armazenar caminhos | **Aprovada (revisão da Fase 8) e implementada** |
| D91 | Mostrar tarefas que mudaram de classificação | **Aprovada (revisão da Fase 8) e implementada** (ids na ordem topológica; contagens no `--resumo`) |
| D92 | `--atraso ID k` | **Aprovada (revisão da Fase 8) e implementada** |
| D93 | `--resumo` sem enumeração | **Aprovada (revisão da Fase 8) e implementada** |
| D94 | Validar atrasos e impedir overflow (`k > INT_MAX − duracao`, sem `atoi`) | **Aprovada (revisão da Fase 8) e implementada**; mutante M8 (limite deslocado) detectado |
| D95 | Projeto de rastreamento (18 tarefas) nos testes | **Aprovada (revisão da Fase 8) e implementada** (F+0, F+1, F+2, H+3 e as 18 tarefas) |
| D96 | Medir recálculo, comparação e apresentação separadamente | **Aprovada (revisão da Fase 8) e implementada** (§7.7) |
| N7 | Códigos `SIMULACAO_*` (sucesso 1; erros −1 a −13, §4.10) | **Aprovada (revisão da Fase 8) e implementada** |
| N8 | Gramática estrita `ProjetoApp <arq> --atraso <ID> <k> [--resumo]` (posições fixas; ID que começa com `--` recusado) | **Aprovada (revisão da Fase 8) e implementada** |
| N9 | Saída **2** para tarefa inexistente e para duração + atraso > INT_MAX (erro do usuário, como argumento inválido); nenhum código de saída novo | **Aprovada (revisão da Fase 8) e implementada** |
| N10 | Tabela "TEMPOS ALTERADOS" (ES/EF/folga antes → depois, só tarefas alteradas) no modo completo; só a contagem no `--resumo` | **Aprovada (revisão da Fase 8) e implementada** |
| N11 | `mostrarSimulacao` reativa a duração simulada só durante a listagem "depois" (exigência do contrato D63) e restaura em seguida | **Aprovada (revisão da Fase 8) e implementada** |
| N12 | Makefile: `executar-testes` passa a depender também de `build/projeto_1000..100000.txt` (usados pelo `testeSimulacao`) | **Aprovada (revisão da Fase 8) e implementada**; verificado na revisão: com os arquivos atualizados nada é regenerado (`make -n` e `make` dizem "up to date", MD5 iguais); só regenera se o gerador for mais novo |
| D97 | Congelamento do desenvolvimento funcional (Fase 9): nenhuma funcionalidade nova; só correções de defeitos comprovados e aprovados | **Aprovada (pedido da Fase 9A) e cumprida na 9A**: nenhum arquivo de produção alterado (MD5 de 163 arquivos igual antes/depois) |
| D98 | Auditoria final do código (requisitos × PDF, módulos, aspectos de memória/limites/overflow, complexidade, casos obrigatórios, suíte, integridade) | **Aprovada e executada na 9A**: `Testes/Resultados/Fase9/auditoria_codigo.md` e `validacao_requisitos.md`; 0 crítico/alto/médio, 2 baixos (A1 `<saida>.tmp` preexistente sobrescrito — reproduzido; A2 documentação), 9 limitações conhecidas, 3 observações |
| D99 | Só defeitos comprovados são candidatos a correção, e só mediante aprovação | **Aprovada**; A1: opção 2 (recusar `.tmp` existente) aprovada e implementada na 9B (D114); S1 confirmado por simulação (D116) e corrigido após autorização (D118) |
| D103 | Consolidação dos testes por requisito | **Aprovada e executada na 9A**: matriz RF1–RF6 × programas/seções em `validacao_requisitos.md` §1 e §3; suíte limpa: 12 programas, 11.408 verificações, 0 falhas, 0 avisos, 0 blocos vivos (`Fase9/testes_windows.txt`); nenhuma bateria nova |
| D113 | Preservação dos materiais originais e das implementações aprovadas | **Aprovada e cumprida na 9A**: `../8_Grafo` = `8_Grafo.zip` (70 arquivos, conteúdo e MD5); 11 cópias "C" idênticas ao original; só documentação mais nova que `fase8_testes.txt`; saídas das Fases 4/6/7/8 e HTMLs da Fase 7 reproduzidos sem diferença; linha de base MD5 registrada em `Fase9/integridade_arquivos.txt` (os MD5 das fases anteriores não tinham sido guardados) |
| D114 | A1: abertura **exclusiva** do temporário do HTML (`fopen(..., "wbx")`); `<saida>.tmp` preexistente → `RELATORIO_ERRO_TEMPORARIO_EXISTE` (−8), app sai com 6 e explica o motivo; nada é aberto, truncado ou removido | **Aprovada (opção 2 da auditoria) e implementada na 9B**: alterados só `5_gravarRelatorioHTML.h`, `TAD_Relatorio.h` (novo código), `ProjetoApp.c` (mensagem) e `testeRelatorio.c` (+5 verificações; mutante `"wb"` detectado com 3 falhas). Consequência aceita: `.tmp` órfão de execução interrompida é removido à mão |
| D115 | A2: `PLANEJAMENTO.md` atualizado (projeto realista já implementado, D77; ferramentas reais `desempenho*.c` no lugar do inexistente `Benchmark.c`; etapas restantes 9C e 10) | **Executada na 9B** (só documentação) |
| D116 | S1: no Windows, falha no 2º `rename` apaga o relatório anterior | **Confirmada na 9B** por simulação controlada (outro processo segurando o `.tmp`: destino apagado, novo relatório retido no `.tmp`; falha injetada: ambos perdidos). Correção autorizada na revisão e aplicada: D118 |
| D117 | Redução do escopo (decisão do revisor): fora do planejamento obrigatório testes em Linux, portabilidade Windows/Linux, ASan, UBSan, Valgrind, testes adicionais de disco cheio e de pipe fechado | **Aprovada e registrada na 9B**: N6 = validação complementar **não realizada**, dispensada do escopo de entrega; limitações conhecidas mantidas (§4.9, §7.1) |
| D118 | S1: substituição do HTML no Windows por `MoveFileExA(temporario, destino, MOVEFILE_REPLACE_EXISTING)` (uma única operação; POSIX continua com `rename`); mensagem de `_ESCRITA` no `--html` fiel ao resultado (informa se o temporário próprio, em uso, não pôde ser removido) | **Autorizada na revisão da 9B e implementada**: alterados `5_gravarRelatorioHTML.h` e `ProjetoApp.c`; +2 verificações no `testeRelatorio` (substituição falha com o temporário travado por um observador de `fclose` só do teste → relatório anterior preservado; mensagem do app com destino impossível); mutante com o código anterior detectado. Suíte final: 12 programas, 11.415 verificações, 0 falhas, 0 avisos |
| D119 | 9C: benchmark definitivo com a ferramenta existente `desempenhoCPM.c` (Kahn e `calcularCPM` já medidos em intervalos separados); ajuste só de saída: opção `--bruto <arquivo.csv>` grava cada repetição (`kahn_ms`, `cpm_ms`, `total_ms` = soma da mesma repetição), fora dos intervalos medidos | **Executada na 9C** (aguarda revisão): sem a opção, comportamento igual; 0 avisos; produção, `Makefile` e gerador inalterados; resultados em `Testes/Resultados/Fase9/encerramento_9C.md` |
