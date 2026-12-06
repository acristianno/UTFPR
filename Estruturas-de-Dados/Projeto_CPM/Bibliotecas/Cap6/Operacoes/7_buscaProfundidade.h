#ifndef BUSCA_PROFUNDIDADE_H
#define BUSCA_PROFUNDIDADE_H

/* ADAPTADO (Projeto CPM): (void) grafo marca o parametro nao usado no
   original (aviso de -Wextra); verificacao de falha de alocacao; a pilha e a
   lista auxiliares agora sao liberadas ao final (antes vazavam).
   Algoritmo inalterado (continua O(V^2) por usar contemInfo em visitados;
   nao e usado pelo CPM). */

/* --------------------------- */
void buscaEmProfundidade(pDGrafo grafo, pVertice inicio,
                        FuncaoComparacao fc, FuncaoImpressao fi){

    pDPilha pendentes = criarPilha();
    pDLista visitados = criarLista();

    (void) grafo;
    if (pendentes == NULL || visitados == NULL){
       destruirPilha(pendentes);
       if (visitados != NULL) free(visitados);
       return;
    }

    empilharInfo(pendentes, inicio);
    while(pilhaVazia(pendentes) > 0){
       // repetir enquanto a pilha não ficar vazia

       pVertice vAtual = desempilharInfo(pendentes);
       if (contemInfo(visitados, vAtual, fc) == 0){

          fi(vAtual);
          incluirInfo(visitados, vAtual);
          int cont = 1;
          while(cont <= vAtual->listaAdjacencias->quantidade){
             pVertice vAdj;
             vAdj = buscarInfoPos(vAtual->listaAdjacencias, cont);
             if (contemInfo(visitados, vAdj, fc) == 0)
                empilharInfo(pendentes, vAdj);

             cont++;
          }
       }
    }
    destruirPilha(pendentes);
    destruirLista(visitados);
    free(visitados);
}

#endif
