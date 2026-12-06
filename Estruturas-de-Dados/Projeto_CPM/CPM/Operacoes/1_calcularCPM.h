#ifndef CALCULAR_CPM_H
#define CALCULAR_CPM_H

/* CRIADO (Projeto CPM, Fase 5 - RF3, parte 1): CPM completo.

   int calcularCPM(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                   pResultadoCPM resultado)

   Pre-condicoes:
   - "ordenacao" foi produzida por ordenacaoTopologica(projeto->grafo, ...)
     com retorno GRAFO_SUCESSO e o projeto nao mudou desde entao (isso e
     CONFERIDO, ver 1_1; o Kahn nao e executado de novo - D34);
   - o conteudo anterior de "resultado" e descartado SEM ser liberado (como
     em ordenacaoTopologica): chame liberarResultadoCPM antes de reutiliza-lo.

   Retorno:
   - CPM_SUCESSO                   : resultado->tempos com os V tempos
                                     (indexados por vertice->indice) e
                                     resultado->duracaoTotal = maior EF;
   - CPM_ERRO_PARAMETRO            : algum ponteiro NULL;
   - CPM_ERRO_ORDENACAO_INCOMPLETA : ordenacao parcial, com ciclo ou de
                                     tamanho diferente do projeto;
   - CPM_ERRO_ORDENACAO_INVALIDA   : indice invalido ou repetido, vertice
                                     que nao e do projeto, ou uma dependencia
                                     u -> v com v antes de u;
   - CPM_ERRO_DURACAO_INVALIDA     : alguma tarefa com duracao atual < 0;
   - CPM_ERRO_OVERFLOW             : um tempo excederia LLONG_MAX (defensivo:
                                     inalcancavel com V e duracoes int, ver 1_2);
   - CPM_ERRO_MEMORIA              : falta de memoria.
   Em QUALQUER erro o resultado fica vazio (tempos NULL, quantidades 0) e
   nada fica alocado. Em nenhum caso o projeto, as tarefas, o grafo ou a
   ordenacao sao alterados (D35). Sem recursao (D39).

   Etapas: validar (1_1) -> alocar tempos[V] -> ida (1_2) -> volta (1_3)
   -> folgas (1_4).
   Complexidade: O(V + E) de tempo; memoria auxiliar O(V) (o vetor de
   posicoes da validacao, temporario, e o vetor de tempos do resultado). */

/* --------------------------- */
/* deixa o resultado vazio (sem liberar nada) */
void iniciarResultadoCPM(pResultadoCPM resultado){
    resultado->tempos            = NULL;
    resultado->quantidadeTarefas = 0;
    resultado->duracaoTotal      = 0;
}

/* --------------------------- */
int calcularCPM(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, pResultadoCPM resultado){

    int codigo, quantidade;

    if (resultado == NULL)
        return CPM_ERRO_PARAMETRO;
    iniciarResultadoCPM(resultado);

    /* 1) ordenacao completa, do projeto e coerente com as dependencias */
    codigo = validarOrdenacaoCPM(projeto, ordenacao);
    if (codigo != CPM_SUCESSO)
        return codigo;

    /* 2) vetor de tempos (minimo 1 posicao: malloc(0) pode devolver NULL) */
    quantidade = quantidadeTarefas(projeto);
    resultado->tempos = malloc(sizeof(TemposTarefa) * (size_t) (quantidade > 0 ? quantidade : 1));
    if (resultado->tempos == NULL){
        iniciarResultadoCPM(resultado);
        return CPM_ERRO_MEMORIA;
    }
    resultado->quantidadeTarefas = quantidade;

    /* 3) passada de ida: ES, EF e duracao total */
    codigo = calcularIdaCPM(ordenacao, resultado);
    if (codigo != CPM_SUCESSO){
        liberarResultadoCPM(resultado);
        return codigo;
    }

    /* 4) passada de volta: LF e LS;  5) folgas */
    calcularVoltaCPM(ordenacao, resultado);
    calcularFolgasCPM(resultado);
    return CPM_SUCESSO;
}

#endif
