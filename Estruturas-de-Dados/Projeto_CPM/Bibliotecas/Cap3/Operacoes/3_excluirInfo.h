#ifndef EXCLUIR_INFO_H
#define EXCLUIR_INFO_H

/* ADAPTADO (Projeto CPM): quando o noh removido era o unico da lista, o campo
   "ultimo" continuava apontando para o noh liberado. Agora o caso
   "primeiro e ultimo ao mesmo tempo" tambem atualiza "ultimo". */
int excluirInfo(pDLista pd, void *info, FuncaoComparacao pfc){

    pNoh atual, ant;

    atual = pd->primeiro;
    ant   = NULL;

    /* encontra a informacao na lista */
    while(atual != NULL){

       if (pfc(atual->info, info) == 0)
          break;

       ant   = atual;
       atual = atual->prox;
    }

    /* verifica se a info existe na lista */
    if (atual != NULL){
        /* eh o primeiro da lista */
        if (atual == pd->primeiro){
            pd->primeiro = atual->prox;
            /* era tambem o ultimo (unico noh da lista) */
            if (atual == pd->ultimo)
                pd->ultimo = NULL;
        }
        else
        /* eh o ultimo da lista */
        if (atual == pd->ultimo){
            pd->ultimo = ant;
            ant->prox  = NULL;
        } else
             /* estah no meio da lista */
             ant->prox = atual->prox;

        pd->quantidade--;
        free(atual);
        return 1;
    }

    return 0;
}

#endif
