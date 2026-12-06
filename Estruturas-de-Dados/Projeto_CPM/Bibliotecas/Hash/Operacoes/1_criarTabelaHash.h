#ifndef CRIAR_TABELA_HASH_H
#define CRIAR_TABELA_HASH_H

/* --------------------------- */
/* retorna NULL se fh/fc forem NULL ou se alguma alocacao falhar */
pDTabelaHash criarTabelaHash(int tamanhoInicial, FuncaoHash fh, FuncaoComparacao fc){

    if (fh == NULL || fc == NULL)
        return NULL;

    if (tamanhoInicial <= 0)
        tamanhoInicial = HASH_TAMANHO_PADRAO;

    pDTabelaHash tabela = malloc(sizeof(DTabelaHash));
    if (tabela == NULL)
        return NULL;

    tabela->baldes = malloc(tamanhoInicial * sizeof(pDLista));
    if (tabela->baldes == NULL){
        free(tabela);
        return NULL;
    }

    int i;
    for (i = 0; i < tamanhoInicial; i++)
        tabela->baldes[i] = NULL;

    tabela->tamanho    = tamanhoInicial;
    tabela->quantidade = 0;
    tabela->fh         = fh;
    tabela->fc         = fc;
    return tabela;
}

#endif
