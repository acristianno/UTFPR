#ifndef COMPARAR_TAREFAS_CRITICAS_H
#define COMPARAR_TAREFAS_CRITICAS_H

/* CRIADO (Projeto CPM, Fase 8 - RF6): mudancas na classificacao das
   tarefas (D91). Complementa (nao substitui) a comparacao exata dos
   caminhos (2_): duas simulacoes podem ter as mesmas tarefas criticas e
   caminhos diferentes.

   int compararTarefasCriticas(const ResultadoCPM *antes,
                               const ResultadoCPM *depois,
                               pComparacaoCriticas c)

   Percorre os indices 0..V-1 dos dois vetores (o mesmo indice e a mesma
   tarefa, pois os dois resultados sao do mesmo projeto - pre-condicao).
   Critica <=> folga == 0 (D36). Conta tambem as tarefas com algum tempo
   (ES, EF, LS, LF, folga) diferente.
   Retorno: SIMULACAO_SUCESSO, ou SIMULACAO_ERRO_PARAMETRO (NULL, resultado
   vazio ou tamanhos diferentes; c zerada).
   Complexidade: O(V); memoria O(1). Os ids das tarefas que mudaram sao
   lidos do projeto so na apresentacao (4_), sem listas auxiliares. */
int compararTarefasCriticas(const ResultadoCPM *antes, const ResultadoCPM *depois,
                            pComparacaoCriticas c){
    int i;

    if (c == NULL)
        return SIMULACAO_ERRO_PARAMETRO;
    c->antes = c->depois = c->mantidas = c->tornaram = c->deixaram = c->temposAlterados = 0;
    if (antes == NULL || depois == NULL || antes->tempos == NULL || depois->tempos == NULL ||
        antes->quantidadeTarefas != depois->quantidadeTarefas)
        return SIMULACAO_ERRO_PARAMETRO;

    for (i = 0; i < antes->quantidadeTarefas; i++){
        const TemposTarefa *ta = &antes->tempos[i];
        const TemposTarefa *td = &depois->tempos[i];
        int ca = ta->folga == 0, cd = td->folga == 0;
        c->antes    += ca;
        c->depois   += cd;
        c->mantidas += ca && cd;
        c->tornaram += !ca && cd;
        c->deixaram += ca && !cd;
        if (ta->ES != td->ES || ta->EF != td->EF || ta->LS != td->LS ||
            ta->LF != td->LF || ta->folga != td->folga)
            c->temposAlterados++;
    }
    return SIMULACAO_SUCESSO;
}

#endif
