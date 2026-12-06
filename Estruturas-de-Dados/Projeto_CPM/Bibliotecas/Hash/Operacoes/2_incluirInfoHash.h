#ifndef INCLUIR_INFO_HASH_H
#define INCLUIR_INFO_HASH_H

/* ---------------------------
   Inclui a referencia "info" na tabela.
   Retorna HASH_SUCESSO, HASH_JA_EXISTE (ja havia uma info igual segundo fc;
   nada e incluido) ou HASH_ERRO_MEMORIA (a tabela fica como estava).
   Antes de incluir, se o fator de carga passar de 3/4, a tabela dobra de
   tamanho. Se o redimensionamento falhar a inclusao continua, apenas com
   fator de carga maior (a tabela continua correta). */
int incluirInfoHash(pDTabelaHash tabela, void *info){

    if (tabela == NULL)
        return HASH_ERRO_MEMORIA;

    if (buscarInfoHash(tabela, info) != NULL)
        return HASH_JA_EXISTE;

    /* (quantidade + 1) / tamanho > 3/4 ?  -- em inteiros, sem divisao */
    if ((long long) (tabela->quantidade + 1) * HASH_CARGA_DENOMINADOR >
        (long long) tabela->tamanho * HASH_CARGA_NUMERADOR){
        if (tabela->tamanho < (2147483647 - 1) / 2)
            redimensionarTabelaHash(tabela, 2 * tabela->tamanho + 1);
    }

    int indice    = calcularIndiceHash(tabela, info);
    int criouBalde = 0;

    if (tabela->baldes[indice] == NULL){
        tabela->baldes[indice] = criarLista();
        if (tabela->baldes[indice] == NULL)
            return HASH_ERRO_MEMORIA;
        criouBalde = 1;
    }

    /* inclusao no inicio do balde: O(1) */
    if (!incluirInfoInicio(tabela->baldes[indice], info)){
        if (criouBalde){
            free(tabela->baldes[indice]);
            tabela->baldes[indice] = NULL;
        }
        return HASH_ERRO_MEMORIA;
    }

    tabela->quantidade++;
    return HASH_SUCESSO;
}

#endif
