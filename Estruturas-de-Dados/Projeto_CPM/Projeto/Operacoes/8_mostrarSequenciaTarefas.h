#ifndef MOSTRAR_SEQUENCIA_TAREFAS_H
#define MOSTRAR_SEQUENCIA_TAREFAS_H

/* CRIADO (Projeto CPM, Fase 4): converte um vetor de vertices devolvido pela
   biblioteca de grafo (ordem topologica ou ciclo) nos ids das tarefas.
   A biblioteca e generica e nao imprime nada; so este modulo sabe que
   vertice->id e uma Tarefa.

   Formato: "A -> B -> C".
   limite <= 0 ou quantidade <= limite: imprime todos.
   Caso contrario imprime os (limite - 1) primeiros, "...", e o ultimo
   (ex.: limite 4: "T1 -> T2 -> T3 -> ... -> T9"), para o modo --resumo.
   Nao imprime quebra de linha. O(quantidade). */
void mostrarSequenciaTarefas(pVertice *vertices, int quantidade, int limite, FILE *saida){

    int i;
    if (vertices == NULL || quantidade <= 0)
        return;

    if (limite <= 0 || quantidade <= limite){
        for (i = 0; i < quantidade; i++)
            fprintf(saida, "%s%s", i == 0 ? "" : " -> ", ((pTarefa) vertices[i]->id)->id);
        return;
    }

    for (i = 0; i < limite - 1; i++)
        fprintf(saida, "%s%s", i == 0 ? "" : " -> ", ((pTarefa) vertices[i]->id)->id);
    fprintf(saida, "%s... -> %s", limite > 1 ? " -> " : "",
            ((pTarefa) vertices[quantidade - 1]->id)->id);
}

#endif
