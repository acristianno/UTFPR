#ifndef RELATORIO_TAD_H
#define RELATORIO_TAD_H
/* CRIADO (Projeto CPM, Fase 7 - RF4 e RF5): apresentacao dos resultados.

   Responsabilidades (D67): este modulo SO apresenta. Ele recebe o projeto,
   a ordenacao topologica (Kahn, biblioteca de grafo) e o ResultadoCPM ja
   calculados; nao executa o Kahn, nao recalcula o CPM, nao altera tarefas,
   duracoes, grafo, ordenacao nem resultados. Os caminhos criticos sao
   contados/enumerados pelas operacoes da Fase 6 (D76): nenhuma DFS nova.

   - Ordenacao por ES (D68-D70): registros auxiliares {vertice, ES,
     posicao topologica} num Heap Binario minimo (Bibliotecas/Heap, D69),
     construido em O(V) e esvaziado em O(V log V). Desempate pela posicao
     na ordenacao topologica (deterministico e coerente com a precedencia,
     inclusive entre tarefas de duracao zero com o mesmo ES). O resultado
     e um vetor NOVO de ponteiros para os vertices (OrdemRelatorio); a
     ordenacao topologica recebida nao e modificada.
   - O mesmo vetor ordenado e usado pela tabela, pelo Gantt em texto e pelo
     HTML/SVG (nenhuma ordenacao repetida).

   Propriedade:
   - OrdemRelatorio (struct): de quem a declarou; o vetor "vertices" e DONO
     (liberado por liberarOrdemRelatorio) e aponta para vertices DO GRAFO
     (nao os libera). Libere antes de destruir o projeto, ou ao menos nao
     leia os vertices depois.
   - estruturas temporarias (registros, vetor do heap, descritor do heap):
     alocadas e liberadas dentro de ordenarTarefasES, em todos os retornos. */

#include <stdio.h>

/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
typedef struct itemOrdenacaoRelatorio  ItemOrdenacaoRelatorio;
typedef ItemOrdenacaoRelatorio*        pItemOrdenacaoRelatorio;

typedef struct ordemRelatorio          OrdemRelatorio;
typedef OrdemRelatorio*                pOrdemRelatorio;

/* contexto da escrita do HTML (uso interno de 4_) */
typedef struct saidaHTML               SaidaHTML;
typedef SaidaHTML*                     pSaidaHTML;

/* codigos de retorno */
#define RELATORIO_SUCESSO              1
#define RELATORIO_ERRO_MEMORIA        -1
#define RELATORIO_ERRO_PARAMETRO      -2   /* NULL, ordenacao/CPM/ordem de tamanhos diferentes,
                                              vertice NULL ou indice fora do intervalo */
#define RELATORIO_ERRO_ESCRITA        -3   /* falha de escrita/fflush/fclose: saida incompleta */
#define RELATORIO_ERRO_ENTRADAS       -4   /* as operacoes de caminhos (Fase 6) recusaram
                                              ordenacao/CPM (validarEntradasCaminhosCPM) */
#define RELATORIO_ERRO_MESMO_ARQUIVO  -5   /* destino do HTML (ou seu temporario) e o arquivo
                                              de entrada */
#define RELATORIO_ERRO_ABERTURA       -6   /* nao foi possivel criar o arquivo de saida */
#define RELATORIO_ERRO_CAMINHOS       -7   /* caminhos listados != contados (incoerencia) */
#define RELATORIO_ERRO_TEMPORARIO_EXISTE -8 /* "<destino>.tmp" ja existe: nada foi alterado
                                              (Fase 9B, achado A1) */

/* largura maxima do Gantt em texto (colunas para o intervalo [0, T)) */
#define GANTT_TEXTO_LARGURA_MAXIMA   80
/* largura da escala temporal do SVG, em pixels */
#define GANTT_SVG_LARGURA           1000
/* tarefas por bloco <svg> (projetos grandes: varios blocos, mesma escala) */
#define GANTT_SVG_TAREFAS_POR_BLOCO  500
/* a partir de quantos caminhos se avisa, ANTES de listar, que a saida sera grande */
#define RELATORIO_AVISO_CAMINHOS     100000ULL

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/

