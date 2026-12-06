#ifndef BUSCAR_VERTICE_H
#define BUSCAR_VERTICE_H

/* ADAPTADO (Projeto CPM): se o grafo tiver tabela hash, a busca e feita nela
   (O(1) esperado; usa a fc guardada na tabela, que deve ser a mesma passada
   aqui). Sem tabela, mantem a busca sequencial original (O(V)).
   Removido o ";" apos a funcao (nao permitido em C padrao, -Wpedantic). */
/* --------------------------- */
/* ----------------------- */
pVertice buscarVertice(pDGrafo grafo, void *idVertice, FuncaoComparacao fc){

    Vertice v;
    v.id = idVertice;
    if (grafo->tabelaVertices != NULL)
        return buscarInfoHash(grafo->tabelaVertices, &v);
    return buscarNohInfo(grafo->listaVertices, &v, fc);
}

#endif
