#ifndef BUSCAR_TEMPOS_TAREFA_H
#define BUSCAR_TEMPOS_TAREFA_H

/* CRIADO (Projeto CPM, Fase 5): consultas a um ResultadoCPM.

   Pre-condicao comum: o resultado foi calculado sobre o projeto ao qual o
   vertice (ou o id) pertence, e o projeto nao mudou desde entao.
   Os indices guardados so valem para o projeto do calculo (D46): um vertice
   de OUTRO projeto com indice no intervalo devolveria tempos errados sem
   erro, por isso nunca deve ser usado. Os tempos refletem as duracoes do
   momento do calculo; alterar uma duracao exige um novo calcularCPM. Com o
   vertice em maos, o acesso e direto por vertice->indice (O(1)); a tabela
   hash so e usada quando a consulta parte do id (texto) da tarefa.
   Os ponteiros devolvidos apontam para dentro do resultado (somente
   leitura) e valem ate liberarResultadoCPM. */

/* --------------------------- */
/* tempos do vertice; NULL se resultado vazio, vertice NULL ou indice fora
   de 0..quantidadeTarefas-1. O(1). */
const TemposTarefa* buscarTemposVertice(const ResultadoCPM *resultado, pVertice vertice){
    if (resultado == NULL || resultado->tempos == NULL || vertice == NULL ||
        vertice->indice < 0 || vertice->indice >= resultado->quantidadeTarefas)
        return NULL;
    return &resultado->tempos[vertice->indice];
}

/* --------------------------- */
/* tempos da tarefa com o id dado; NULL se nao existir. O(1) esperado. */
const TemposTarefa* buscarTemposTarefa(pDProjeto projeto, const ResultadoCPM *resultado, const char *id){
    if (projeto == NULL || id == NULL)
        return NULL;
    return buscarTemposVertice(resultado, buscarVerticeTarefa(projeto, id));
}

/* --------------------------- */
/* 1 = critica (folga 0); 0 = nao critica; CPM_ERRO_PARAMETRO se invalido.
   Atencao: o erro e negativo (verdadeiro num "if"); compare com == 1. O(1). */
int verticeCritico(const ResultadoCPM *resultado, pVertice vertice){
    const TemposTarefa *t = buscarTemposVertice(resultado, vertice);
    if (t == NULL)
        return CPM_ERRO_PARAMETRO;
    return t->folga == 0;
}

/* --------------------------- */
int tarefaCritica(pDProjeto projeto, const ResultadoCPM *resultado, const char *id){
    const TemposTarefa *t = buscarTemposTarefa(projeto, resultado, id);
    if (t == NULL)
        return CPM_ERRO_PARAMETRO;
    return t->folga == 0;
}

/* --------------------------- */
/* quantidade de tarefas com folga zero (derivada, nao armazenada). O(V).
   Resultado vazio de um projeto sem tarefas (tempos != NULL, V = 0) -> 0. */
int contarTarefasCriticas(const ResultadoCPM *resultado){
    int i, criticas = 0;
    if (resultado == NULL || resultado->tempos == NULL)
        return CPM_ERRO_PARAMETRO;
    for (i = 0; i < resultado->quantidadeTarefas; i++)
        if (resultado->tempos[i].folga == 0)
            criticas++;
    return criticas;
}

#endif
