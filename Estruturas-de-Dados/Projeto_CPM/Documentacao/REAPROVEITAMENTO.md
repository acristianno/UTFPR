# Reaproveitamento do código do professor

Origem: `../8_Grafo/` (pasta da disciplina, **nunca modificada** — conferido ao fim
das Fases 1 e 2: nenhum arquivo alterado, 70 arquivos).
Destino: `Bibliotecas/` (mantém `Cap3`, `Cap4`, `Cap6` por causa dos includes
relativos `../Cap3/Lista.h` e `../Cap4/Pilha.h`).

- **Fase 1:** 47 arquivos copiados sem alteração, conferidos byte a byte com `cmp`.
- **Fase 2:** adaptações mínimas, cada uma identificada no próprio arquivo por um
  comentário `/* ADAPTADO (Projeto CPM): ... */` (ou `/* CRIADO ... */` nos novos).
- **Fase 3:** **nenhum** arquivo de `Bibliotecas/` foi copiado, alterado ou criado. O
  módulo novo `Projeto/` (todos os arquivos **N**, marcados `CRIADO`) só *usa* a Lista
  (lista temporária da leitura e listas de sucessores/predecessores), a TabelaHash
  (`hashString`) e o Grafo (`criarGrafoComHash`, `incluirVertice`, `incluirAresta`,
  `buscarVertice`, `destruirGrafo`). `8_Grafo` conferida por MD5 antes e depois: intacta.
- **Fase 4:** 3 arquivos **criados** no Cap6 (`15_ordenacaoTopologica.h`,
  `15_1_identificarCiclo.h`, `15_2_liberarResultadoOrdenacao.h`) e 3 **adaptados** de novo
  (`Grafo.h`, `TAD_Grafo.h`, `Operacoes/0_structs.h`), com o comentário de cada mudança no
  próprio arquivo. A Fila do Cap4 (`criarFila`, `enfileirarInfo`, `desenfileirarInfo`,
  `filaVazia`, `destruirFila`) passou a ser usada pelo grafo **sem alteração**. Nenhuma
  operação existente foi modificada. Fora das bibliotecas: `Projeto/Operacoes/8_mostrarSequenciaTarefas.h`
  (N). `8_Grafo` conferida por MD5 antes e depois: intacta.
- **Fase 5:** **nenhum** arquivo de `Bibliotecas/` foi copiado, alterado ou criado (MD5 dos
  65 arquivos antes e depois). No módulo `Projeto/` (não é cópia do professor), só a
  correção D48 em `incluirTarefa` (duração negativa recusada). O módulo novo `CPM/` (todos os
  arquivos **N**, marcados `CRIADO`, LF, ASCII) só *usa* o grafo (vértices, `indice`,
  `listaPredecessores`, `listaAdjacencias`, `listaVertices`, o `ResultadoOrdenacao` do
  Kahn) e o Projeto (`quantidadeTarefas`, `buscarVerticeTarefa`, `Tarefa.duracao`). Não usa
  `existeCaminho`/`getCaminho` (recursivas). `8_Grafo` conferida por MD5: intacta.
- **Fase 6:** **nenhum** arquivo de `Bibliotecas/` nem de `Projeto/` foi copiado, alterado ou
  criado (MD5 antes e depois). No `CPM/` (não é cópia do professor): 5 operações novas
  (`5_arestaCritica`, `5_1_validarEntradasCaminhosCPM`, `6_contarCaminhosCriticos`,
  `7_enumerarCaminhosCriticos`, `8_mostrarCaminhosCriticos`, marcadas `CRIADO`) e adições em
  `CPM.h`, `TAD_CPM.h` e `0_structs.h`. Usa a Lista (percurso por ponteiro das listas de
  sucessores) e o grafo; reaproveita `validarOrdenacaoCPM` e `buscarTemposVertice` da Fase 5.
  **A Pilha do Cap4 foi avaliada e não é usada** pela enumeração (D51 → D65): ela não tem
  "consultar o topo" e aloca um nó por empilhar; a DFS usa dois vetores de V posições. A
  Pilha só aparece, sem alteração, numa variante de comparação da ferramenta de desempenho.
  `existeCaminho`/`getCaminho`/`buscaEmProfundidade` (recursivas ou com `buscarInfoPos` em
  laço) também não são usadas. `8_Grafo` conferida por MD5: intacta.
