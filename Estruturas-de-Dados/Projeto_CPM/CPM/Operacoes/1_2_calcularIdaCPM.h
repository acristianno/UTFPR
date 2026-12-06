#ifndef CALCULAR_IDA_CPM_H
#define CALCULAR_IDA_CPM_H

/* CRIADO (Projeto CPM, Fase 5): passada de ida (ES, EF, duracao total).

   int calcularIdaCPM(const ResultadoOrdenacao *ordenacao, pResultadoCPM resultado)

   Pre-condicao: ordenacao conferida por validarOrdenacaoCPM e
   resultado->tempos alocado com resultado->quantidadeTarefas (== V) posicoes.

   Percorre a ordem topologica do PRIMEIRO ao ULTIMO vertice:
       ES(v) = max{ EF(u) : u -> v }   (0 se v nao tem predecessores)
       EF(v) = ES(v) + d(v)            (d = duracao ATUAL da tarefa)
       duracaoTotal = max EF
   Quando v e processado, todos os seus predecessores ja vieram antes na
   ordem, entao os EF que v le ja estao calculados. Os predecessores sao
   lidos direto de v->listaPredecessores, por ponteiro, e os tempos por
   vertice->indice: nenhuma busca na tabela hash nem por posicao em lista.

   Aritmetica: d e convertido para long long ANTES da soma. Antes de somar
   confere-se ES > LLONG_MAX - d (CPM_ERRO_OVERFLOW): nada estoura em
   silencio. Com os tipos atuais esse erro e INALCANCAVEL: ES e a soma das
   duracoes de um caminho com no maximo V <= INT_MAX tarefas de duracao
   <= INT_MAX, logo EF <= INT_MAX * INT_MAX < 2^62 < LLONG_MAX (2^63 - 1).
   A verificacao fica como protecao se esses tipos mudarem.
   Duracao atual negativa (nao deveria existir: a leitura a recusa) ->
   CPM_ERRO_DURACAO_INVALIDA. Em erro, tempos ficam parciais: quem chama
   (calcularCPM) libera o resultado.

   Complexidade: cada vertice uma vez e cada aresta uma vez (na lista de
   predecessores do seu destino): O(V + E). Sem memoria extra. */
int calcularIdaCPM(const ResultadoOrdenacao *ordenacao, pResultadoCPM resultado){

    int        i;
    pNoh       pred;
    long long  duracaoTotal = 0;

    for (i = 0; i < resultado->quantidadeTarefas; i++){
        pVertice  v       = ordenacao->ordem[i];
        long long duracao = (long long) ((pTarefa) v->id)->duracao;
        long long ES      = 0;

        if (duracao < 0)
            return CPM_ERRO_DURACAO_INVALIDA;

        for (pred = v->listaPredecessores->primeiro; pred != NULL; pred = pred->prox){
            long long EFpred = resultado->tempos[((pVertice) pred->info)->indice].EF;
            if (EFpred > ES)
                ES = EFpred;
        }

        if (ES > LLONG_MAX - duracao)
            return CPM_ERRO_OVERFLOW;

        resultado->tempos[v->indice].ES = ES;
        resultado->tempos[v->indice].EF = ES + duracao;
        if (ES + duracao > duracaoTotal)
            duracaoTotal = ES + duracao;
    }

    resultado->duracaoTotal = duracaoTotal;
    return CPM_SUCESSO;
}

#endif
