#ifndef EXTRAIR_MINIMO_H
#define EXTRAIR_MINIMO_H

/* CRIADO (Projeto CPM, Fase 7): extracao do minimo, material de Heaps p. 13:

       extraiMin(H):
          min <- H[0]
          H[0] <- H.remove_ultimo()
          (sift-down a partir da raiz)
          retorna min

   1. guarda a raiz (o menor elemento);
   2. reduz a quantidade e coloca o ultimo elemento na raiz;
   3. guarda o minimo na posicao que acabou de sair do heap (a antiga
      ultima). Complemento ao slide, como no heapsort no lugar (p. 5): o
      vetor do chamador continua sendo uma PERMUTACAO dos mesmos ponteiros
      (nenhum se perde) e, depois de esvaziar o heap, fica em ordem nao
      crescente;
   4. restaura a propriedade com peneirarAbaixo(heap, 0);
   5. devolve o elemento guardado.
   Com um unico elemento, o heap fica vazio e nada e peneirado.
   Devolve NULL se o heap for NULL ou estiver vazio (os elementos nunca sao
   NULL: construirHeap os recusa). O(log n). Nada e alocado nem liberado. */
void* extrairMinimo(pDHeap heap){

    void *minimo;

    if (heap == NULL || heap->quantidade <= 0)
        return NULL;

    minimo = heap->elementos[0];
    heap->quantidade--;
    heap->elementos[0] = heap->elementos[heap->quantidade];
    heap->elementos[heap->quantidade] = minimo;
    if (heap->quantidade > 1)
        peneirarAbaixo(heap, 0);
    return minimo;
}

#endif
