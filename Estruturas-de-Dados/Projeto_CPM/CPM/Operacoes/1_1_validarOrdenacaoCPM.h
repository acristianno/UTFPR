#ifndef VALIDAR_ORDENACAO_CPM_H
#define VALIDAR_ORDENACAO_CPM_H

/* CRIADO (Projeto CPM, Fase 5): confere se a ordenacao recebida e uma
   ordenacao topologica COMPLETA do projeto, sem executar o Kahn de novo
   (D34) e sem tentar corrigi-la.

   int validarOrdenacaoCPM(pDProjeto projeto, const ResultadoOrdenacao *ordenacao)

   Verificacoes, nesta ordem:
   1) projeto, grafo e ordenacao nao NULL                -> CPM_ERRO_PARAMETRO
   2) sem ciclo registrado, quantidadeVertices == V e
      quantidadeOrdenada == V                            -> CPM_ERRO_ORDENACAO_INCOMPLETA
   3) cada posicao da ordem: vertice nao NULL, indice em
      0..V-1 e indice ainda nao visto                    -> CPM_ERRO_ORDENACAO_INVALIDA
      (V indices distintos em 0..V-1 = uma permutacao; posicao[indice] guarda
      a posicao de cada vertice na ordem)
   4) cada vertice do projeto (listaVertices) e EXATAMENTE o ponteiro que esta
      na ordem com o seu indice: assim a ordem nao contem vertices de outro
      projeto (mesmo com indices validos), nem copias   -> CPM_ERRO_ORDENACAO_INVALIDA
   5) para cada aresta u -> v (lista de sucessores de u):
      posicao[u] < posicao[v] (inclui o laco u -> u)    -> CPM_ERRO_ORDENACAO_INVALIDA
   Falta de memoria para o vetor de posicoes              -> CPM_ERRO_MEMORIA

   Nada e alterado; o vetor auxiliar e liberado em todos os retornos.
   As listas de predecessores sao o espelho das de sucessores (invariante
   mantida por incluirAresta), por isso basta conferir uma delas.

   Complexidade: 3) O(V); 4) O(V); 5) cada aresta uma vez, percorrendo as
   listas por ponteiro: O(E). Total O(V + E), memoria auxiliar O(V).
   Nenhuma busca na tabela hash, por posicao em lista ou laco aninhado sobre
   vertices. */
int validarOrdenacaoCPM(pDProjeto projeto, const ResultadoOrdenacao *ordenacao){

    int   quantidade, i, codigo = CPM_SUCESSO;
    int  *posicao;
    pNoh  atual, suc;

    /* 1) */
    if (projeto == NULL || projeto->grafo == NULL || projeto->grafo->listaVertices == NULL ||
        ordenacao == NULL)
        return CPM_ERRO_PARAMETRO;

    /* 2) */
    quantidade = quantidadeTarefas(projeto);
    if (ordenacao->ciclo != NULL || ordenacao->quantidadeCiclo != 0 ||
        ordenacao->quantidadeVertices != quantidade ||
        ordenacao->quantidadeOrdenada != quantidade)
        return CPM_ERRO_ORDENACAO_INCOMPLETA;
    if (quantidade > 0 && ordenacao->ordem == NULL)
        return CPM_ERRO_ORDENACAO_INCOMPLETA;

    posicao = malloc(sizeof(int) * (size_t) (quantidade > 0 ? quantidade : 1));
    if (posicao == NULL)
        return CPM_ERRO_MEMORIA;
    for (i = 0; i < quantidade; i++)
        posicao[i] = -1;

    /* 3) indices validos e unicos */
    for (i = 0; i < quantidade && codigo == CPM_SUCESSO; i++){
        pVertice v = ordenacao->ordem[i];
        if (v == NULL || v->indice < 0 || v->indice >= quantidade || posicao[v->indice] != -1)
            codigo = CPM_ERRO_ORDENACAO_INVALIDA;
        else
            posicao[v->indice] = i;
    }

    /* 4) e 5) vertices do proprio projeto; dependencias respeitadas */
    for (atual = projeto->grafo->listaVertices->primeiro;
         atual != NULL && codigo == CPM_SUCESSO; atual = atual->prox){
        pVertice u = (pVertice) atual->info;
        if (u->indice < 0 || u->indice >= quantidade || ordenacao->ordem[posicao[u->indice]] != u){
            codigo = CPM_ERRO_ORDENACAO_INVALIDA;
            break;
        }
        for (suc = u->listaAdjacencias->primeiro; suc != NULL; suc = suc->prox){
            pVertice w = (pVertice) suc->info;
            if (w->indice < 0 || w->indice >= quantidade ||
                posicao[u->indice] >= posicao[w->indice]){
                codigo = CPM_ERRO_ORDENACAO_INVALIDA;
                break;
            }
        }
    }

    free(posicao);
    return codigo;
}

#endif
