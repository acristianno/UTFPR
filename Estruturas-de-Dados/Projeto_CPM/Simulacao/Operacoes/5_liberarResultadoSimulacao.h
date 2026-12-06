#ifndef LIBERAR_RESULTADO_SIMULACAO_H
#define LIBERAR_RESULTADO_SIMULACAO_H

/* CRIADO (Projeto CPM, Fase 8 - RF6): libera o CPM simulado (unica parte
   alocada do resultado) e deixa o resultado vazio. Nao toca no projeto, nas
   tarefas, no grafo, na ordenacao nem no CPM original. Aceita NULL e
   chamadas repetidas. O(1). */
void liberarResultadoSimulacao(pResultadoSimulacao sim){
    if (sim == NULL)
        return;
    liberarResultadoCPM(&sim->cpmSimulado);
    iniciarResultadoSimulacao(sim);
}

#endif
