#ifndef PENEIRAR_ABAIXO_H
#define PENEIRAR_ABAIXO_H

/* CRIADO (Projeto CPM, Fase 7): sift-down (peneirar para baixo), material
   de Heaps p. 13:

       enquanto H[i] > menor(filho_esq(i), filho_dir(i)):
          troca(H[i], H[menor filho])
          i <- indice do menor filho

   Pre-condicao: as subarvores dos filhos de "indice" ja sao heaps.
   Iterativo (sem recursao); O(log n) comparacoes e trocas.
   Detalhes:
   - indices a partir de 0: esquerdo = 2i + 1, direito = 2i + 2 (p. 10);
   - i tem filho esquerdo <=> 2i + 1 < n <=> i < n/2. So entao 2i + 1 e
     calculado, logo 2i + 1 <= n - 1 <= INT_MAX - 1 e direito =
     esquerdo + 1 <= n: nenhuma conta transborda;
   - com dois filhos escolhe o menor; em empate entre os filhos fica o
     esquerdo; troca SO se o pai for estritamente maior (pai igual ao menor
     filho ja satisfaz a propriedade);
   - indice fora de 0..quantidade-1 ou heap NULL: nada e feito. */
void peneirarAbaixo(pDHeap heap, int indice){

    int i, esquerdo, direito, menor;
    void *temporario;

    if (heap == NULL || indice < 0 || indice >= heap->quantidade)
        return;

    i = indice;
    while (i < heap->quantidade / 2){          /* i tem ao menos o filho esquerdo */
        esquerdo = 2 * i + 1;
        direito  = esquerdo + 1;
        menor    = esquerdo;
        if (direito < heap->quantidade &&
            heap->fc(heap->elementos[direito], heap->elementos[esquerdo]) < 0)
            menor = direito;

        if (heap->fc(heap->elementos[i], heap->elementos[menor]) <= 0)
            break;                              /* propriedade restaurada */

        temporario              = heap->elementos[i];
        heap->elementos[i]      = heap->elementos[menor];
        heap->elementos[menor]  = temporario;
        i = menor;
    }
}

#endif
