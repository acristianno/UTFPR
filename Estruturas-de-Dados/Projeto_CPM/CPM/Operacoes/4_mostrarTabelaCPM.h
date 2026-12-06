#ifndef MOSTRAR_TABELA_CPM_H
#define MOSTRAR_TABELA_CPM_H

/* CRIADO (Projeto CPM, Fase 5): tabela PRELIMINAR dos tempos, so para
   conferir os calculos (o relatorio definitivo do RF4, ordenado pelo ES, e
   da Fase 7).

   int mostrarTabelaCPM(pDProjeto projeto, const ResultadoCPM *resultado, FILE *saida)

   Tarefas na ordem de declaracao do arquivo (listaVertices), sem ordenar.
   Colunas: Tarefa, ES, EF, LS, LF, Folga, Critica ("Sim" <=> folga == 0).
   Larguras minimas iguais as do exemplo; crescem com o id mais longo e com
   o numero de algarismos da duracao total (o maior valor da tabela).
   Ordem de declaracao aprovada TEMPORARIAMENTE (D44): na Fase 7 o relatorio
   definitivo do RF4 sera ordenado pelo inicio mais cedo (ES).
   Retorna CPM_SUCESSO, ou CPM_ERRO_PARAMETRO (nada impresso) se algum
   argumento for NULL ou o resultado nao tiver o tamanho do projeto.
   O(V) (duas passadas pela lista de vertices). */
int mostrarTabelaCPM(pDProjeto projeto, const ResultadoCPM *resultado, FILE *saida){

    int        largId = 6, largNum = 4, largFolga = 7, digitos = 1;
    long long  maior;
    pNoh       atual;

    if (projeto == NULL || resultado == NULL || resultado->tempos == NULL || saida == NULL ||
        resultado->quantidadeTarefas != quantidadeTarefas(projeto))
        return CPM_ERRO_PARAMETRO;

    for (atual = projeto->grafo->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        int n = (int) strlen(((pTarefa) ((pVertice) atual->info)->id)->id);
        if (n > largId)
            largId = n;
    }
    for (maior = resultado->duracaoTotal; maior >= 10; maior /= 10)
        digitos++;
    if (digitos > largNum)   largNum   = digitos;
    if (digitos > largFolga) largFolga = digitos;

    fprintf(saida, "%-*s %*s %*s %*s %*s %*s %9s\n", largId, "Tarefa",
            largNum, "ES", largNum, "EF", largNum, "LS", largNum, "LF", largFolga, "Folga", "Critica");
    for (atual = projeto->grafo->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        pVertice v = (pVertice) atual->info;
        const TemposTarefa *t = &resultado->tempos[v->indice];
        fprintf(saida, "%-*s %*lld %*lld %*lld %*lld %*lld %9s\n", largId, ((pTarefa) v->id)->id,
                largNum, t->ES, largNum, t->EF, largNum, t->LS, largNum, t->LF,
                largFolga, t->folga, t->folga == 0 ? "Sim" : "Nao");
    }
    return CPM_SUCESSO;
}

#endif