- **Fase 7:** biblioteca **criada** `Bibliotecas/Heap/` (9 arquivos **N**, marcados `CRIADO`,
  CRLF, ASCII; ver §1). Não é cópia: o material do professor (`8_Grafo`) não tem heap; os
  algoritmos seguem o **pseudocódigo** da apresentação de Heaps da disciplina (p. 5, 6, 8, 10,
  13, 15; a inserção da p. 11 não foi implementada). O `11_Seminário_Heaps` é só enunciado,
  sem código. `FuncaoComparacao` com o mesmo `typedef` do Cap3/Cap6 (repetição idêntica,
  válida em C11). Nenhum outro arquivo de `Bibliotecas/` foi alterado (MD5). O módulo novo
  `Relatorio/` (não é cópia) usa o Heap, o grafo (vértices, `indice`, listas), o Projeto
  (`Tarefa`, quantidades) e o CPM (tempos, contagem e enumeração dos caminhos da Fase 6, sem
  alterações). `Projeto/` e `CPM/` idênticos (MD5). `8_Grafo` conferida por MD5: intacta.
- **Fase 8:** **nenhum** arquivo de `Bibliotecas/`, `Projeto/`, `CPM/` ou `Relatorio/` foi
  copiado, alterado ou criado (MD5 de 123 arquivos, incluindo entradas, exemplo e PDF, antes
  e depois). O módulo novo `Simulacao/` (não é cópia; 9 arquivos marcados `CRIADO`, LF,
  ASCII) só **usa** operações existentes: do CPM, `calcularCPM`, `validarEntradasCaminhosCPM`,
  `verticeCritico`, `arestaCritica`, `inicio/fimCaminhoCritico`, `contarCaminhosCriticos`,
  `mostrarCaminhosCriticos`, `escreverContagemCaminhos`, `liberarResultadoCPM`; do Projeto,
  `buscarVerticeTarefa` e `converterDuracao` (reaproveitada para o texto do atraso, sem
  `atoi`); do grafo/Lista, o percurso por ponteiro de `listaVertices` e das listas de
  sucessores. Nenhuma estrutura nova de biblioteca (sem pilha, fila, heap ou hash novos).
  Fora do módulo, só `ProjetoApp.c` (modo `--atraso`) e o `Makefile`. `8_Grafo` conferida por
  MD5 (70 arquivos): intacta.

Convenções preservadas: CRLF em todos os headers; arquivos em Latin-1 continuam em
Latin-1 (editados com `perl`, byte a byte); novos textos em ASCII.

## 1. Situação de cada arquivo

Legenda: **C** = cópia sem alteração · **A** = adaptado · **N** = criado no projeto.

### Cap3 — Lista

| Arquivo | Sit. | Alteração |
|---|---|---|
| `Lista.h` | A | include guard; inclui `<stdio.h>`/`<stdlib.h>`; inclui `6_1` e `6_2` |
| `TAD_ListaLinear.h` | A | guard corrigido; protótipo `incluirInfoNoMeio` → `incluirInfoMeio`; inclusões retornam `int`; protótipos de `excluirInfoPos` e `duplicarListaInfo` |
| `Operacoes/0_structs.h` | C | |
| `Operacoes/1_criarLista.h` | A | `NULL` se o `malloc` falhar |
| `Operacoes/1_1_criarListaComTamanho.h` | A | `NULL` em falha, liberando o parcial |
| `Operacoes/2_incluirInfo.h` | A | retorna `int`; verifica `malloc` |
| `Operacoes/2_1_incluirInfoInicio.h` | A | idem |
| `Operacoes/2_2_incluirInfoMeio.h` | A | idem |
| `Operacoes/2_3_incluirInfoOrdenada.h` | A | idem (Latin-1 preservado) |
| `Operacoes/3_excluirInfo.h` | A | atualiza `ultimo` ao remover o único nó (P14) |
| `Operacoes/3_1_excluirInfoPos.h` | C | |
| `Operacoes/4_contemInfo.h` | C | |
| `Operacoes/5_imprimirLista.h` | C | |
| `Operacoes/6_destruirLista.h` | A | `destruirLista` iterativa; a recursiva ficou no arquivo só como referência didática (não é chamada) |
| `Operacoes/6_1_destruirListaNormal.h` | A | nome corrigido (`destruirListaNormal`) e campo `prineiro` → `primeiro` |
| `Operacoes/6_2_destruirListaInfo.h` | A | `prineiro` → `primeiro`; aceita `fl == NULL` |
| `Operacoes/7_duplicarLista.h` | A | aloca todos os nós antes de copiar (falha da lista não deixa cópias órfãs); nova `duplicarListaInfo(pd, fa, fl)` desfaz tudo também quando `fa` falha; `duplicarLista` = `duplicarListaInfo(pd, fa, NULL)` |
| `Operacoes/8_dividirLista.h` | A | `NULL` se `criarLista` falhar |
| `Operacoes/9_buscarNohInfo.h` | C | |
| `Operacoes/10_buscarInfoPos.h` | C | |
| `Operacoes/13_unirListas.h` | A | só `(void)` nos parâmetros (aviso de `-Wextra`); continua **incompleta**, como no original |

