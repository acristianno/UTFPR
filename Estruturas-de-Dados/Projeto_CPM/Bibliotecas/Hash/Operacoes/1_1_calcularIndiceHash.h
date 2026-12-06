#ifndef CALCULAR_INDICE_HASH_H
#define CALCULAR_INDICE_HASH_H

/* --------------------------- */
/* posicao do balde da info: hash modulo numero de baldes */
int calcularIndiceHash(pDTabelaHash tabela, void *info){

    return (int) (tabela->fh(info) % (unsigned long) tabela->tamanho);
}

#endif
