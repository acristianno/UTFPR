#ifndef MOSTRAR_PROJETO_H
#define MOSTRAR_PROJETO_H

/* CRIADO (Projeto CPM, Fase 3): listagem preliminar, so para conferir o
   carregamento (nao e o relatorio do CPM). Tarefas na ordem do arquivo,
   sucessores na ordem em que as dependencias foram lidas. O(V + E). */
void mostrarProjeto(pDProjeto projeto, FILE *saida){

    pNoh atual, suc;
    for (atual = projeto->grafo->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        pVertice vertice = (pVertice) atual->info;
        pTarefa  tarefa  = (pTarefa) vertice->id;

        fprintf(saida, "Tarefa %s | Duracao: %d | Sucessores: ", tarefa->id, tarefa->duracao);
        if (vertice->listaAdjacencias->primeiro == NULL)
            fprintf(saida, "Nenhum");
        for (suc = vertice->listaAdjacencias->primeiro; suc != NULL; suc = suc->prox){
            fprintf(saida, "%s", ((pTarefa) ((pVertice) suc->info)->id)->id);
            if (suc->prox != NULL)
                fprintf(saida, ", ");
        }
        fprintf(saida, "\n");
    }
}

#endif
