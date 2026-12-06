#ifndef REDIMENSIONAR_TABELA_HASH_H
#define REDIMENSIONAR_TABELA_HASH_H

/* ---------------------------
   Redistribui as infos em "novoTamanho" baldes. Retorna 1 se conseguiu e
   0 se faltou memoria (nesse caso a tabela permanece exatamente como estava).

   Feito em duas etapas para nunca deixar a tabela pela metade:
   1) aloca o novo vetor e todos os descritores de balde que serao usados;
      se algo falhar, desfaz e retorna 0;
   2) MOVE os nohs ja existentes para os novos baldes, religando os ponteiros
      "prox". Nao ha nenhuma alocacao nesta etapa, logo ela nao pode falhar,
      e nenhum noh e copiado ou liberado. Custo total O(n + tamanho). */
int redimensionarTabelaHash(pDTabelaHash tabela, int novoTamanho){

    if (tabela == NULL || novoTamanho <= 0)
        return 0;

    pDLista *novosBaldes = malloc(novoTamanho * sizeof(pDLista));
    if (novosBaldes == NULL)
        return 0;

    int i, novoIndice;
    for (i = 0; i < novoTamanho; i++)
        novosBaldes[i] = NULL;

    /* etapa 1: cria os descritores necessarios */
    pNoh atual;
    for (i = 0; i < tabela->tamanho; i++){
        if (tabela->baldes[i] == NULL)
            continue;
        atual = tabela->baldes[i]->primeiro;
        while (atual != NULL){
            novoIndice = (int) (tabela->fh(atual->info) % (unsigned long) novoTamanho);
            if (novosBaldes[novoIndice] == NULL){
                novosBaldes[novoIndice] = criarLista();
                if (novosBaldes[novoIndice] == NULL){
                    /* desfaz: os novos descritores ainda estao vazios */
                    int j;
                    for (j = 0; j < novoTamanho; j++)
                        free(novosBaldes[j]);   /* free(NULL) e permitido */
                    free(novosBaldes);
                    return 0;
                }
            }
            atual = atual->prox;
        }
    }

    /* etapa 2: move os nohs (insercao no inicio do novo balde) */
    pNoh proximo;
    for (i = 0; i < tabela->tamanho; i++){
        if (tabela->baldes[i] == NULL)
            continue;
        atual = tabela->baldes[i]->primeiro;
        while (atual != NULL){
            proximo    = atual->prox;
            novoIndice = (int) (tabela->fh(atual->info) % (unsigned long) novoTamanho);

            pDLista destino = novosBaldes[novoIndice];
            atual->prox       = destino->primeiro;
            destino->primeiro = atual;
            if (destino->ultimo == NULL)
                destino->ultimo = atual;
            destino->quantidade++;

            atual = proximo;
        }
        /* o descritor antigo ficou sem nohs */
        free(tabela->baldes[i]);
    }

    free(tabela->baldes);
    tabela->baldes  = novosBaldes;
    tabela->tamanho = novoTamanho;
    return 1;
}

#endif
