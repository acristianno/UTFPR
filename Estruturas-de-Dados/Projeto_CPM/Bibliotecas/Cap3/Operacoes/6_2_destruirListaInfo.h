#ifndef DESTRUIR_LISTA_INFO_H
#define DESTRUIR_LISTA_INFO_H

/* ADAPTADO (Projeto CPM): corrigido o campo inexistente "prineiro";
   aceita fl == NULL (equivale a destruirLista). Libera os nohs e, com fl,
   cada info. Nao libera o descritor. Use somente quando a lista for a dona
   das infos, para nao liberar a mesma info duas vezes. */
/* -------------------------------------*/
void destruirListaInfo(pDLista pd, FuncaoLiberacao fl){

   pNoh atual, aux;
   atual = pd->primeiro;

   while (atual !=NULL){

      aux = atual->prox;
      if (fl != NULL)
         fl(atual->info);
      free(atual);
      atual = aux;
   }

   pd->primeiro   = NULL;
   pd->ultimo     = NULL;
   pd->quantidade = 0;
}

#endif
