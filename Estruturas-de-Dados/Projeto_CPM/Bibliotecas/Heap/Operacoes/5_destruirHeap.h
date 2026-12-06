#ifndef DESTRUIR_HEAP_H
#define DESTRUIR_HEAP_H

/* CRIADO (Projeto CPM, Fase 7): libera SO o descritor. O vetor recebido em
   construirHeap e os elementos pertencem a quem chama e nao sao tocados
   (nao sao liberados nem alterados). Aceita NULL. O(1). */
void destruirHeap(pDHeap heap){
    if (heap == NULL)
        return;
    free(heap);
}

#endif
