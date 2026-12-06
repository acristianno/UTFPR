#ifndef DESTRUIR_TABELA_HASH_H
#define DESTRUIR_TABELA_HASH_H

/* ---------------------------
   Libera baldes, nohs, vetor e descritor. NAO libera as infos.
   Use quando as infos pertencem a outra estrutura (ex.: vertices do grafo). */
void destruirTabelaHash(pDTabelaHash tabela){

    destruirTabelaHashInfo(tabela, NULL);
}

/* ---------------------------
   Igual a destruirTabelaHash, mas tambem chama fl para cada info.
   Use somente quando a tabela for a UNICA dona das infos. */
void destruirTabelaHashInfo(pDTabelaHash tabela, FuncaoLiberacao fl){

    if (tabela == NULL)
        return;

    int i;
    for (i = 0; i < tabela->tamanho; i++){
        if (tabela->baldes[i] != NULL){
            destruirListaInfo(tabela->baldes[i], fl);   /* iterativa */
            free(tabela->baldes[i]);
        }
    }
    free(tabela->baldes);
    free(tabela);
}

#endif
