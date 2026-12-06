#ifndef ORDENAR_TAREFAS_ES_H
#define ORDENAR_TAREFAS_ES_H

/* CRIADO (Projeto CPM, Fase 7 - RF4): tarefas ordenadas pelo inicio mais
   cedo (ES), com Heap Binario minimo (D69) e desempate pela posicao na
   ordenacao topologica (D70). A ordenacao topologica NAO garante ES
   crescente (ex.: A(5) -> C, B(1) -> D: ordem A B C D, ES 0 0 5 1).

   Estrategia (D68):
   1. registros {vertice, ES, posicao} a partir da ordenacao recebida, O(V);
   2. vetor de ponteiros para os registros e build-heap, O(V);
   3. V extracoes do minimo, O(log V) cada, gravando o vertice num vetor
      novo (o resultado), O(V log V);
   4. registros, vetor do heap e descritor sao liberados.
   Total O(V log V); memoria auxiliar O(V): 24 + 8 bytes por tarefa
   (temporarios) + 8 bytes por tarefa (resultado). 4 alocacoes, todas antes
   de qualquer processamento; nenhuma recursao. */

/* --------------------------- */
int compararItensRelatorio(void *a, void *b){
    pItemOrdenacaoRelatorio x = (pItemOrdenacaoRelatorio) a;
    pItemOrdenacaoRelatorio y = (pItemOrdenacaoRelatorio) b;
    if (x->ES < y->ES) return -1;
    if (x->ES > y->ES) return 1;
    if (x->posicaoTopologica < y->posicaoTopologica) return -1;
    if (x->posicaoTopologica > y->posicaoTopologica) return 1;
    return 0;
}

/* --------------------------- */
void iniciarOrdemRelatorio(pOrdemRelatorio ordem){
    if (ordem == NULL)
        return;
    ordem->vertices   = NULL;
    ordem->quantidade = 0;
}

void liberarOrdemRelatorio(pOrdemRelatorio ordem){
    if (ordem == NULL)
        return;
    free(ordem->vertices);
    iniciarOrdemRelatorio(ordem);
}

/* --------------------------- */
int prepararItensRelatorio(const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpm,
                           pItemOrdenacaoRelatorio itens){
    int i, V;
    if (ordenacao == NULL || cpm == NULL || itens == NULL || cpm->tempos == NULL)
        return RELATORIO_ERRO_PARAMETRO;
    V = ordenacao->quantidadeOrdenada;
    for (i = 0; i < V; i++){
        pVertice v = ordenacao->ordem[i];
        if (v == NULL || v->indice < 0 || v->indice >= cpm->quantidadeTarefas)
            return RELATORIO_ERRO_PARAMETRO;
        itens[i].vertice           = v;
        itens[i].ES                = cpm->tempos[v->indice].ES;
        itens[i].posicaoTopologica = i;
    }
    return RELATORIO_SUCESSO;
}

/* --------------------------- */
int ordenarTarefasES(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                     const ResultadoCPM *cpm, pOrdemRelatorio ordem){

    pItemOrdenacaoRelatorio itens;
    void    **ponteiros;
    pVertice *vertices;
    pDHeap    heap;
    int       V, i, tamanho;

    iniciarOrdemRelatorio(ordem);
    if (projeto == NULL || ordenacao == NULL || cpm == NULL || ordem == NULL ||
        ordenacao->ordem == NULL || ordenacao->ciclo != NULL || cpm->tempos == NULL)
        return RELATORIO_ERRO_PARAMETRO;
    V = quantidadeTarefas(projeto);
    if (ordenacao->quantidadeOrdenada != V || ordenacao->quantidadeVertices != V ||
        cpm->quantidadeTarefas != V)
        return RELATORIO_ERRO_PARAMETRO;

    tamanho   = V > 0 ? V : 1;               /* V = 0: vetores de 1 posicao */
    itens     = (pItemOrdenacaoRelatorio) malloc(sizeof(ItemOrdenacaoRelatorio) * (size_t) tamanho);
    ponteiros = (void **) malloc(sizeof(void *) * (size_t) tamanho);
    vertices  = (pVertice *) malloc(sizeof(pVertice) * (size_t) tamanho);
    heap      = criarHeap(compararItensRelatorio);
    if (itens == NULL || ponteiros == NULL || vertices == NULL || heap == NULL){
        free(itens); free(ponteiros); free(vertices); destruirHeap(heap);
        return RELATORIO_ERRO_MEMORIA;
    }

    if (prepararItensRelatorio(ordenacao, cpm, itens) != RELATORIO_SUCESSO){
        free(itens); free(ponteiros); free(vertices); destruirHeap(heap);
        return RELATORIO_ERRO_PARAMETRO;
    }
    for (i = 0; i < V; i++)
        ponteiros[i] = &itens[i];

    construirHeap(heap, ponteiros, V);                  /* O(V) */
    for (i = 0; i < V; i++)                             /* O(V log V) */
        vertices[i] = ((pItemOrdenacaoRelatorio) extrairMinimo(heap))->vertice;

    destruirHeap(heap);
    free(ponteiros);
    free(itens);
    ordem->vertices   = vertices;
    ordem->quantidade = V;
    return RELATORIO_SUCESSO;
}

#endif
