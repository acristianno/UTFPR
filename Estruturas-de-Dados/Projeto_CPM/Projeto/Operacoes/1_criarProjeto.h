#ifndef CRIAR_PROJETO_H
#define CRIAR_PROJETO_H

/* CRIADO (Projeto CPM, Fase 3). */

/* --------------------------- */
/* compara dois VERTICES pelo id textual das suas tarefas (0 = iguais).
   buscarVertice monta um vertice temporario cujo id e uma Tarefa "chave"
   com apenas o campo id preenchido. */
int comparaVerticeTarefa(void *v1, void *v2){
    pTarefa t1 = (pTarefa) ((pVertice) v1)->id;
    pTarefa t2 = (pTarefa) ((pVertice) v2)->id;
    return strcmp(t1->id, t2->id);
}

/* --------------------------- */
unsigned long hashVerticeTarefa(void *v){
    return hashString(((pTarefa) ((pVertice) v)->id)->id);
}

/* --------------------------- */
/* FuncaoLiberacao das tarefas (usada por destruirGrafo) */
void liberarTarefa(void *info){
    pTarefa tarefa = (pTarefa) info;
    if (tarefa == NULL)
        return;
    free(tarefa->id);
    free(tarefa->descricao);
    free(tarefa);
}

/* --------------------------- */
/* projeto vazio; NULL se faltar memoria (nada fica alocado) */
pDProjeto criarProjeto(void){

    pDProjeto projeto = malloc(sizeof(DProjeto));
    if (projeto == NULL)
        return NULL;

    /* tamanho 0 = tamanho padrao da tabela; ela cresce sozinha (amortizado) */
    projeto->grafo = criarGrafoComHash(0, hashVerticeTarefa, comparaVerticeTarefa);
    if (projeto->grafo == NULL){
        free(projeto);
        return NULL;
    }
    return projeto;
}

#endif
