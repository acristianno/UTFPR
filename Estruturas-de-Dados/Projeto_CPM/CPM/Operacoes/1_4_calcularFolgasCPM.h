#ifndef CALCULAR_FOLGAS_CPM_H
#define CALCULAR_FOLGAS_CPM_H

/* CRIADO (Projeto CPM, Fase 5): folga de cada tarefa.

   void calcularFolgasCPM(pResultadoCPM resultado)

   Pre-condicao: passadas de ida e de volta concluidas.
       folga(v) = LS(v) - ES(v)     (igual a LF(v) - EF(v), pois as duas
                                     diferencas descontam a mesma duracao)
   Tarefa critica <=> folga == 0 (consultada por verticeCritico; nao ha
   campo booleano, D36). A folga nao depende da ordem: percorre o vetor de
   tempos diretamente. O(V), sem memoria extra. */
void calcularFolgasCPM(pResultadoCPM resultado){

    int i;
    for (i = 0; i < resultado->quantidadeTarefas; i++)
        resultado->tempos[i].folga = resultado->tempos[i].LS - resultado->tempos[i].ES;
}

#endif
