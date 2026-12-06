#ifndef CRIAR_PILHA_H
#define CRIAR_PILHA_H

/* ADAPTADO (Projeto CPM): retorna NULL se alguma alocacao falhar. */
pDPilha criarPilha(){
    /* aloca memoria para o descritor */
    pDPilha pd = (pDPilha) malloc(sizeof(DPilha));
    if (pd == NULL)
        return NULL;

    /* o descritor da pilha tem os mesmos campos do descritor de lista */
    pd->pdLista = criarLista();
    if (pd->pdLista == NULL){
        free(pd);
        return NULL;
    }
    return pd;
}

#endif
