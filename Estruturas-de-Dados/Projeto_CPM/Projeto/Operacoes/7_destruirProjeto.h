#ifndef DESTRUIR_PROJETO_H
#define DESTRUIR_PROJETO_H

/* CRIADO (Projeto CPM, Fase 3): libera grafo, vertices, tarefas (com suas
   strings) e o descritor. Iterativo, O(V + E). Aceita NULL. */
void destruirProjeto(pDProjeto projeto){

    if (projeto == NULL)
        return;
    /* o grafo e dono dos vertices; liberarTarefa libera o id de cada um */
    destruirGrafo(projeto->grafo, liberarTarefa);
    free(projeto);
}

#endif
