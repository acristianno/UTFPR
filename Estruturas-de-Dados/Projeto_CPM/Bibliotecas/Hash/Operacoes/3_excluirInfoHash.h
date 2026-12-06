#ifndef EXCLUIR_INFO_HASH_H
#define EXCLUIR_INFO_HASH_H

/* ---------------------------
   Remove da tabela a info igual a "info" (segundo fc) e devolve a
   referencia que estava armazenada, ou NULL se nao existir.
   A info NAO e liberada: a tabela nao e dona dela. */
void* excluirInfoHash(pDTabelaHash tabela, void *info){

    if (tabela == NULL)
        return NULL;

    int indice    = calcularIndiceHash(tabela, info);
    pDLista balde = tabela->baldes[indice];
    if (balde == NULL)
        return NULL;

    void *armazenada = buscarNohInfo(balde, info, tabela->fc);
    if (armazenada == NULL)
        return NULL;

    excluirInfo(balde, info, tabela->fc);
    tabela->quantidade--;

    /* balde ficou vazio: libera o descritor */
    if (balde->quantidade == 0){
        free(balde);
        tabela->baldes[indice] = NULL;
    }
    return armazenada;
}

#endif
