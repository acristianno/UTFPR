#ifndef CRIAR_FILA_H
#define CRIAR_FILA_H

/* ADAPTADO (Projeto CPM): retorna NULL se alguma alocacao falhar. */
pDFila criarFila(){
    /* aloca memoria para o descritor */
    pDFila pd = (pDFila) malloc(sizeof(DFila));
    if (pd == NULL)
        return NULL;

    /* o descritor da fila tem os mesmos campos do descritor de lista */
    pd->pdLista = criarLista();
    if (pd->pdLista == NULL){
        free(pd);
        return NULL;
    }
    return pd;
}

#endif
