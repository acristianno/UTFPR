# Fase 9B — Encerramento das correções

> **Status: ENCERRADA** (2026-12-05). Revisão: A1, A2, D114–D117 e a redução do escopo
> **aprovados**; correção de S1 **autorizada e aplicada** (§3.1). Suíte final: 12 programas,
> **11.415 verificações, 0 falhas**, 0 avisos (§4). Fase 9C **não iniciada**.

Data: 2026-12-05. Escopo exclusivo (decisão do revisor): A1, A2, verificação pontual de S1,
suíte completa, integridade e documentação. Nenhuma funcionalidade nova, otimização ou
refatoração; nenhum benchmark definitivo; Fase 9C não iniciada.
Decisões registradas em `Documentacao/ARQUITETURA.md` §8: D114 (A1), D115 (A2), D116 (S1),
D117 (redução do escopo e N6).

## 1. A1 — `<saida>.tmp` preexistente (opção 2 aprovada)

**Defeito (9A):** `gravarRelatorioHTML` abria o temporário com `fopen(temporario, "wb")`; um
arquivo do usuário com o nome `<saida>.tmp` era truncado e depois renomeado (sucesso) ou
removido (falha).

**Correção (menor possível, sem refatorar a geração HTML):**

| Arquivo | Alteração |
|---|---|
| `Relatorio/Operacoes/5_gravarRelatorioHTML.h` | `fopen(temporario, "wbx")` (modo exclusivo do C11: falha se o arquivo existir); se falhar com `errno == EEXIST` devolve `RELATORIO_ERRO_TEMPORARIO_EXISTE`, senão `RELATORIO_ERRO_ABERTURA` como antes; `#include <errno.h>`; comentário da política atualizado (itens 2 e 3) |
| `Relatorio/TAD_Relatorio.h` | novo código `RELATORIO_ERRO_TEMPORARIO_EXISTE -8` |
| `ProjetoApp.c` | mensagem própria para o novo código (nome do `.tmp`, causa provável, o que fazer, "nenhum arquivo foi alterado"); saída **6** (a mesma de `_ABERTURA`; nenhum código de saída novo); comentário dos códigos de saída |
| `Testes/Unitarios/testeRelatorio.c` | +5 verificações (abaixo) |

Comportamento resultante:
- temporário já existe → gravação recusada, motivo informado (código 6);
- conteúdo do temporário preexistente, relatório anterior e arquivo de entrada preservados
  (nada é aberto para escrita, truncado, renomeado ou removido);
- só o temporário **criado pela própria chamada** é removido nas falhas posteriores (o caminho
  de remoção só é alcançado depois de um `fopen("wbx")` bem-sucedido);
- consequência aceita: um `.tmp` deixado por uma execução interrompida precisa ser removido
  manualmente (a mensagem orienta isso).

Antes de usar, `"wbx"` foi conferido no compilador do projeto (GCC 14.2.0, MinGW-UCRT), num
programa à parte no diretório temporário da sessão: 1º `fopen` cria o arquivo; 2º devolve
`NULL` com `errno = 17 (EEXIST, "File exists")`; conteúdo preservado.

**Testes (só os necessários):**

| Seção do `testeRelatorio` | Verificação |
|---|---|
| falhas de abertura, escrita e descarregamento | `.tmp` preexistente sem destino: `_TEMPORARIO_EXISTE`, `.tmp` intacto, nenhum destino criado, nenhuma alocação restante |
| idem | `.tmp` preexistente com relatório anterior: ambos intactos |
| idem | após remover o `.tmp` manualmente: relatório gerado, nenhum `.tmp` restante |
| integração com o ProjetoApp | cenário da auditoria: `.tmp` ("dados do usuario") + relatório anterior → saída 6, mensagem com o nome e "nenhum arquivo foi alterado"; `.tmp`, relatório anterior e `Testes/exemplo_enunciado.txt` intactos |
| idem | após remover o `.tmp`: saída 0, relatório completo, nenhum `.tmp` |

Eficácia: cópia mutante no diretório temporário da sessão com `"wbx"` → `"wb"` (o código
anterior): `testeRelatorio` com **3 falhas** (as 2 recusas diretas e a recusa pelo app); as 2
verificações de geração após a remoção passam nos dois casos, como esperado.

## 2. A2 — Documentação