### Cap4 — Pilha e Fila

| Arquivo | Sit. | Alteração |
|---|---|---|
| `Pilha.h` | A | inclui `5_destruirPilha` |
| `TAD_Pilha.h` | A | `empilharInfo` retorna `int`; protótipo `destruirPilha` |
| `OperacoesPilha/0_structs.h` | A | só o comentário: topo = início da lista |
| `OperacoesPilha/1_criarPilha.h` | A | `NULL` em falha |
| `OperacoesPilha/2_empilharInfo.h` | A | `incluirInfoInicio` (O(1)); retorna `int` |
| `OperacoesPilha/3_desempilharInfo.h` | A | `excluirInfoPos(lista, 1)` (O(1)); antes posição `quantidade` (O(n)) |
| `OperacoesPilha/4_pilhaVazia.h` | C | |
| `OperacoesPilha/5_destruirPilha.h` | N | libera nós e descritores, não as infos |
| `Fila.h` | A | inclui `5_destruirFila` |
| `TAD_Fila.h` | A | `enfileirarInfo` retorna `int`; protótipo `destruirFila` |
| `OperacoesFila/0_structs.h` | C | |
| `OperacoesFila/1_criarFila.h` | A | `NULL` em falha |
| `OperacoesFila/2_enfileirarInfo.h` | A | retorna `int` (já era O(1)) |
| `OperacoesFila/3_desenfileirarInfo.h` | C | já era O(1) (`excluirInfoPos(lista, 1)`) |
| `OperacoesFila/4_filaVazia.h` | C | |
| `OperacoesFila/5_destruirFila.h` | N | |

### Cap6 — Grafo