/* 1_ ordenacao por ES (D68-D70) ------------------------------------------ */
/* Comparacao dos registros: ES crescente; empate: posicao topologica
   crescente. So comparacoes relacionais (sem subtracao: sem overflow). */
int  compararItensRelatorio (void *, void *);
/* preenche itens[i] = {ordem[i], tempos[ordem[i]->indice].ES, i}; O(V).
   RELATORIO_ERRO_PARAMETRO se algum vertice for NULL ou tiver indice fora
   de 0..V-1 (nada mais e conferido: pre-condicao, ver ordenarTarefasES) */
int  prepararItensRelatorio (const ResultadoOrdenacao *, const ResultadoCPM *, pItemOrdenacaoRelatorio itens);
/* Ordena as tarefas por ES (Heap minimo: build-heap O(V) + V extracoes
   O(log V) = O(V log V); memoria auxiliar O(V)). Pre-condicoes (contrato
   D63, as mesmas das operacoes de caminhos): ordenacao completa produzida
   por ordenacaoTopologica e cpm produzido por calcularCPM, ambos para ESTE
   projeto e sem alteracoes depois. Conferido aqui (O(V)): ponteiros,
   ordenacao completa e sem ciclo, tamanhos iguais (V do projeto, da
   ordenacao e do CPM), vertices nao NULL e indices em 0..V-1. A validacao
   completa (O(V+E)) e feita por contarCaminhosCriticos, que o programa
   chama antes. Sucesso: ordem com os V vertices. Erro: ordem vazia, nada
   alocado. Nada recebido e alterado. */
int  ordenarTarefasES       (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *, pOrdemRelatorio);
void iniciarOrdemRelatorio  (pOrdemRelatorio);   /* uso interno: vazia */
void liberarOrdemRelatorio  (pOrdemRelatorio);   /* so o vetor; aceita NULL e repeticao */

/* 2_ relatorio definitivo em texto (RF4) --------------------------------- */
/* tabela: Tarefa ES EF LS LF Folga Critica (como no enunciado) + Duracao e
   Descricao, na ordem do OrdemRelatorio */
int  mostrarTabelaRelatorio (pDProjeto, const ResultadoCPM *, const OrdemRelatorio *, FILE *);
/* relatorio completo: cabecalho, tabela, totais e TODOS os caminhos
   criticos (enumeracao da Fase 6, uma unica vez; aviso previo se a
   contagem for >= RELATORIO_AVISO_CAMINHOS ou houver overflow).
   "contagem": resultado de contarCaminhosCriticos para os mesmos dados.
   "listados" (pode ser NULL): caminhos enviados a saida. */
int  mostrarRelatorio       (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                             const OrdemRelatorio *, const ContagemCaminhos *contagem,
                             FILE *, pContagemCaminhos listados);

/* 3_ Gantt em texto (RF5) -------------------------------------------------- */
/* floor(t * largura / total) exato, sem overflow (0 <= t <= total);
   com arredondarCima = 1 devolve o teto. total <= 0 -> 0. O(log largura). */
int  escalarTempoRelatorio  (long long t, long long total, int largura, int arredondarCima);
int  mostrarGanttTexto      (pDProjeto, const ResultadoCPM *, const OrdemRelatorio *, FILE *);

/* 4_ HTML com Gantt em SVG (RF5) ------------------------------------------ */
int  textoUTF8Valido        (const char *);
int  escreverTextoHTML      (pSaidaHTML, const char *);   /* escape + codificacao (4_2) */
int  gerarGanttSVG          (pSaidaHTML, const ResultadoCPM *, const OrdemRelatorio *);
int  gerarRelatorioHTML     (FILE *, pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                             const OrdemRelatorio *, const ContagemCaminhos *contagem,
                             const char *titulo, pContagemCaminhos listados);

/* 5_ gravacao segura do HTML em arquivo ------------------------------------ */
/* 1 = mesmo arquivo, 0 = nao (ou nao foi possivel identificar: ver 5_) */
int  mesmoArquivoRelatorio  (const char *, const char *);
int  gravarRelatorioHTML    (const char *destino, const char *entrada, pDProjeto,
                             const ResultadoOrdenacao *, const ResultadoCPM *,
                             const OrdemRelatorio *, const ContagemCaminhos *contagem,
                             pContagemCaminhos listados);

#endif
