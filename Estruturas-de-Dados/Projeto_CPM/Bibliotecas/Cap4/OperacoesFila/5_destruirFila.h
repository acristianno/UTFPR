#ifndef DESTRUIR_FILA_H
#define DESTRUIR_FILA_H

/* CRIADO (Projeto CPM): o material original nao tinha operacao de
   destruicao. Libera os nohs, a lista e o descritor; NAO libera as infos
   (a fila apenas guarda referencias). */
void destruirFila(pDFila pdFila){

   if (pdFila == NULL)
       return;
   destruirLista(pdFila->pdLista);
   free(pdFila->pdLista);
   free(pdFila);
}

#endif
