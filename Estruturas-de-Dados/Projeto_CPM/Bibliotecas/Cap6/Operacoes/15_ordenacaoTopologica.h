#ifndef ORDENACAO_TOPOLOGICA_H
#define ORDENACAO_TOPOLOGICA_H

/* CRIADO (Projeto CPM, Fase 4 - RF2): ordenacao topologica pelo algoritmo
   de Kahn, usando a Fila do Cap4 (FIFO, O(1) por operacao).

   int ordenacaoTopologica(pDGrafo grafo, pResultadoOrdenacao resultado)

   Retorno:
   - GRAFO_SUCESSO        : todos os vertices ordenados (o grafo e aciclico);
                            resultado->ordem tem os V vertices; sem ciclo.
   - GRAFO_CICLO          : o grafo tem ao menos um ciclo; resultado->ordem
                            guarda a ordenacao PARCIAL (os vertices que o Kahn
                            conseguiu processar, em ordem valida) e
                            resultado->ciclo, um ciclo concreto (identificarCiclo).
   - GRAFO_ERRO_MEMORIA   : falta de memoria; resultado vazio, nada alocado.
   - GRAFO_ERRO_PARAMETRO : grafo ou resultado NULL; resultado (se houver) vazio.
   - GRAFO_ERRO_ESTRUTURA : indices dos vertices fora de 0..V-1 ou repetidos
                            (o grafo nao foi montado por incluirVertice);
                            resultado vazio.
   O conteudo anterior de "resultado" e descartado SEM ser liberado: chame
   liberarResultadoOrdenacao antes de reutiliza-lo.

   O grafo NAO e alterado (D17, D21): os graus de entrada sao copiados para
   um vetor auxiliar indexado por vertice->indice (0..V-1, estavel porque
   nao existe exclusao de vertices; a validade e conferida na copia).
   Nenhuma recursao (D20); nada e impresso (D22).

   Desempate (D24): a fila e FIFO. Entram primeiro os vertices de grau de
   entrada zero na ordem de inclusao no grafo; depois, cada sucessor entra
   quando seu grau auxiliar chega a zero, na ordem da lista de sucessores.

   Complexidade: O(V + E) de tempo (cada vertice entra e sai da fila uma vez
   e cada aresta e examinada uma vez, percorrendo a lista de sucessores por
   ponteiro); memoria auxiliar O(V) (graus, ordem e no maximo V nos na fila). */

/* --------------------------- */
/* deixa o resultado vazio (sem liberar nada) */
void iniciarResultadoOrdenacao(pResultadoOrdenacao resultado, int quantidadeVertices){
    resultado->ordem              = NULL;
    resultado->quantidadeOrdenada = 0;
    resultado->quantidadeVertices = quantidadeVertices;
    resultado->ciclo              = NULL;
    resultado->quantidadeCiclo    = 0;
}

/* --------------------------- */
int ordenacaoTopologica(pDGrafo grafo, pResultadoOrdenacao resultado){

    int       quantidade, i;
    int       faltouMemoria = 0;
    int      *grausRestantes;
    pDFila    fila;
    pNoh      atual, suc;

    if (resultado == NULL)
        return GRAFO_ERRO_PARAMETRO;
    if (grafo == NULL || grafo->listaVertices == NULL){
        iniciarResultadoOrdenacao(resultado, 0);
        return GRAFO_ERRO_PARAMETRO;
    }

    quantidade = grafo->listaVertices->quantidade;
    iniciarResultadoOrdenacao(resultado, quantidade);

    /* 1) e 3) vetores auxiliares (minimo 1 posicao: malloc(0) pode ser NULL) */
    grausRestantes  = malloc(sizeof(int) * (size_t) (quantidade > 0 ? quantidade : 1));
    resultado->ordem = malloc(sizeof(pVertice) * (size_t) (quantidade > 0 ? quantidade : 1));
    if (grausRestantes == NULL || resultado->ordem == NULL){
        free(grausRestantes);
        free(resultado->ordem);
        iniciarResultadoOrdenacao(resultado, quantidade);
        return GRAFO_ERRO_MEMORIA;
    }

    /* 4) copia dos graus de entrada, conferindo que cada indice e unico e
          esta em 0..V-1 (acesso direto ao vetor sem risco de estouro) */
    for (i = 0; i < quantidade; i++)
        grausRestantes[i] = -1;
    for (atual = grafo->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        pVertice v = (pVertice) atual->info;
        if (v->indice < 0 || v->indice >= quantidade ||
            grausRestantes[v->indice] != -1 || v->grauEntrada < 0){
            free(grausRestantes);
            free(resultado->ordem);
            iniciarResultadoOrdenacao(resultado, quantidade);
            return GRAFO_ERRO_ESTRUTURA;
        }
        grausRestantes[v->indice] = v->grauEntrada;
    }

    /* 2) fila do Cap4 */
    fila = criarFila();
    if (fila == NULL){
        free(grausRestantes);
        free(resultado->ordem);
        iniciarResultadoOrdenacao(resultado, quantidade);
        return GRAFO_ERRO_MEMORIA;
    }

    /* 5) vertices sem predecessores, na ordem de inclusao */
    for (atual = grafo->listaVertices->primeiro; atual != NULL && !faltouMemoria; atual = atual->prox){
        pVertice v = (pVertice) atual->info;
        if (grausRestantes[v->indice] == 0 && !enfileirarInfo(fila, v))
            faltouMemoria = 1;
    }

    /* 6) Kahn */
    while (!faltouMemoria && filaVazia(fila) != 0){   /* filaVazia devolve a quantidade */
        pVertice v = (pVertice) desenfileirarInfo(fila);
        resultado->ordem[resultado->quantidadeOrdenada++] = v;

        for (suc = v->listaAdjacencias->primeiro; suc != NULL && !faltouMemoria; suc = suc->prox){
            pVertice w = (pVertice) suc->info;
            grausRestantes[w->indice]--;
            if (grausRestantes[w->indice] == 0 && !enfileirarInfo(fila, w))
                faltouMemoria = 1;
        }
    }

    destruirFila(fila);                /* so referencias: nao libera vertices */
    free(grausRestantes);
    if (faltouMemoria){
        free(resultado->ordem);
        iniciarResultadoOrdenacao(resultado, quantidade);
        return GRAFO_ERRO_MEMORIA;
    }

    /* 7) e 8) todos processados: ordenacao completa */
    if (resultado->quantidadeOrdenada == quantidade)
        return GRAFO_SUCESSO;

    /* 9) sobrou vertice: existe ciclo; identifica um ciclo concreto a partir
          dos vertices nao processados (a ordem parcial e preservada) */
    i = identificarCiclo(grafo, resultado);
    if (i != GRAFO_CICLO){
        liberarResultadoOrdenacao(resultado);
        return i;                      /* GRAFO_ERRO_MEMORIA (ou ESTRUTURA) */
    }
    return GRAFO_CICLO;
}

#endif
