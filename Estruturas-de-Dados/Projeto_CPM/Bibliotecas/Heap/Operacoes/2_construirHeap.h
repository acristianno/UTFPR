#ifndef CONSTRUIR_HEAP_H
#define CONSTRUIR_HEAP_H

/* CRIADO (Projeto CPM, Fase 7): construcao linear (build-heap), material
   de Heaps p. 15:

       construirHeap(H):
          para i de (n/2 - 1) ate 0, decrescendo:
             siftDown(H, i)

   O heap passa a trabalhar SOBRE o vetor recebido (sem copia): as posicoes
   0..quantidade-1 sao reorganizadas ate satisfazer a propriedade de heap.
   O vetor e os elementos continuam pertencendo a quem chama.
   As folhas (indices >= n/2) ja sao heaps de um elemento; por isso so os
   nos internos sao peneirados. Custo O(n): a maioria dos nos esta perto
   das folhas e desce pouco (p. 15). NAO usa insercoes sucessivas
   (O(n log n)).

   Retorno: HEAP_SUCESSO, ou HEAP_ERRO_PARAMETRO (heap NULL, vetor NULL com
   quantidade > 0, quantidade < 0 ou algum elemento NULL - um elemento NULL
   seria indistinguivel do "heap vazio" de extrairMinimo); em erro o heap e
   o vetor ficam como estavam. Uma nova chamada substitui o vetor anterior.
   quantidade == 0 e aceita (heap vazio). */
int construirHeap(pDHeap heap, void **elementos, int quantidade){

    int i;
    if (heap == NULL || quantidade < 0 || (elementos == NULL && quantidade > 0))
        return HEAP_ERRO_PARAMETRO;
    for (i = 0; i < quantidade; i++)
        if (elementos[i] == NULL)
            return HEAP_ERRO_PARAMETRO;

    heap->elementos  = elementos;
    heap->quantidade = quantidade;

    /* ultimo no interno: quantidade/2 - 1 (nenhum se quantidade < 2) */
    for (i = quantidade / 2 - 1; i >= 0; i--)
        peneirarAbaixo(heap, i);
    return HEAP_SUCESSO;
}

#endif
