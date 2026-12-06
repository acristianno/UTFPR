#ifndef LIBERAR_RESULTADO_CPM_H
#define LIBERAR_RESULTADO_CPM_H

/* CRIADO (Projeto CPM, Fase 5): libera o vetor de tempos de um ResultadoCPM.

   So o vetor "tempos" pertence ao resultado. NAO sao liberados nem
   alterados: a struct ResultadoCPM (de quem a declarou), o projeto, as
   tarefas, o grafo e a ordenacao topologica. Outros resultados CPM do mesmo
   projeto nao sao afetados (D38).

   Depois da chamada o resultado fica vazio (NULL, 0, 0): chamar de novo e
   seguro (mesmo padrao de liberarResultadoOrdenacao). Aceita NULL. O(1). */
void liberarResultadoCPM(pResultadoCPM resultado){

    if (resultado == NULL)
        return;
    free(resultado->tempos);
    iniciarResultadoCPM(resultado);
}

#endif
