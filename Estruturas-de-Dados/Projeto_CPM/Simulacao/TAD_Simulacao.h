#ifndef SIMULACAO_TAD_H
#define SIMULACAO_TAD_H
/* CRIADO (Projeto CPM, Fase 8 - RF6): simulacao de atraso de UMA tarefa.

   "A tarefa X atrasou k unidades" (PDF, RF6) e modelado como um aumento
   TEMPORARIO da duracao ATUAL da tarefa (D82):
       duracaoSimulada = duracaoAnterior + k,   duracaoAnterior = tarefa->duracao
   (nao e nova duracao absoluta, nem ES imposto, nem mudanca de dependencias).
   duracaoOriginal NUNCA e alterada; ao fim, a duracao volta EXATAMENTE ao
   valor anterior (mesmo que ele seja diferente de duracaoOriginal).

   Responsabilidades (D81): este modulo coordena operacoes ja existentes.
   - NAO executa o Kahn: reutiliza a ordenacao topologica recebida (D85). O
     grafo nao muda (D84), entao a ordem continua valida;
   - NAO reimplementa o CPM: recalcula com calcularCPM num ResultadoCPM
     proprio (D86, D87); o CPM original nao e tocado;
   - NAO reimplementa contagem nem enumeracao: usa contarCaminhosCriticos,
     mostrarCaminhosCriticos e escreverContagemCaminhos (Fase 6);
   - compara os conjuntos de caminhos criticos EXATAMENTE, em O(V + E), sem
     enumerar nem guardar caminhos (D89, D90; prova em 2_).

   Contrato da Fase 6 (resultados compativeis com as duracoes ATIVAS):
   - contagem/enumeracao com o CPM original: so com a duracao ANTERIOR ativa;
   - contagem/enumeracao com o CPM simulado: so com a duracao SIMULADA ativa.
   simularAtraso conta os caminhos "antes" com a duracao anterior ativa,
   aplica o atraso, recalcula e conta os "depois", e restaura a duracao em
   QUALQUER saida (D88). As comparacoes (2_, 3_) so leem os dois vetores de
   tempos e o grafo: nao dependem da duracao ativa. mostrarSimulacao, para
   listar os caminhos "depois", reativa a duracao simulada SOMENTE durante
   essa listagem e a restaura logo em seguida (tambem em erro).

   Propriedade e validade do ResultadoSimulacao:
   - a struct pertence a quem a declarou (ex.: variavel local);
   - o vetor cpmSimulado.tempos pertence ao resultado: liberado por
     liberarResultadoSimulacao (que nao toca no projeto, na ordenacao nem no
     CPM original);
   - "vertice" aponta para um vertice DO GRAFO (nao e dono): o resultado so
     pode ser lido enquanto o projeto existir;
   - o resultado guarda numeros e o CPM simulado: e um registro HISTORICO,
     valido enquanto o projeto, a ordenacao e o CPM original nao mudarem;
   - em erro: resultado vazio (vertice NULL, numeros 0, cpmSimulado vazio),
     nada alocado, duracao restaurada;
   - chamadas sucessivas: simularAtraso sobrescreve o resultado SEM libera-lo
     (mesmo padrao de calcularCPM): chame liberarResultadoSimulacao antes de
     reutilizar a variavel. Como a duracao e sempre restaurada, simulacoes
     sucessivas NAO acumulam atrasos (D83). */

#include <stdio.h>

/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
typedef struct comparacaoCriticas   ComparacaoCriticas;
typedef ComparacaoCriticas*         pComparacaoCriticas;

typedef struct resultadoSimulacao   ResultadoSimulacao;
typedef ResultadoSimulacao*         pResultadoSimulacao;

/* codigos de retorno */
#define SIMULACAO_SUCESSO                     1
#define SIMULACAO_ERRO_MEMORIA               -1
#define SIMULACAO_ERRO_PARAMETRO             -2   /* ponteiro NULL, resultados de tamanhos
                                                     diferentes, projeto fora do estado esperado */
#define SIMULACAO_ERRO_TAREFA_INEXISTENTE    -3
#define SIMULACAO_ERRO_ATRASO_INVALIDO       -4   /* texto vazio, nao inteiro, decimal, "3abc" */
#define SIMULACAO_ERRO_ATRASO_NEGATIVO       -5
#define SIMULACAO_ERRO_ATRASO_EXCEDIDO       -6   /* atraso (texto) maior que INT_MAX */
#define SIMULACAO_ERRO_DURACAO_EXCEDIDA      -7   /* duracao anterior + atraso > INT_MAX */
#define SIMULACAO_ERRO_ORDENACAO_INCOMPLETA  -8   /* parcial, com ciclo ou de outro tamanho */
#define SIMULACAO_ERRO_ORDENACAO_INVALIDA    -9   /* indice, pertencimento ou dependencia */
#define SIMULACAO_ERRO_CPM_INCOMPATIVEL     -10   /* CPM original vazio, de outro tamanho,
                                                     desatualizado (EF - ES != duracao atual) */
