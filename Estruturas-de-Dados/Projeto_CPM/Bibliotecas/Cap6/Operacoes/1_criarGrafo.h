#ifndef CRIAR_GRAFO_H
#define CRIAR_GRAFO_H

/* ADAPTADO (Projeto CPM): inicializa os novos campos e retorna NULL se
   alguma alocacao falhar. O grafo criado aqui NAO usa tabela hash
   (comportamento original: busca sequencial de vertices). */
/* --------------------------- */
pDGrafo criarGrafo(){

    pDGrafo grafo;

    grafo = malloc(sizeof(DGrafo));
    if (grafo == NULL)
        return NULL;

    grafo->listaVertices = criarLista();
    if (grafo->listaVertices == NULL){
        free(grafo);
        return NULL;
    }
    grafo->tabelaVertices    = NULL;
    grafo->tabelaArestas     = NULL;
    grafo->quantidadeArestas = 0;

    return grafo;
}

#endif
