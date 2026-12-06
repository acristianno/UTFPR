/* ADAPTADO (Projeto CPM): guard corrigido (LISTA__TAD_H -> LISTA_TAD_H);
   prototipo incluirInfoNoMeio renomeado para incluirInfoMeio (nome real da
   implementacao; a divergencia causava erro de compilacao no GCC 14);
   operacoes de inclusao passam a retornar int (1 = incluiu, 0 = falha de
   alocacao ou lista inexistente); acrescentado prototipo de excluirInfoPos.
   Correcoes complementares: nova operacao duplicarListaInfo (copia com
   liberacao das copias em caso de falha). */
#ifndef LISTA_TAD_H
#define LISTA_TAD_H
/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
typedef struct noh  Noh;
typedef Noh*        pNoh;

/* descritor da lista */
typedef struct dLista  DLista;
typedef DLista*        pDLista;

/* 3 tipos que representam ponteiros para funcao */
typedef int   (*FuncaoComparacao)(void *, void *);
typedef void  (*FuncaoImpressao) (void *);
typedef void* (*FuncaoAlocacao)  (void *);
typedef void  (*FuncaoLiberacao)  (void *);

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/
pDLista  criarLista           ();
pDLista  criarListaComTamanho (int); // cria uma lista com N nós vazios


int      incluirInfo        (pDLista, void *);
int      incluirInfoInicio  (pDLista, void *);
int      incluirInfoMeio    (pDLista, void *, int);
int      incluirInfoOrdenada(pDLista, void *, FuncaoComparacao);

int      excluirInfo      (pDLista, void *, FuncaoComparacao);
void*    excluirInfoPos   (pDLista, int);
//int      excluirInfoEx3   (pDLista, void *, FuncaoComparacao, FuncaoLiberacao);

int      contemInfo       (pDLista, void *, FuncaoComparacao);
void     imprimirLista    (pDLista, FuncaoImpressao);

void     destruirLista        (pDLista);
void     destruirListaNormal  (pDLista);
void     destruirListaInfo    (pDLista, FuncaoLiberacao);

pDLista  duplicarLista    (pDLista, FuncaoAlocacao);
pDLista  duplicarListaInfo(pDLista, FuncaoAlocacao, FuncaoLiberacao);

/* o parametro int estabelece a posicao da lista onde a divisao deve acontecer */
pDLista  dividirLista     (pDLista, int);

pDLista  unirListas     (pDLista, pDLista, FuncaoComparacao);

void*    buscarNohInfo    (pDLista, void*, FuncaoComparacao);
void*    buscarInfoPos    (pDLista, int);

#endif