#define SIMULACAO_ERRO_CALCULO              -11   /* erro inesperado do CPM/contagem no cenario
                                                     simulado, ou prazo simulado < anterior */
#define SIMULACAO_ERRO_ESCRITA              -12   /* falha de escrita: apresentacao incompleta */
#define SIMULACAO_ERRO_CAMINHOS             -13   /* caminhos listados != contados */

/* a partir deste numero de caminhos (ou com overflow) a apresentacao
   completa avisa ANTES de listar (mesmo criterio da Fase 6, D64) */
#define SIMULACAO_AVISO_CAMINHOS        100000ULL

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/

/* resultado vazio (sem liberar nada) */
void iniciarResultadoSimulacao(pResultadoSimulacao);

/* Converte o texto do atraso (linha de comando) validando o texto INTEIRO,
   com a mesma regra das duracoes do arquivo (converterDuracao, Fase 3, D12):
   [+|-]digitos; "+3", "007", "-0" aceitos; "", "3.5", "3abc", " 3", "-" ->
   SIMULACAO_ERRO_ATRASO_INVALIDO; negativo -> SIMULACAO_ERRO_ATRASO_NEGATIVO;
   > INT_MAX -> SIMULACAO_ERRO_ATRASO_EXCEDIDO. Sem atoi. O(tamanho). */
int  converterAtrasoSimulacao(const char *texto, int *atraso);

/* Confere tudo ANTES de qualquer modificacao (nao altera nada):
   ponteiros; ordenacao completa, do projeto e coerente (validarOrdenacaoCPM);
   CPM original compativel com as duracoes ATUAIS (validarEntradasCaminhosCPM,
   Fase 6); tarefa existente (tabela hash, O(1) esperado); atraso >= 0;
   duracao + atraso <= INT_MAX (conferido SEM somar: atraso > INT_MAX - d).
   Em sucesso *vertice recebe o vertice da tarefa; em erro, NULL. O(V + E). */
int  validarSimulacao(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *cpmOriginal,
                      const char *id, int atraso, pVertice *vertice);

/* RF6: simula o atraso (uma tarefa por operacao, D83) e preenche o
   resultado: prazos, aumento, CPM simulado (vetor proprio), contagens antes
   e depois, mudanca EXATA do conjunto de caminhos criticos e mudancas das
   tarefas criticas. A duracao da tarefa e restaurada em todas as saidas.
   Retornos: SIMULACAO_SUCESSO ou os erros acima (resultado vazio).
   Complexidade: O(V + E) (sem enumeracao); memoria auxiliar O(V). */
int  simularAtraso(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *cpmOriginal,
                   const char *id, int atraso, pResultadoSimulacao);

/* Comparacao EXATA dos conjuntos de caminhos criticos de dois resultados do
   MESMO projeto (mesmo DAG): 1 = mudaram, 0 = iguais,
   SIMULACAO_ERRO_PARAMETRO se algum resultado for NULL/vazio/de outro
   tamanho. Compara, por vertice, critica/inicio/fim e, por aresta,
   arestaCritica. O(V + E), memoria O(1). Ver a prova em 2_. */
int  compararCaminhosCriticos(pDProjeto, const ResultadoCPM *antes, const ResultadoCPM *depois);

/* Contagens de tarefas criticas antes/depois, que permaneceram, se tornaram
   ou deixaram de ser criticas (folga == 0), e de tarefas com algum tempo
   diferente. O(V) pelos indices dos vetores; memoria O(1). */
int  compararTarefasCriticas(const ResultadoCPM *antes, const ResultadoCPM *depois,
                             pComparacaoCriticas);

/* Apresentacao (texto). listarCaminhos = 1: modo completo (tempos alterados,
   TODOS os caminhos antes e depois, ids das tarefas que mudaram de
   classificacao); 0: modo resumo (so contagens e totais, sem enumerar).
   Pre-condicao conferida: a duracao ATIVA da tarefa e a anterior (o projeto
   esta no planejamento original). Retornos: SIMULACAO_SUCESSO,
   SIMULACAO_ERRO_ESCRITA, SIMULACAO_ERRO_MEMORIA, SIMULACAO_ERRO_CAMINHOS,
   SIMULACAO_ERRO_PARAMETRO, SIMULACAO_ERRO_CALCULO. Em todos os retornos a
   duracao anterior esta ativa ao sair. */
int  mostrarSimulacao(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *cpmOriginal,
                      const ResultadoSimulacao *, int listarCaminhos, FILE *);

/* libera o CPM simulado e deixa o resultado vazio; aceita NULL e repeticao */
void liberarResultadoSimulacao(pResultadoSimulacao);

/* uso interno: traduz um codigo CPM_* para SIMULACAO_* */
int  codigoSimulacaoCPM(int codigoCPM);

#endif
