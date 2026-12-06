#ifndef CRIAR_HEAP_H
#define CRIAR_HEAP_H

/* CRIADO (Projeto CPM, Fase 7): cria um heap VAZIO com a funcao de
   comparacao. Aloca so o descritor (O(1)). Devolve NULL se fc for NULL ou
   se faltar memoria (nada fica alocado). */
pDHeap criarHeap(FuncaoComparacao fc){

    pDHeap heap;
    if (fc == NULL)
        return NULL;

    heap = (pDHeap) malloc(sizeof(DHeap));
    if (heap == NULL)
        return NULL;

    heap->elementos  = NULL;
    heap->quantidade = 0;
    heap->fc         = fc;
    return heap;
}

#endif
