#ifndef BUSCAR_INFO_HASH_H
#define BUSCAR_INFO_HASH_H

/* ---------------------------
   Devolve a info armazenada igual a "info" (segundo fc) ou NULL.
   Percorre somente o balde da chave (buscarNohInfo do Cap3). */
void* buscarInfoHash(pDTabelaHash tabela, void *info){

    if (tabela == NULL)
        return NULL;

    pDLista balde = tabela->baldes[calcularIndiceHash(tabela, info)];
    if (balde == NULL)
        return NULL;

    return buscarNohInfo(balde, info, tabela->fc);
}

#endif
