#ifndef DESTRUIR_LISTA_H
#define DESTRUIR_LISTA_H

/* ADAPTADO (Projeto CPM): destruirLista passou a ser iterativa.
   A versao recursiva fazia uma chamada por noh e estourava a pilha de
   execucao com 100.000 nohs (compilado com -O0). A funcao recursiva original
   foi mantida abaixo apenas para fins didaticos e NAO e mais usada.
   Como no original, destruirLista libera somente os nohs: nao libera as
   infos (a lista nao e dona delas) nem o descritor (quem criou libera). */
void destruirListaRecursiva(pNoh atual){
    if (atual == NULL)
        return;
    destruirListaRecursiva(atual->prox);
    free(atual);
}


/* -------------------------------------*/
void destruirLista(pDLista pd){
   pNoh atual, aux;

   if (pd == NULL)
       return;

   atual = pd->primeiro;
   while (atual != NULL){
      aux = atual->prox;
      free(atual);
      atual = aux;
   }

   pd->primeiro   = NULL;
   pd->ultimo     = NULL;
   pd->quantidade = 0;
}

#endif
