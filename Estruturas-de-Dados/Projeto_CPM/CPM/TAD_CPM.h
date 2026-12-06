#ifndef CPM_TAD_H
#define CPM_TAD_H
/* CRIADO (Projeto CPM, Fase 5 - RF3, parte 1): TAD do calculo do CPM.
   Fase 6 (RF3, parte 2): caminhos criticos - tipos ContagemCaminhos,
   QuadroDFS, ImpressaoCaminhos e ProcessarCaminho, codigos e operacoes no
   fim deste arquivo.

   O CPM fica FORA da biblioteca de grafo (requisito do PDF, D31). Ele
   recebe um projeto (modulo Projeto) e uma ordenacao topologica COMPLETA ja
   calculada pela biblioteca (ordenacaoTopologica, Kahn) e devolve, num
   ResultadoCPM, ES, EF, LS, LF e folga de cada tarefa e a duracao total.

   - Os tempos ficam num vetor indexado por vertice->indice (D32); nada e
     gravado nas Tarefas, nos Vertices nem na ordenacao (D35).
   - Tempos, folgas e duracao total em long long (D13, D33); a duracao de
     cada tarefa continua int (campo "duracao", a duracao ATUAL).
   - Tarefa critica <=> folga == 0: nao ha campo booleano (D36).
   - Varios ResultadoCPM podem coexistir sobre o mesmo projeto (D38).

   Propriedade e validade:
   - a struct ResultadoCPM pertence a quem a declarou (ex.: variavel local);
   - o vetor "tempos" pertence ao resultado e e liberado por
     liberarResultadoCPM (que NAO toca no projeto, nas tarefas, no grafo nem
     na ordenacao);
   - o resultado guarda apenas numeros: continua legivel mesmo depois de
     liberar a ordenacao, mas so descreve o projeto enquanto ele nao mudar
     (nova tarefa, nova dependencia ou nova duracao exigem recalcular). */

#include <stdio.h>

/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
typedef struct temposTarefa  TemposTarefa;
typedef TemposTarefa*        pTemposTarefa;

typedef struct resultadoCPM  ResultadoCPM;
typedef ResultadoCPM*        pResultadoCPM;

/* codigos de retorno */
#define CPM_SUCESSO                     1
#define CPM_ERRO_MEMORIA               -1
#define CPM_ERRO_PARAMETRO             -2   /* ponteiro NULL / vertice ou id invalido */
#define CPM_ERRO_ORDENACAO_INCOMPLETA  -3   /* parcial, com ciclo ou de outro tamanho */
#define CPM_ERRO_ORDENACAO_INVALIDA    -4   /* indice invalido/repetido, vertice de outro
                                               projeto ou dependencia desrespeitada */
#define CPM_ERRO_DURACAO_INVALIDA      -5   /* duracao atual negativa */
#define CPM_ERRO_OVERFLOW              -6   /* soma excederia LLONG_MAX (ver 1_2) */

/* Fase 6 (caminhos criticos, RF3 parte 2) */
#define CPM_ERRO_RESULTADO_INCOMPATIVEL -7  /* ResultadoCPM vazio, de outro tamanho, desatualizado
                                               (EF - ES != duracao atual) ou incoerente */
#define CPM_ERRO_PROCESSAMENTO         -8   /* a funcao de processamento devolveu erro */
#define CPM_ENUMERACAO_INTERROMPIDA     2   /* a funcao de processamento pediu para parar:
                                               NAO e sucesso (a enumeracao ficou incompleta) */

/* retornos da funcao de processamento de caminhos (ProcessarCaminho) */
#define CPM_CAMINHO_CONTINUAR           1   /* continue enumerando */
#define CPM_CAMINHO_INTERROMPER         0   /* pare voluntariamente */
#define CPM_CAMINHO_ERRO               -1   /* erro (qualquer outro valor tambem e erro) */

/*------------------------------------------*/
/* tipos da Fase 6                          */
/*------------------------------------------*/
/* quantidade de caminhos com controle de overflow (struct em 0_structs.h) */
typedef struct contagemCaminhos   ContagemCaminhos;
typedef ContagemCaminhos*         pContagemCaminhos;

