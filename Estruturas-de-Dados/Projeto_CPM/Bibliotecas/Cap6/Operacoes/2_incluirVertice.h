#ifndef INCLUIR_VERTICE_H
#define INCLUIR_VERTICE_H

/* ADAPTADO (Projeto CPM):
   - retorna int: GRAFO_SUCESSO, GRAFO_JA_EXISTE (vertice duplicado, nada e
     incluido) ou GRAFO_ERRO_MEMORIA (o grafo fica como estava);
   - a mensagem "Vertice ja existe" deixou de ser impressa pela biblioteca:
     quem chama decide o que exibir (ex.: o leitor informa a linha do arquivo);
   - inicializa grauEntrada, indice e listaPredecessores;
   - com tabela hash, a verificacao de existencia e O(1) esperado (antes era
     uma busca sequencial, O(V) por inclusao).
   O vertice guarda o PONTEIRO id recebido (nao copia o dado). */

/* ----------------------- */
int incluirVertice(pDGrafo grafo, void *id, FuncaoComparacao fc){

    pVertice vertice;
    vertice = buscarVertice(grafo, id, fc);
    if (vertice != NULL)
        return GRAFO_JA_EXISTE;

    vertice = malloc(sizeof(Vertice));
    if (vertice == NULL)
        return GRAFO_ERRO_MEMORIA;

    vertice->id          = id;
    vertice->grau        = 0;
    vertice->grauEntrada = 0;
    vertice->indice      = grafo->listaVertices->quantidade;
    vertice->listaAdjacencias   = criarLista();
    vertice->listaPredecessores = criarLista();
    if (vertice->listaAdjacencias == NULL || vertice->listaPredecessores == NULL){
        destruirVertice(vertice);   /* aceita listas NULL */
        return GRAFO_ERRO_MEMORIA;
    }

    /* primeiro o indice hash, depois a lista dona: se a lista falhar,
       desfaz a inclusao no hash (O(1) esperado) */
    if (grafo->tabelaVertices != NULL &&
        incluirInfoHash(grafo->tabelaVertices, vertice) != HASH_SUCESSO){
        destruirVertice(vertice);
        return GRAFO_ERRO_MEMORIA;
    }

    if (!incluirInfo(grafo->listaVertices, vertice)){
        if (grafo->tabelaVertices != NULL)
            excluirInfoHash(grafo->tabelaVertices, vertice);
        destruirVertice(vertice);
        return GRAFO_ERRO_MEMORIA;
    }

    return GRAFO_SUCESSO;
}

#endif
