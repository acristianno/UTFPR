#ifndef BUSCAR_TAREFA_H
#define BUSCAR_TAREFA_H

/* CRIADO (Projeto CPM, Fase 3): consultas O(1) (busca: O(1) esperado). */

/* --------------------------- */
/* vertice da tarefa com o id dado (sucessores, predecessores, graus e
   indice); NULL se nao existir. Usa a tabela hash do grafo. */
pVertice buscarVerticeTarefa(pDProjeto projeto, const char *id){
    Tarefa chave;                 /* so o campo id e usado na comparacao */
    chave.id = (char *) id;
    return buscarVertice(projeto->grafo, &chave, comparaVerticeTarefa);
}

/* --------------------------- */
pTarefa buscarTarefa(pDProjeto projeto, const char *id){
    pVertice vertice = buscarVerticeTarefa(projeto, id);
    if (vertice == NULL)
        return NULL;
    return (pTarefa) vertice->id;
}

/* --------------------------- */
int quantidadeTarefas(pDProjeto projeto){
    return projeto->grafo->listaVertices->quantidade;
}

/* --------------------------- */
int quantidadeDependencias(pDProjeto projeto){
    return projeto->grafo->quantidadeArestas;
}

#endif