| Arquivo | Sit. | Alteração |
|---|---|---|
| `Grafo.h` | A | inclui `../Hash/TabelaHash.h`, `1_1_criarGrafoComHash`, `16_destruirGrafo`; **Fase 4:** inclui `../Cap4/Fila.h` e as operações `15_*` |
| `TAD_Grafo.h` | A | tipo `Aresta`; códigos `GRAFO_*`; `incluirVertice`/`incluirAresta` retornam `int`; novos protótipos, inclusive `comparaIndiceVertice` e `copiarReferencia` (Latin-1 preservado); **Fase 4:** tipo `ResultadoOrdenacao`, códigos `GRAFO_CICLO`/`GRAFO_ERRO_PARAMETRO`/`GRAFO_ERRO_ESTRUTURA` e 4 protótipos (editado com `perl`, Latin-1 preservado) |
| `Operacoes/0_structs.h` | A | `tabelaVertices`, `tabelaArestas`, `quantidadeArestas`; vértice com `grauEntrada`, `indice`, `listaPredecessores`; `struct aresta`; **Fase 4:** `struct resultadoOrdenacao` |
| `Operacoes/1_criarGrafo.h` | A | inicializa campos novos; `NULL` em falha |
| `Operacoes/1_1_criarGrafoComHash.h` | N | grafo com índices hash + funções internas de aresta |
| `Operacoes/2_incluirVertice.h` | A | reescrita: retorna código, inicializa campos novos, usa hash, desfaz em falha, não imprime |
| `Operacoes/3_incluirAresta.h` | A | reescrita: dirigida, predecessores, graus, recusa repetidas, desfaz em falha, não imprime |
| `Operacoes/4_mostrarGrafo.h` | C | |
| `Operacoes/7_buscaProfundidade.h` | A | `(void) grafo`; verifica alocação; libera pilha e lista auxiliares (Latin-1 preservado) |
| `Operacoes/9_existeCaminho.h` | A | libera a lista de incidentes em todos os retornos e a de visitados ao final; retorna `GRAFO_ERRO_MEMORIA` em falha; estratégia e recursão inalteradas (Latin-1 preservado) |
| `Operacoes/10_getCaminho.h` | A | removida a variável `flag`; cada nível é dono do caminho parcial (devolve ou destrói); caminhos parciais guardam referências e só o resultado é copiado com `fa` (todos os elementos passam a ser cópias); falta de memória interrompe a busca; `fa == NULL` devolve referências. controle de visitados reativado (P18, N5) (Latin-1 preservado) |
| `Operacoes/11_buscarVerticesIncidentes.h` | A | usa `listaPredecessores`, ordenados por `indice` para manter a ordem original; aceita vértice temporário só com id; `NULL` em falha |
| `Operacoes/14_buscarVertice.h` | A | usa o hash quando existe; removido `;` extra (`-Wpedantic`) |
| `Operacoes/15_ordenacaoTopologica.h` | N | Fase 4: Kahn com a Fila do Cap4 sobre cópia dos graus; `iniciarResultadoOrdenacao` |
| `Operacoes/15_1_identificarCiclo.h` | N | Fase 4: um ciclo concreto seguindo predecessores não processados, iterativa |
| `Operacoes/15_2_liberarResultadoOrdenacao.h` | N | Fase 4: libera os vetores do resultado (não os vértices) |
| `Operacoes/16_destruirGrafo.h` | N | `destruirGrafo` e `destruirVertice`, iterativas |

### Hash — criada no projeto

`TabelaHash.h`, `TAD_TabelaHash.h`, `Operacoes/0_structs.h`, `1_criarTabelaHash.h`,
`1_1_calcularIndiceHash.h`, `2_incluirInfoHash.h`, `3_excluirInfoHash.h`,
`4_buscarInfoHash.h`, `5_redimensionarTabelaHash.h`, `6_destruirTabelaHash.h`,
`7_hashString.h` — todos **N**, no mesmo padrão TAD/uma operação por arquivo.

### Heap — criada no projeto (Fase 7)

`Heap.h`, `TAD_Heap.h`, `Operacoes/0_structs.h`, `1_criarHeap.h`, `2_construirHeap.h`,
`2_1_peneirarAbaixo.h`, `3_extrairMinimo.h`, `4_heapVazio.h`, `5_destruirHeap.h` — todos
**N** (criados a partir do pseudocódigo da apresentação de Heaps, não copiados), no padrão
TAD/uma operação por arquivo, CRLF. Genérica (`void*` + `FuncaoComparacao`); não conhece
tarefas nem CPM. Propriedade: só o descritor é do heap; vetor e elementos são de quem chama.

## 2. Arquivos NÃO copiados (e por quê)

| Arquivo | Motivo |
|---|---|
| `*.exe`, `*.o` | binários |
| `Cap3/Exemplo*.c`, `Cap4/Exemplo*.c`, `Cap4/Conversao_Binario.c`, `Cap6/GrafoApp.c` | programas de exemplo (`GrafoApp.c` usa `conio.h` e `void main`) |
| `Cap3/Utils.h`, `Cap4/Utils.h`, `Cap6/Utils.h` | funções de `int`/`struct Data` dos exemplos |
| `Cap3/Noh.c` | pseudocódigo, não compila |
| `Cap3/Operacoes/4_1_obtemInfo.h` | duplica `buscarInfoPos`; sem guard |
| `Cap3/Operacoes/11_inverterLista.h` | não incluído; falha com lista vazia |
| `Cap4/OperacoesPilha/6_copiarPilha.h` | não incluído; sem guard; condição de laço invertida |
| `Cap6/Operacoes/5_excluirVertice.h`, `6_excluirAresta.h` | stubs que usam `grafo->fc` (inexistente) |
| `Cap6/Operacoes/8_buscaAmplitude.h` | vazio |

## 3. Problemas identificados e situação

