#ifndef DESTRUIR_GRAFO_H
#define DESTRUIR_GRAFO_H

/* CRIADO (Projeto CPM): o material original nao liberava o grafo.
   Tudo e iterativo (nenhuma recursao), O(V + E). */

/* --------------------------- */
/* libera as listas do vertice (somente nohs + descritores: os vertices
   referenciados nao sao liberados aqui) e o proprio vertice.
   Aceita vertice parcialmente criado (listas NULL). */
void destruirVertice(pVertice vertice){

    if (vertice == NULL)
        return;
    if (vertice->listaAdjacencias != NULL){
        destruirLista(vertice->listaAdjacencias);
        free(vertice->listaAdjacencias);
    }
    if (vertice->listaPredecessores != NULL){
        destruirLista(vertice->listaPredecessores);
        free(vertice->listaPredecessores);
    }
    free(vertice);
}

/* --------------------------- */
/* Libera o grafo inteiro. Cada vertice e liberado UMA vez, a partir de
   listaVertices (a dona); as tabelas e as listas de adjacencia/predecessores
   so guardam referencias. Se fl != NULL, chama fl(vertice->id) para cada
   vertice; com fl == NULL os ids ficam por conta de quem os alocou.
   Aceita grafo parcialmente criado (tabelas NULL). */
void destruirGrafo(pDGrafo grafo, FuncaoLiberacao fl){

    if (grafo == NULL)
        return;

    /* 1) indices: a tabela de vertices so tem referencias; a de arestas e
          dona das structs Aresta */
    if (grafo->tabelaVertices != NULL)
        destruirTabelaHash(grafo->tabelaVertices);
    if (grafo->tabelaArestas != NULL)
        destruirTabelaHashInfo(grafo->tabelaArestas, liberarArestaGrafo);

    /* 2) vertices (e, opcionalmente, seus ids) */
    if (grafo->listaVertices != NULL){
        pNoh atual = grafo->listaVertices->primeiro;
        while (atual != NULL){
            pVertice vertice = (pVertice) atual->info;
            if (fl != NULL)
                fl(vertice->id);
            destruirVertice(vertice);
            atual = atual->prox;
        }
        destruirLista(grafo->listaVertices);
        free(grafo->listaVertices);
    }

    free(grafo);
}

#endif