`Documentacao/PLANEJAMENTO.md`, seção da Fase 9 reescrita:
- o projeto realista consta como já escolhido e implementado (Fase 7, D77,
  `projeto_rastreamento.txt`); rastreabilidade "Teste 2" → 9A, "Teste 3" → 9A (funcional) e
  9C (medição);
- `Ferramentas/Benchmark.c` (inexistente) substituído pelos nomes reais: `GeradorProjeto.c` e
  as 7 medições `desempenhoGrafo.c`, `desempenhoLeitura.c`, `desempenhoOrdenacao.c`,
  `desempenhoCPM.c`, `desempenhoCaminhosCriticos.c`, `desempenhoRelatorio.c`,
  `desempenhoSimulacao.c`, com os alvos do `Makefile` (observação: a 9A citava
  "8 ferramentas `desempenho*.c`"; são 8 ferramentas em `Ferramentas/`, das quais 7
  `desempenho*.c` e o gerador);
- etapas restantes conforme o novo escopo: 9B (esta), 9C (benchmarks de Kahn e CPM até 100.000
  tarefas, crescimento em relação a V+E, gráfico) e 10 (relatório de 3 a 5 páginas e entrega);
- itens retirados do planejamento obrigatório listados (§5 abaixo).

## 3. S1 — Falha no segundo `rename` no Windows

**Resultado: confirmado; corrigido após autorização (§3.1).**

Código (`5_gravarRelatorioHTML.h`, inalterado nesta parte):
```c
if (codigo == RELATORIO_SUCESSO && rename(temporario, destino) != 0){
    remove(destino);                               /* Windows: rename nao substitui */
    if (rename(temporario, destino) != 0)
        codigo = RELATORIO_ERRO_ESCRITA;
}
if (codigo != RELATORIO_SUCESSO)
    remove(temporario);
```

**Evidência.** Programa de investigação no diretório temporário da sessão (fora do projeto;
nenhum arquivo do projeto alterado), compilado com o código **original** de
`Relatorio/Relatorio.h` e um invólucro de `rename` que observa as chamadas. Relatório
anterior `S1_rel.html` com "RELATORIO ANTERIOR"; projeto `Testes/exemplo_enunciado.txt`.
Saída real:

```text
modo 0 (sem falha):
    rename #1(S1_rel.html.tmp -> S1_rel.html) = -1
    rename #2(S1_rel.html.tmp -> S1_rel.html) = 0
    retorno = 1 (SUCESSO)
    S1_rel.html: existe, 1a linha "<!DOCTYPE html>"
    S1_rel.html.tmp: NAO EXISTE
modo 1 (outro processo segura o .tmp):
    rename #1(S1_rel.html.tmp -> S1_rel.html) = -1
    rename #2(S1_rel.html.tmp -> S1_rel.html) = -1
    retorno = -3 (ERRO_ESCRITA)
    S1_rel.html: NAO EXISTE
    S1_rel.html.tmp: existe, 1a linha "<!DOCTYPE html>"
    (trava liberada) apos liberar: destino NAO EXISTE, .tmp existe
modo 2 (2o rename falha (injecao)):
    rename #1(S1_rel.html.tmp -> S1_rel.html) = -1
    retorno = -3 (ERRO_ESCRITA)
    S1_rel.html: NAO EXISTE
    S1_rel.html.tmp: NAO EXISTE
```

- Modo 0: confirma que, no Windows, o 1º `rename` **sempre** falha quando o destino existe; o
  caminho `remove(destino)` + 2º `rename` é o caminho normal de substituição, não exceção.
- Modo 1 (cenário realista): entre o 1º e o 2º `rename`, outro processo mantém o temporário
  aberto sem `FILE_SHARE_DELETE` (como um antivírus ou indexador que examina o arquivo recém-
  escrito). O destino é removido, o 2º `rename` falha, o `remove(temporario)` também falha: o
  **relatório anterior é perdido** e o novo, completo, fica em `S1_rel.html.tmp`.
- Modo 2 (falha injetada no 2º `rename`, temporário removível): relatório anterior **e** novo
  perdidos.

