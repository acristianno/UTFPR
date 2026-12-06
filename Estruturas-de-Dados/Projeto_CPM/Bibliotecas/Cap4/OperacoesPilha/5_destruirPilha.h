#ifndef DESTRUIR_PILHA_H
#define DESTRUIR_PILHA_H

/* CRIADO (Projeto CPM): o material original nao tinha operacao de
   destruicao. Libera os nohs, a lista e o descritor; NAO libera as infos
   (a pilha apenas guarda referencias). */
void destruirPilha(pDPilha pdPilha){

   if (pdPilha == NULL)
       return;
   destruirLista(pdPilha->pdLista);
   free(pdPilha->pdLista);
   free(pdPilha);
}

#endif
