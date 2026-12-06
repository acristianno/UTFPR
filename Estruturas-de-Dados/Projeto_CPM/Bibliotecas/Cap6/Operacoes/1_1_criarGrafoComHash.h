#ifndef CRIAR_GRAFO_COM_HASH_H
#define CRIAR_GRAFO_COM_HASH_H

/* CRIADO (Projeto CPM): grafo com indice hash de vertices e de arestas.

   fhVertice e fcVertice recebem VERTICES (pVertice), como a FuncaoComparacao
   original do grafo: buscarVertice monta um vertice temporario com o id
   procurado. Elas devem olhar apenas para vertice->id.
   As operacoes que recebem FuncaoComparacao (incluirVertice, buscarVertice,
   incluirAresta) devem receber a mesma fcVertice usada aqui.

   Retorna NULL se fh/fc forem NULL ou se faltar memoria. */

/* --------------------------- */
/* hash da aresta a partir dos indices dos vertices (estaveis) */
unsigned long hashArestaGrafo(void *info){
    pAresta a = (pAresta) info;
    return (unsigned long) a->origem->indice * 2654435761UL +
           (unsigned long) a->destino->indice;
}

/* --------------------------- */
/* duas arestas sao iguais se ligam os mesmos vertices (mesmos ponteiros) */
int comparaArestaGrafo(void *info1, void *info2){
    pAresta a1 = (pAresta) info1;
    pAresta a2 = (pAresta) info2;
    if (a1->origem == a2->origem && a1->destino == a2->destino)
        return 0;
    return 1;
}

/* --------------------------- */
void liberarArestaGrafo(void *info){
    free(info);
}

/* --------------------------- */
pDGrafo criarGrafoComHash(int tamanhoInicial, FuncaoHash fhVertice,
                          FuncaoComparacao fcVertice){

    if (fhVertice == NULL || fcVertice == NULL)
        return NULL;

    pDGrafo grafo = criarGrafo();
    if (grafo == NULL)
        return NULL;

    grafo->tabelaVertices = criarTabelaHash(tamanhoInicial, fhVertice, fcVertice);
    grafo->tabelaArestas  = criarTabelaHash(tamanhoInicial, hashArestaGrafo,
                                            comparaArestaGrafo);
    if (grafo->tabelaVertices == NULL || grafo->tabelaArestas == NULL){
        /* destruirGrafo aceita tabelas NULL (grafo parcialmente criado) */
        destruirGrafo(grafo, NULL);
        return NULL;
    }
    return grafo;
}

#endif
