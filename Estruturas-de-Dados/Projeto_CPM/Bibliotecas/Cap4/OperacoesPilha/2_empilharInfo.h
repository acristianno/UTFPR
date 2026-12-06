#ifndef EMPILHAR_INFO_PILHA_H
#define EMPILHAR_INFO_PILHA_H

/* ADAPTADO (Projeto CPM): empilha no INICIO da lista (topo), O(1);
   retorna 1 se empilhou e 0 em caso de falha. */
int empilharInfo(pDPilha pdPilha, void *info){

   if (pdPilha != NULL)
       return incluirInfoInicio(pdPilha->pdLista, info);
   return 0;
}

#endif