/* quadro da DFS iterativa da enumeracao (uso interno de 7_) */
typedef struct quadroDFS          QuadroDFS;
typedef QuadroDFS*                pQuadroDFS;

/* contexto da impressao de caminhos (uso interno de 8_) */
typedef struct impressaoCaminhos  ImpressaoCaminhos;
typedef ImpressaoCaminhos*        pImpressaoCaminhos;

/* Funcao chamada pela enumeracao para CADA caminho critico completo (D55).
   - caminho[0..quantidade-1]: vertices do caminho, do inicio ao fim;
   - o VETOR E REUTILIZADO pelo enumerador: so vale durante a chamada. Para
     guardar o caminho, copie-o; nunca guarde o endereco do vetor;
   - a funcao nao deve alterar o caminho, o grafo, as tarefas (inclusive as
     duracoes), a ordenacao nem o ResultadoCPM;
   - retorna CPM_CAMINHO_CONTINUAR, CPM_CAMINHO_INTERROMPER ou
     CPM_CAMINHO_ERRO (qualquer outro valor e tratado como erro). */
typedef int (*ProcessarCaminho)(pVertice const *caminho, int quantidade, void *contexto);

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/

/* CPM completo: valida a ordenacao, passada de ida, de volta e folgas.
   Sucesso: resultado com os V tempos e a duracao total.
   Erro: resultado vazio (tempos NULL, quantidades 0) e nada alocado. */
int  calcularCPM          (pDProjeto, const ResultadoOrdenacao *, pResultadoCPM);

/* Etapas do calcularCPM, publicas SO para testes e medicao separada (D43).
   O programa principal usa apenas calcularCPM, que as coordena na ordem
   abaixo. Chamadas isoladas nao conferem as pre-condicoes:
   - validarOrdenacaoCPM: projeto e ordenacao quaisquer (confere tudo em
     O(V + E), sem refazer o Kahn); nao altera nada;
   - calcularIdaCPM: ordenacao ja aprovada por validarOrdenacaoCPM para ESTE
     projeto, sem alteracoes no projeto depois disso; resultado->tempos
     alocado com resultado->quantidadeTarefas == V posicoes;
   - calcularVoltaCPM: as mesmas, e calcularIdaCPM concluida com sucesso no
     mesmo resultado (usa duracaoTotal e EF);
   - calcularFolgasCPM: ida e volta concluidas no mesmo resultado.
   Overflow (D41): a ida confere ES > LLONG_MAX - d antes de somar
   (CPM_ERRO_OVERFLOW). Com os tipos atuais isso e inalcancavel: um caminho
   tem no maximo V <= INT_MAX tarefas de duracao <= INT_MAX, entao
   EF <= INT_MAX * INT_MAX < 2^62 < LLONG_MAX. A verificacao e mantida como
   protecao caso os tipos ou limites mudem. */
int  validarOrdenacaoCPM  (pDProjeto, const ResultadoOrdenacao *);
int  calcularIdaCPM       (const ResultadoOrdenacao *, pResultadoCPM);
void calcularVoltaCPM     (const ResultadoOrdenacao *, pResultadoCPM);
void calcularFolgasCPM    (pResultadoCPM);
void iniciarResultadoCPM  (pResultadoCPM);           /* uso interno: resultado vazio */

/* Consultas O(1) (por id: O(1) esperado, tabela hash); NULL se invalido.
   Validade (D46): os indices do resultado so valem para o projeto do
   calculo; nunca consulte com vertices de outro projeto (so o intervalo do
   indice e conferido). Os tempos refletem as duracoes do momento do calculo:
   mudar uma duracao nao atualiza o resultado (recalcule). */
const TemposTarefa* buscarTemposVertice(const ResultadoCPM *, pVertice);
const TemposTarefa* buscarTemposTarefa (pDProjeto, const ResultadoCPM *, const char *id);
/* 1 = critica (folga 0), 0 = nao critica, CPM_ERRO_PARAMETRO = invalido
   (compare com == 1) */
int  verticeCritico       (const ResultadoCPM *, pVertice);
int  tarefaCritica        (pDProjeto, const ResultadoCPM *, const char *id);
int  contarTarefasCriticas(const ResultadoCPM *);    /* O(V); CPM_ERRO_PARAMETRO se vazio */

