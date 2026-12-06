#ifndef FILA_TAD_H
#define FILA_TAD_H
/* ADAPTADO (Projeto CPM): enfileirarInfo retorna int (1 = enfileirou,
   0 = falha); nova operacao destruirFila. */

/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
/* descritor da fila */
typedef struct dFila  DFila;
typedef DFila*        pDFila;

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/
pDFila   criarFila        ();
int      enfileirarInfo   (pDFila, void *);
void*    desenfileirarInfo(pDFila);
int      filaVazia        (pDFila);   /* retorna a quantidade (0 = vazia) */
void     destruirFila     (pDFila);   /* libera nohs e descritor, nao as infos */

#endif