| # | Problema | Situação após a Fase 2 |
|---|---|---|
| P1 | `incluirInfoNoMeio` × `incluirInfoMeio` (erro no GCC 14) | **Resolvido** — compila com `-std=c11 -Wall -Wextra -Wpedantic`, zero avisos |
| P2 | include guards de `Lista.h` (ausente) e `TAD_ListaLinear.h` (errado) | **Resolvido** |
| P3 | `destruirLista` recursiva | **Resolvido** — 1.000.000 de nós destruídos em `-O0` |
| P4 | busca sequencial na inclusão de vértices | **Resolvido** no modo com hash (o modo sem hash mantém o comportamento original) |
| P5 | `incluirAresta`: grau não atualizado, sem verificação de repetidas | **Resolvido** |
| P6 | sem grau de entrada nem predecessores | **Resolvido** |
| P7 | `buscarInfoPos` em laços | Mantido no código herdado (`7_`, `9_`, `10_`); proibido no código novo |
| P8 | `desempilharInfo` O(n) | **Resolvido** (topo no início) |
| P9 | vazamentos em `existeCaminho`, `getCaminho`, `buscaEmProfundidade` | **Resolvido** (N3) — antes: 13 blocos por chamada de `existeCaminho` no exemplo; agora 0, inclusive sob falha de alocação em cada posição |
| P10 | sem `destruirGrafo` | **Resolvido** |
| P11 | protótipo `buscaProfundidade` ≠ implementação `buscaEmProfundidade` | Mantido (não usado) |
| P12 | `FuncaoComparacao` etc. definidos em dois TADs | Mantido (typedef idêntico é válido em C11; sem aviso com `-Wpedantic`) |
| P13 | operações usam `malloc`/`printf` sem incluir os headers | **Resolvido** (`Lista.h` inclui `<stdio.h>`/`<stdlib.h>`) |
| P14 | `excluirInfo` deixava `ultimo` pendente | **Resolvido** |
| P15 | `comparaInt` com subtração | Não se aplica (Utils não copiado) |
| P16 | funções definidas em headers | Mantido por decisão (D2) |
| P17 | falhas de alocação não tratadas | **Resolvido** (lista, pilha, fila, hash, grafo e operações herdadas). Limitação inerente: `duplicarLista` e a cópia final de `getCaminho` não têm como liberar o que `fa` já alocou se `fa` falhar no meio (não recebem função de liberação) — use `duplicarListaInfo` |
| P18 | `getCaminho` não terminava com ciclo alcançável a partir do destino (sentido inverso) e origem inalcançável — a verificação de visitados estava comentada no original | **Resolvido** (N5): verificação reativada; testado com ciclos, laços, falhas de alocação e 625 pares de um grafo aleatório com ciclos (resultado coerente com `existeCaminho`, caminhos válidos e simples) |
| P19 | `buscarVerticesIncidentes` varria todos os vértices (O(V+E) por chamada) | **Resolvido** (N4) |

## 4. Mudanças de interface (compatíveis com chamadas existentes)

Funções que eram `void` e passaram a retornar `int`: `incluirInfo`,
`incluirInfoInicio`, `incluirInfoMeio`, `incluirInfoOrdenada`, `empilharInfo`,
`enfileirarInfo`, `incluirVertice`, `incluirAresta`. Quem ignorava o retorno continua
compilando sem mudança. `incluirVertice` e `incluirAresta` deixaram de imprimir
mensagens de erro (a decisão de exibir passa para quem chama). Nenhuma dessas funções
era usada como ponteiro para função; `testeAssinaturas.c` confere todas as assinaturas
contra os tipos declarados.

Mudanças de comportamento observáveis nas operações herdadas:
- `existeCaminho` pode retornar `GRAFO_ERRO_MEMORIA` (−2). Código que testa
  `resultado != 0` (como o `GrafoApp.c` original) interpretaria esse valor como
  "existe caminho"; teste `== 1`.
- `getCaminho`: no original o primeiro elemento do resultado era o vértice do grafo e
  os demais eram cópias de `fa`; agora todos são cópias de `fa`. O caminho encontrado é
  o mesmo (verificado: `A,C,E,F` no exemplo).
- `buscarVerticesIncidentes` pode retornar `NULL` (falta de memória).
