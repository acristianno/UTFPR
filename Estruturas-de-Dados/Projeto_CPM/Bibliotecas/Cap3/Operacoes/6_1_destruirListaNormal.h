#ifndef DESTRUIR_LISTA_NORMAL_H
#define DESTRUIR_LISTA_NORMAL_H

/* ADAPTADO (Projeto CPM): o original definia a funcao com o nome
   destruirLista (conflito com 6_destruirLista.h) e usava o campo inexistente
   "prineiro". Corrigido para o nome declarado no TAD (destruirListaNormal).
   Comportamento identico ao da destruirLista iterativa. */
/* -------------------------------------*/
void destruirListaNormal(pDLista pd){

   pNoh atual, aux;
   atual = pd->primeiro;

   while (atual !=NULL){

      aux = atual->prox;

      free(atual);
      atual = aux;
   }

   pd->primeiro   = NULL;
   pd->ultimo     = NULL;
   pd->quantidade = 0;
}

#endif