/* libera so o vetor de tempos; resultado vazio; aceita NULL e chamadas repetidas */
void liberarResultadoCPM  (pResultadoCPM);

/* tabela preliminar, na ordem de declaracao (D44, aprovada temporariamente;
   o relatorio definitivo do RF4, ordenado por ES, e da Fase 7) */
int  mostrarTabelaCPM     (pDProjeto, const ResultadoCPM *, FILE *);

/*------------------------------------------*/
/* caminhos criticos (Fase 6, RF3 parte 2)  */
/*------------------------------------------*/
/* Pre-condicoes comuns (o que NAO pode ser conferido automaticamente):
   - cpm foi calculado por calcularCPM sobre ESTE projeto (os indices so
     valem para o projeto do calculo, D46) e o projeto nao mudou depois.
   O que E conferido em tempo de execucao (validarEntradasCaminhosCPM, O(V+E)):
   - ponteiros nao NULL; ordenacao completa, do projeto e coerente com as
     arestas (validarOrdenacaoCPM, a mesma da Fase 5; o Kahn NAO e refeito);
   - cpm nao vazio, com V posicoes, e para cada tarefa: 0 <= ES <= EF <= LF <=
     duracaoTotal, EF - ES == duracao ATUAL (detecta duracao alterada depois
     do calculo), folga == LS - ES >= 0.
   Um cpm de OUTRO projeto com o mesmo V e as mesmas duracoes por indice
   passaria nessas verificacoes: isso continua sendo pre-condicao. */

/* Predicados O(1) (D49). 1 = sim, 0 = nao, CPM_ERRO_PARAMETRO se cpm vazio,
   vertice NULL ou indice fora do resultado (compare com == 1).
   arestaCritica(cpm, u, v): PRE-CONDICAO: u -> v e uma aresta EXISTENTE do
   grafo (nao e conferido: o resultado so diz se u e v sao criticas e
   EF(u) == ES(v)). Nos percursos das listas de sucessores isso e garantido. */
int  arestaCritica          (const ResultadoCPM *, pVertice origem, pVertice destino);
int  inicioCaminhoCritico   (const ResultadoCPM *, pVertice);  /* sem predecessores, folga 0, ES 0 */
int  fimCaminhoCritico      (const ResultadoCPM *, pVertice);  /* sem sucessores, folga 0, EF = total */
int  validarEntradasCaminhosCPM(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *);

/* contagem com saturacao e indicacao de overflow (D56) */
void iniciarContagemCaminhos   (pContagemCaminhos);                 /* 0, sem overflow */
void somarContagemCaminhos     (pContagemCaminhos, const ContagemCaminhos *);
void incrementarContagemCaminhos(pContagemCaminhos);

/* Contagem por programacao dinamica sobre a ordenacao recebida (D52), sem
   enumerar. O(V + E), memoria O(V). Retorno CPM_SUCESSO ou erro (contagem
   zerada). */
int  contarCaminhosCriticos (pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                             pContagemCaminhos);

/* Enumeracao por DFS iterativa (D50), chamando "processar" para cada
   caminho (D55), sem guardar os caminhos (D54). "processados" (pode ser
   NULL) recebe quantos caminhos foram entregues a funcao, inclusive o que
   pediu interrupcao ou deu erro. Retornos: CPM_SUCESSO (todos enumerados),
   CPM_ENUMERACAO_INTERROMPIDA, CPM_ERRO_PROCESSAMENTO, CPM_ERRO_MEMORIA
   (antes de qualquer caminho), CPM_ERRO_RESULTADO_INCOMPATIVEL e os erros
   de validacao. */
int  enumerarCaminhosCriticos(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                              ProcessarCaminho processar, void *contexto,
                              pContagemCaminhos processados);

/* Apresentacao (8_): "Caminho N: A -> C -> E -> F", um por linha. */
int  imprimirCaminhoCritico (pVertice const *caminho, int quantidade, void *contexto);
int  mostrarCaminhosCriticos(pDProjeto, const ResultadoOrdenacao *, const ResultadoCPM *,
                             FILE *, pContagemCaminhos impressos);
int  escreverContagemCaminhos(FILE *, const ContagemCaminhos *);

#endif
