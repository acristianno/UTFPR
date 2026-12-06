#ifndef ENFILEIRAR_INFO_FILA_H
#define ENFILEIRAR_INFO_FILA_H

/* ADAPTADO (Projeto CPM): retorna 1 se enfileirou e 0 em caso de falha.
   Custo O(1): inclusao no final usando o ponteiro "ultimo" do descritor. */
int enfileirarInfo(pDFila pdFila, void *info){

   if (pdFila != NULL)
       return incluirInfo(pdFila->pdLista, info);
   return 0;
}

#endif
