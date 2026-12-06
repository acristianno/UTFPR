#ifndef STRUCTS_HEAP_H
#define STRUCTS_HEAP_H

/* CRIADO (Projeto CPM, Fase 7).
   Descritor do heap minimo (arvore binaria completa guardada em vetor,
   raiz no indice 0 - material de Heaps, p. 10).
   - elementos  : vetor de void* do CHAMADOR (nao e copiado nem liberado
                  pelo heap); posicoes 0..quantidade-1 formam o heap;
   - quantidade : elementos atualmente no heap;
   - fc         : comparacao (< 0, 0, > 0); a raiz e sempre um menor
                  elemento segundo fc.
   Nao ha campo de capacidade: o heap nao insere (so constroi e extrai),
   entao nunca cresce alem do vetor recebido. */
struct dHeap{
    void             **elementos;
    int                quantidade;
    FuncaoComparacao   fc;
};

#endif