**Impacto.** Baixo: depende de interferência externa no intervalo entre as duas chamadas.
Não afeta cálculos, a entrada (protegida por identidade) nem os modos de texto. Mas contraria
o item 3 da política documentada ("um relatório anterior com o mesmo nome continua como
estava") e a mensagem do app para `_ESCRITA` ("um relatorio anterior com o mesmo nome nao foi
alterado"), que nesse caso seria **falsa**. Interação com A1: no modo 1 o `.tmp` restante
passa a bloquear a próxima execução (comportamento seguro, com mensagem; o usuário remove).

**Menor correção segura proposta (NÃO aplicada — aguarda aprovação do revisor):** no ramo
`_WIN32`, substituir `remove(destino)` + 2º `rename` por uma única
`MoveFileExA(temporario, destino, MOVEFILE_REPLACE_EXISTING)`; o ramo POSIX continua com
`rename` (que já substitui de forma atômica). Se a chamada falhar, o destino não é tocado.
Verificação isolada (programa à parte no diretório temporário, sem o projeto):

```text
com o .tmp travado: MoveFileExA = 0 (GetLastError 32)
    d.html: "ANTERIOR"
    d.html.tmp: "NOVO"
sem trava: MoveFileExA = 1
    d.html: "NOVO"
    d.html.tmp: NAO EXISTE
```

Tamanho estimado: ~5 linhas em `5_gravarRelatorioHTML.h` (`windows.h` já é incluído no ramo
`_WIN32`), mais 1 verificação no `testeRelatorio` se aprovada. Nenhuma infraestrutura nova de
arquivos.

### 3.1 Correção aplicada (autorizada na revisão)

`Relatorio/Operacoes/5_gravarRelatorioHTML.h`:
```c
#ifdef _WIN32                                          /* substitui numa unica operacao (S1) */
    if (codigo == RELATORIO_SUCESSO && !MoveFileExA(temporario, destino, MOVEFILE_REPLACE_EXISTING))
#else                                                  /* POSIX: rename ja substitui */
    if (codigo == RELATORIO_SUCESSO && rename(temporario, destino) != 0)
#endif
        codigo = RELATORIO_ERRO_ESCRITA;
    if (codigo != RELATORIO_SUCESSO)
        remove(temporario);                            /* so o criado por esta chamada */
```
O destino nunca é removido antes da substituição; comentário da política (item 4) atualizado.

`ProjetoApp.c` — mensagem de `_ESCRITA` no modo `--html` ajustada ao comportamento real: a
anterior dizia "nenhum arquivo parcial foi mantido", o que deixaria de ser verdade se o
temporário próprio não pudesse ser removido (em uso por outro processo). Agora:
"o relatorio HTML NAO foi gerado (um relatorio anterior com o mesmo nome nao foi alterado)" +
"Nenhum arquivo temporario foi mantido." **ou**, se `<saida>.tmp` ainda existir, "O temporario
... criado por esta execucao nao pode ser removido (em uso?); remova-o manualmente." (com A1, um
`.tmp` existente nesse ponto só pode ter sido criado pela própria execução: um preexistente
teria sido recusado antes).

Garantias e como foram comprovadas:

| Garantia | Evidência |
|---|---|
| relatório anterior preservado se a substituição falhar | novo teste: observador de `fclose` (só no `testeRelatorio`, só Windows) trava o temporário sem `FILE_SHARE_DELETE` logo após o fechamento, como outro processo → `_ESCRITA`, destino "ANTIGO" intacto, `.tmp` próprio completo mantido só por estar em uso, nenhuma alocação restante; **mutante** com o código anterior (`remove` + 2º `rename`) **detectado** (1 falha) |
| geração e substituição normal | testes existentes ("HTML existente substituído", app `--html`) e conferência manual: exemplo e rastreamento idênticos byte a byte a `fase7_html/`, também gerando **sobre** um arquivo existente; nenhum `.tmp` restante |
| entrada protegida | código de identificação inalterado; testes existentes aprovados (seção "mesmo arquivo", 9 verificações; app: `--html` sobre a entrada, alias, barra invertida, link físico, temporário = entrada) |
| só temporários da execução removidos | `remove(temporario)` só é alcançado após `fopen("wbx")` bem-sucedido (A1); testes de A1 aprovados |
| mensagem corresponde ao comportamento | novo teste pelo app: destino é um diretório (substituição impossível) → 6, "um relatorio anterior ... nao foi alterado" e "Nenhum arquivo temporario foi mantido", nenhum `build.tmp`. O ramo "temporário não pôde ser removido" foi conferido por inspeção (provocá-lo pelo app exigiria travar o arquivo de outro processo no instante exato) |

## 4. Suíte completa

`mingw32-make clean` + `mingw32-make`, execução **final** após A1 e S1 (saída integral em
`testes_windows_pos_correcao.txt`; a execução intermediária, só com A1 — 11.413 verificações,
0 falhas, 0 avisos — está preservada no fim do mesmo arquivo):

