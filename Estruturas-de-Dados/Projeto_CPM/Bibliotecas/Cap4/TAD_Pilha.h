#ifndef PILHA_TAD_H
#define PILHA_TAD_H
/* ADAPTADO (Projeto CPM): empilharInfo retorna int (1 = empilhou,
   0 = falha); nova operacao destruirPilha. */
/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
/* descritor da pilha */
typedef struct dPilha  DPilha;
typedef DPilha*        pDPilha;

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/
pDPilha  criarPilha     ();
int      empilharInfo   (pDPilha, void *);
void*    desempilharInfo(pDPilha);
int      pilhaVazia     (pDPilha);   /* retorna a quantidade (0 = vazia) */
void     destruirPilha  (pDPilha);   /* libera nohs e descritor, nao as infos */

#endif
