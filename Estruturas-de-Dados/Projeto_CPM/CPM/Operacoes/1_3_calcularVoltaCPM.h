#ifndef CALCULAR_VOLTA_CPM_H
#define CALCULAR_VOLTA_CPM_H

/* CRIADO (Projeto CPM, Fase 5): passada de volta (LF, LS).

   void calcularVoltaCPM(const ResultadoOrdenacao *ordenacao, pResultadoCPM resultado)

   Pre-condicao: calcularIdaCPM concluida com sucesso sobre o mesmo
   resultado (duracaoTotal ja conhecida).

   Percorre a MESMA ordem topologica, do ULTIMO ao PRIMEIRO vertice (sem
   criar outra ordenacao):
       LF(v) = min{ LS(w) : v -> w }   (duracao total se v nao tem sucessores)
       LS(v) = LF(v) - d(v)
   Quando v e processado, todos os seus sucessores vieram depois na ordem e
   ja tem LS. Todas as tarefas finais (sem sucessores) partem da MESMA
   duracao total global (sem vertice artificial de fim, D37): num componente
   mais curto que o projeto, as tarefas ficam com folga > 0.

   Sem overflow possivel: os valores lidos estao entre 0 e duracaoTotal, e
   LF(v) >= EF(v) >= d(v) num DAG, logo 0 <= LS(v) <= LF(v).

   Complexidade: cada vertice uma vez e cada aresta uma vez (na lista de
   sucessores da sua origem, por ponteiro): O(V + E). Sem memoria extra. */
void calcularVoltaCPM(const ResultadoOrdenacao *ordenacao, pResultadoCPM resultado){

    int   i;
    pNoh  suc;

    for (i = resultado->quantidadeTarefas - 1; i >= 0; i--){
        pVertice  v       = ordenacao->ordem[i];
        long long duracao = (long long) ((pTarefa) v->id)->duracao;
        long long LF      = resultado->duracaoTotal;

        for (suc = v->listaAdjacencias->primeiro; suc != NULL; suc = suc->prox){
            long long LSsuc = resultado->tempos[((pVertice) suc->info)->indice].LS;
            if (LSsuc < LF)
                LF = LSsuc;
        }

        resultado->tempos[v->indice].LF = LF;
        resultado->tempos[v->indice].LS = LF - duracao;
    }
}

#endif
