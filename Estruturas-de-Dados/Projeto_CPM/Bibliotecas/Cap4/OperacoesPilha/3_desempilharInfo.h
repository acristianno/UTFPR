#ifndef DESEMPILHAR_INFO_PILHA_H
#define DESEMPILHAR_INFO_PILHA_H

/* ADAPTADO (Projeto CPM): desempilha da posicao 1 (topo = inicio da lista),
   O(1). Antes removia a posicao "quantidade", o que percorria a lista toda. */
void* desempilharInfo(pDPilha pdPilha){

   if (pdPilha != NULL && pilhaVazia(pdPilha)!=0)
       return excluirInfoPos(pdPilha->pdLista, 1);

   /* indica que a pilha estah vazia */
   return NULL;
}

#endif
