#ifndef PROJETO_TAD_H
#define PROJETO_TAD_H
/* CRIADO (Projeto CPM, Fase 3): TAD Projeto (tarefas + grafo de dependencias).

   Modelo: cada tarefa e um vertice do grafo (Bibliotecas/Cap6) e a aresta
   u -> v significa "u precisa terminar antes de v comecar". O grafo continua
   generico: o id de cada vertice e um ponteiro para a Tarefa (void*), e so
   este modulo sabe disso (funcoes comparaVerticeTarefa / hashVerticeTarefa).

   Propriedade dos ponteiros (quem libera o que):
   - DProjeto e DONO do grafo;
   - o grafo e DONO dos vertices (listaVertices) e, por meio de
     destruirGrafo(grafo, liberarTarefa), libera tambem as Tarefas;
   - cada Tarefa e DONA das suas strings id e descricao;
   - a tabela hash do grafo, as listas de sucessores e de predecessores so
     guardam referencias.
   Quantidades nao sao duplicadas: tarefas = vertices do grafo,
   dependencias = arestas do grafo (consulta O(1)). */

#include <stdio.h>

/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
typedef struct tarefa     Tarefa;
typedef Tarefa*           pTarefa;

typedef struct dProjeto   DProjeto;
typedef DProjeto*         pDProjeto;

typedef struct resultadoLeitura  ResultadoLeitura;
typedef ResultadoLeitura*        pResultadoLeitura;

/* codigos de retorno de incluirTarefa, incluirDependencia e da leitura */
#define PROJETO_SUCESSO                    1
#define PROJETO_AVISO_DEPENDENCIA_REPETIDA 2   /* aresta ja existia: ignorada */
#define PROJETO_ERRO_MEMORIA              -1
#define PROJETO_ERRO_ARQUIVO              -2   /* inexistente / sem permissao */
#define PROJETO_ERRO_ARQUIVO_VAZIO        -3   /* nenhuma tarefa (so comentarios) */
#define PROJETO_ERRO_CAMPOS               -4   /* quantidade de campos != 4 */
#define PROJETO_ERRO_ID_VAZIO             -5
#define PROJETO_ERRO_ID_INVALIDO          -6   /* espaco, virgula ou controle */
#define PROJETO_ERRO_DESCRICAO_VAZIA      -7
#define PROJETO_ERRO_DURACAO_INVALIDA     -8   /* vazia ou nao numerica */
#define PROJETO_ERRO_DURACAO_NEGATIVA     -9
#define PROJETO_ERRO_DURACAO_EXCEDIDA    -10   /* maior que INT_MAX */
#define PROJETO_ERRO_ID_DUPLICADO        -11
#define PROJETO_ERRO_DEPENDENCIA_VAZIA   -12   /* ex.: "A,,B" ou "A," */
#define PROJETO_ERRO_DEPENDENCIA_INEXISTENTE -13
#define PROJETO_ERRO_TAREFA_INEXISTENTE  -14   /* incluirDependencia com id desconhecido */
#define PROJETO_ERRO_ARQUIVO_INVALIDO    -15   /* byte nulo: arquivo binario ou UTF-16 */

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/
pDProjeto criarProjeto       (void);
void      destruirProjeto    (pDProjeto);

/* funcoes passadas ao grafo (recebem VERTICES, convencao do Cap6) */
int           comparaVerticeTarefa(void *, void *);
unsigned long hashVerticeTarefa   (void *);
void          liberarTarefa       (void *);

/* id e descricao sao COPIADOS; retorna PROJETO_SUCESSO, PROJETO_ERRO_ID_DUPLICADO
   ou PROJETO_ERRO_MEMORIA,
   ou PROJETO_ERRO_DURACAO_NEGATIVA se duracao < 0 (o projeto fica como estava) */
int       incluirTarefa      (pDProjeto, const char *id, const char *descricao, int duracao);
/* aresta idAnterior -> idPosterior; retorna PROJETO_SUCESSO,
   PROJETO_AVISO_DEPENDENCIA_REPETIDA, PROJETO_ERRO_TAREFA_INEXISTENTE ou
   PROJETO_ERRO_MEMORIA */
int       incluirDependencia (pDProjeto, const char *idAnterior, const char *idPosterior);

/* RF1: le o arquivo; devolve NULL em erro (nada fica alocado) e preenche
   o resultado; avisos (dependencias repetidas) vao para "avisos" se != NULL */
pDProjeto lerProjeto         (const char *caminho, pResultadoLeitura, FILE *avisos);

pTarefa   buscarTarefa       (pDProjeto, const char *id);
pVertice  buscarVerticeTarefa(pDProjeto, const char *id);

int       quantidadeTarefas      (pDProjeto);
int       quantidadeDependencias (pDProjeto);

void      mostrarProjeto     (pDProjeto, FILE *);

/* Fase 4: imprime os ids das tarefas de um vetor de vertices devolvido pela
   biblioteca de grafo (ordem ou ciclo), separados por " -> "; limite > 0
   abrevia sequencias longas (modo --resumo) */
void      mostrarSequenciaTarefas(pVertice *vertices, int quantidade, int limite, FILE *);

#endif
