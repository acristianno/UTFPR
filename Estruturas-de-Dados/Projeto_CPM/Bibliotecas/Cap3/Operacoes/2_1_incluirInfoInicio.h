#ifndef INCLUIR_INFO_INICIO_H
#define INCLUIR_INFO_INICIO_H

/* ADAPTADO (Projeto CPM): retorna int (1 = incluiu, 0 = falha). */
int incluirInfoInicio(pDLista pd, void *info){

    if (pd == NULL){
        printf("Lista nao existe ainda, nao eh possivel incluir!");
        return 0;
    }
    /* aloca memoria para guardar a nova info */
    pNoh pNovo = malloc(sizeof(Noh));
    if (pNovo == NULL)
        return 0;

    /* guarda a informacao no campo "info" do novo noh alocado */
    pNovo->info = info;
    pd->quantidade++;

    pNovo->prox  = pd->primeiro;
    pd->primeiro = pNovo;

    if(pd->ultimo == NULL)
        pd->ultimo = pNovo;
    return 1;
}

#endif
