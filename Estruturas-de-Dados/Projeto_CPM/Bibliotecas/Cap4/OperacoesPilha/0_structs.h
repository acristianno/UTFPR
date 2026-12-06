#ifndef STRUCTS_PILHA_H
#define STRUCTS_PILHA_H

/* ------------------------------- */
struct dPilha{
    /* ADAPTADO (Projeto CPM): o topo passou a ser o INICIO da lista
       (antes era o final). Assim empilhar e desempilhar sao O(1): remover o
       ultimo noh de uma lista simplesmente encadeada exige percorre-la. */
    pDLista pdLista;
};

#endif
