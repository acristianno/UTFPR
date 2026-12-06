#ifndef INCLUIR_INFO_MEIO_H
#define INCLUIR_INFO_MEIO_H

/* ADAPTADO (Projeto CPM): retorna int (1 = incluiu, 0 = falha). */
int incluirInfoMeio(pDLista pd, void *info, int pos){

    if (pd == NULL){
        printf("Lista nao existe ainda, nao eh possivel incluir!");
        return 0;
    }

    if(pd->quantidade == 0){
        return incluirInfo(pd, info);
    }

     if(pos > pd->quantidade){
        return incluirInfo(pd, info);
    }

     if(pos == 1){
        return incluirInfoInicio(pd, info);
    }

    int contador = 1;
    pNoh ant, atual;
    atual = pd->primeiro;
    ant = NULL;
    while (contador < pos){

        ant = atual;
        atual = atual->prox;
        contador++;
    }

      /* aloca memoria para guardar a nova info */
    pNoh pNovo = malloc(sizeof(Noh));
    if (pNovo == NULL)
        return 0;

    /* guarda a informacao no campo "info" do novo noh alocado */
    pNovo->info = info;

    ant->prox = pNovo;
    pNovo->prox = atual;
    pd->quantidade++;
    return 1;
}

#endif
