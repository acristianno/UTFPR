#ifndef HEAP_VAZIO_H
#define HEAP_VAZIO_H

/* CRIADO (Projeto CPM, Fase 7): 1 se o heap estiver vazio (ou for NULL),
   0 caso contrario. O(1). */
int heapVazio(pDHeap heap){
    return heap == NULL || heap->quantidade <= 0;
}

#endif