| Item | Resultado |
|---|---|
| programas | 12 |
| verificações | **11.415** (11.408 da 9A + 5 de A1 + 2 de S1; `testeRelatorio` 132 → 139; demais programas com as mesmas contagens) |
| falhas | **0** |
| avisos de compilação | **0** |
| memória (verificador próprio) | o verificador (`Testes/Apoio/ContadorMemoria.h`) está presente em **11 dos 12 programas**, todos com a seção de memória OK, "ainda vivos: 0" onde o contador é impresso e 0 erros; o `testeAssinaturas` só confere assinaturas de funções e **não** o usa (registro corrigido: a 9A dizia "12 programas") |
| projetos gerados | regenerados após o `clean` com MD5 idêntico ao da 9A |
| código de saída do make | 0 (113 s) |

RF1–RF6 continuam atendidos: as seções de cada requisito (matriz em `validacao_requisitos.md`)
passaram com as mesmas contagens; além disso, conferência pontual com o binário final:

| Comando | Resultado |
|---|---|
| `exemplo_enunciado.txt` | 0; T = 11; 4 críticas; A → C → E → F |
| `projeto_rastreamento.txt` | 0; T = 34; 10 críticas; A → B → E → H → L → M → N → P → Q → R |
| `exemplo_enunciado.txt --atraso B 3` | 0; prazo 11 → 11, não mudou |
| `Entradas/ciclo.txt` | 4; `Ciclo: C -> E -> C` |
| `build/projeto_100000.txt --resumo` | 0; T = 378; 56 críticas |
| `build/projeto_100000.txt --atraso T50000 5 --resumo` | 0; prazo 378 → 378 |
| `--html` (exemplo e rastreamento) | idênticos byte a byte a `Testes/Resultados/fase7_html/` |

## 5. Escopo e N6

Retirados do planejamento obrigatório por decisão do revisor (D117; o PDF não os exige):
testes em Linux; validação de portabilidade Windows/Linux; AddressSanitizer;
UndefinedBehaviorSanitizer; Valgrind; testes adicionais de disco cheio; testes adicionais de
pipe fechado.

**N6:** validação complementar **não realizada, dispensada do escopo de entrega**. Não foi
executada e o problema técnico não está resolvido: o verificador próprio continua sem detectar
uso após liberação, estouro de bloco e memória não inicializada (avaliados só por inspeção na
9A). Limitações conhecidas mantidas na documentação (ARQUITETURA §4.9 e §7.1, README): só
Windows/MinGW-UCRT; disco cheio e pipe fechado não testados; HTML de 100k com ~40–47 MB;
escalas aproximadas; unidades de rede (S1 deixou de ser limitação: corrigido).

## 6. Arquivos modificados na Fase 9B

| Arquivo | Motivo | MD5 9A → final |
|---|---|---|
| `Relatorio/Operacoes/5_gravarRelatorioHTML.h` | código: A1 e S1 (autorizados) | `4566788b…` → `8d704987…` |
| `Relatorio/TAD_Relatorio.h` | código: A1 (novo código −8) | `c61735be…` → `fc3bcca9…` |
| `ProjetoApp.c` | código: mensagens de A1 e S1 | `d7e0677f…` → `f51269b7…` |
| `Testes/Unitarios/testeRelatorio.c` | testes de A1 (5) e S1 (2) | `104c717a…` → `642aa9ae…` |
| `Documentacao/PLANEJAMENTO.md`, `Documentacao/ARQUITETURA.md`, `README.md`, `CLAUDE.md` | documentação (A2, decisões, encerramento) | ver `integridade_9B.txt` |
| `Testes/Resultados/Fase9/encerramento_9B.md`, `testes_windows_pos_correcao.txt`, `integridade_9B.txt` | evidências novas | ver `integridade_9B.txt` |

MD5 completos e a conferência de integridade em `integridade_9B.txt` (linha de base final no
fim). `REAPROVEITAMENTO.md` não muda (registra bibliotecas copiadas/adaptadas; `Relatorio/` é
módulo próprio e nenhum arquivo de biblioteca foi tocado).

## 7. Pendências reais

- Nenhuma pendência de correção: A1 e S1 corrigidos; A2 resolvido.
- **9C** (desempenho) e **10** (relatório e entrega): não iniciadas; aguardam autorização.
- N6 e os demais itens de §5 não são pendências: estão fora do escopo por decisão do revisor
  e documentados como não realizados.
