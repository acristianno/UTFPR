#ifndef VALIDAR_ENTRADAS_CAMINHOS_CPM_H
#define VALIDAR_ENTRADAS_CAMINHOS_CPM_H

/* CRIADO (Projeto CPM, Fase 6): confere, antes da contagem e da enumeracao,
   se projeto, ordenacao e ResultadoCPM sao compativeis entre si. NAO
   recalcula o CPM nem executa o Kahn.

   int validarEntradasCaminhosCPM(pDProjeto projeto,
                                  const ResultadoOrdenacao *ordenacao,
                                  const ResultadoCPM *cpm)

   1) cpm NULL                                            -> CPM_ERRO_PARAMETRO
   2) validarOrdenacaoCPM (Fase 5, reaproveitada): ponteiros, ordenacao
      completa, do proprio projeto (identidade dos ponteiros) e coerente com
      todas as arestas; o DAG fica garantido     -> os codigos dela
   3) cpm vazio ou quantidadeTarefas != V                 -> CPM_ERRO_RESULTADO_INCOMPATIVEL
   4) para cada tarefa (indice ja conferido em 2):
        0 <= duracaoTotal, 0 <= ES <= EF <= LF <= duracaoTotal,
        0 <= LS <= duracaoTotal, EF - ES == duracao ATUAL,
        folga == LS - ES >= 0                             -> CPM_ERRO_RESULTADO_INCOMPATIVEL
      "EF - ES == duracao atual" detecta um resultado desatualizado: se a
      duracao de qualquer tarefa mudou depois do calculo (Fase 8), o
      resultado e recusado em vez de produzir caminhos errados (D46).
   As comparacoes de intervalo vem antes das subtracoes: nenhuma subtracao
   de long long pode estourar, mesmo com um resultado adulterado.

   Limite (pre-condicao, nao conferivel): um cpm de OUTRO projeto com o
   mesmo V e as mesmas duracoes por indice passa nas verificacoes (o
   resultado nao guarda referencia ao projeto, D46).

   Complexidade: O(V + E) (dominada por 2); memoria: o vetor temporario de
   validarOrdenacaoCPM (1 alocacao, liberada nela mesma). */
int validarEntradasCaminhosCPM(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                               const ResultadoCPM *cpm){

    int  codigo;
    pNoh atual;

    if (cpm == NULL)
        return CPM_ERRO_PARAMETRO;

    codigo = validarOrdenacaoCPM(projeto, ordenacao);
    if (codigo != CPM_SUCESSO)
        return codigo;

    if (cpm->tempos == NULL || cpm->quantidadeTarefas != quantidadeTarefas(projeto) ||
        cpm->duracaoTotal < 0)
        return CPM_ERRO_RESULTADO_INCOMPATIVEL;

    for (atual = projeto->grafo->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        pVertice  v = (pVertice) atual->info;
        const TemposTarefa *t = &cpm->tempos[v->indice];
        long long total = cpm->duracaoTotal;
        if (t->ES < 0 || t->EF < t->ES || t->LF < t->EF || t->LF > total ||
            t->LS < 0 || t->LS > total)
            return CPM_ERRO_RESULTADO_INCOMPATIVEL;
        if (t->EF - t->ES != (long long) ((pTarefa) v->id)->duracao ||
            t->folga != t->LS - t->ES || t->folga < 0)
            return CPM_ERRO_RESULTADO_INCOMPATIVEL;
    }
    return CPM_SUCESSO;
}

#endif
