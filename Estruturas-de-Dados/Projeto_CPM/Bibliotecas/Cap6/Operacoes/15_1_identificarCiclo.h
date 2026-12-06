#ifndef IDENTIFICAR_CICLO_H
#define IDENTIFICAR_CICLO_H

/* CRIADO (Projeto CPM, Fase 4 - RF2): identifica UM ciclo concreto depois
   que o Kahn parou sem processar todos os vertices (D19). Iterativa (D20),
   nao altera o grafo (D21), nao imprime (D22).

   int identificarCiclo(pDGrafo grafo, pResultadoOrdenacao resultado)

   Entrada: resultado->ordem / quantidadeOrdenada com os vertices que o Kahn
   processou (resultado de ordenacaoTopologica). resultado->ciclo deve estar
   NULL (o resultado de ordenacaoTopologica ja vem assim antes desta chamada).

   Propriedade usada: quando o Kahn termina antes de processar todos, cada
   vertice NAO processado tem ao menos um predecessor tambem nao processado
   (senao seu grau auxiliar teria chegado a zero e ele teria entrado na fila).
   Logo, partindo de um vertice nao processado e seguindo sempre um
   predecessor nao processado, nunca se fica sem saida; como ha no maximo
   V - quantidadeOrdenada vertices nao processados, um vertice se repete apos
   no maximo esse numero de passos. O trecho entre as duas ocorrencias e um
   ciclo (percorrido no sentido CONTRARIO das arestas).

   Exemplo: percurso E, D, C, B, D  (cada um e predecessor do anterior)
            E so esta bloqueado pelo ciclo: fica de fora.
            trecho D, C, B (sentido inverso) -> ciclo D -> B -> C -> D.
   Autodependencia A -> A: percurso A, A -> ciclo A -> A.

   Resultado (retorno GRAFO_CICLO): resultado->ciclo com quantidadeCiclo
   posicoes; o primeiro e o ultimo vertice sao o mesmo; cada par consecutivo
   e uma aresta u -> v existente; nao ha repeticao intermediaria; o ciclo tem
   quantidadeCiclo - 1 vertices distintos.

   Outros retornos (resultado->ciclo continua NULL e quantidadeCiclo 0; a
   ordem nao e tocada):
   - GRAFO_ERRO_MEMORIA;
   - GRAFO_ERRO_PARAMETRO : grafo/resultado NULL, ordem NULL, ou todos os
                            vertices ja processados (nao ha ciclo a procurar);
   - GRAFO_ERRO_ESTRUTURA : a ordem nao veio do Kahn sobre este grafo
                            (indice invalido ou vertice nao processado sem
                            predecessor nao processado).

   Escolhas deterministicas: comeca no primeiro vertice nao processado da
   ordem de inclusao e segue o primeiro predecessor nao processado da lista
   de predecessores.

   Complexidade: O(V + E) de tempo - marcar os processados O(V), achar o
   inicio O(V); no percurso cada vertice e visitado no maximo uma vez e sua
   lista de predecessores e percorrida no maximo uma vez (total <= E).
   Memoria auxiliar O(V): posicao[V] e o percurso. */

/* marcas do vetor posicao (valores >= 0 = posicao no percurso) */
#define CICLO_PROCESSADO   -2
#define CICLO_NAO_VISITADO -1

int identificarCiclo(pDGrafo grafo, pResultadoOrdenacao resultado){

    int       quantidade, restantes, i, tamanho, inicioCiclo, k;
    int      *posicao;           /* indexado por vertice->indice */
    pVertice *percurso;          /* vertices visitados, em ordem */
    pVertice  atualVertice, proximo;
    pNoh      atual, pred;

    if (resultado == NULL || grafo == NULL || grafo->listaVertices == NULL)
        return GRAFO_ERRO_PARAMETRO;
    resultado->ciclo           = NULL;
    resultado->quantidadeCiclo = 0;

    quantidade = grafo->listaVertices->quantidade;
    restantes  = quantidade - resultado->quantidadeOrdenada;
    if (resultado->ordem == NULL || resultado->quantidadeOrdenada < 0 || restantes <= 0)
        return GRAFO_ERRO_PARAMETRO;

    posicao  = malloc(sizeof(int) * (size_t) quantidade);
    percurso = malloc(sizeof(pVertice) * (size_t) restantes);
    if (posicao == NULL || percurso == NULL){
        free(posicao);
        free(percurso);
        return GRAFO_ERRO_MEMORIA;
    }

    /* 1) marca os processados pelo Kahn */
    for (i = 0; i < quantidade; i++)
        posicao[i] = CICLO_NAO_VISITADO;
    for (i = 0; i < resultado->quantidadeOrdenada; i++){
        int ind = resultado->ordem[i]->indice;
        if (ind < 0 || ind >= quantidade){
            free(posicao); free(percurso);
            return GRAFO_ERRO_ESTRUTURA;
        }
        posicao[ind] = CICLO_PROCESSADO;
    }

    /* 2) primeiro vertice nao processado (ordem de inclusao) */
    atualVertice = NULL;
    for (atual = grafo->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        pVertice v = (pVertice) atual->info;
        if (v->indice < 0 || v->indice >= quantidade){
            free(posicao); free(percurso);
            return GRAFO_ERRO_ESTRUTURA;
        }
        if (posicao[v->indice] == CICLO_NAO_VISITADO){
            atualVertice = v;
            break;
        }
    }

    /* 3) a 5) segue predecessores nao processados ate repetir um vertice */
    tamanho = 0;
    while (atualVertice != NULL && posicao[atualVertice->indice] == CICLO_NAO_VISITADO){
        /* o teste "tamanho < restantes" e garantido pela propriedade acima;
           conferido para que uma entrada incoerente nunca estoure o vetor */
        if (tamanho >= restantes){
            atualVertice = NULL;
            break;
        }
        posicao[atualVertice->indice] = tamanho;
        percurso[tamanho++] = atualVertice;

        proximo = NULL;
        for (pred = atualVertice->listaPredecessores->primeiro; pred != NULL; pred = pred->prox){
            pVertice p = (pVertice) pred->info;
            if (p->indice >= 0 && p->indice < quantidade &&
                posicao[p->indice] != CICLO_PROCESSADO){
                proximo = p;
                break;
            }
        }
        atualVertice = proximo;      /* NULL = sem predecessor pendente */
    }

    if (atualVertice == NULL){       /* ordem incoerente com o grafo */
        free(posicao); free(percurso);
        return GRAFO_ERRO_ESTRUTURA;
    }

    /* 6) o ciclo e o trecho percurso[inicioCiclo .. tamanho-1] */
    inicioCiclo = posicao[atualVertice->indice];
    k = tamanho - inicioCiclo;                   /* vertices distintos do ciclo */

    resultado->ciclo = malloc(sizeof(pVertice) * (size_t) (k + 1));
    if (resultado->ciclo == NULL){
        free(posicao); free(percurso);
        return GRAFO_ERRO_MEMORIA;
    }

    /* 7) e 8) sentido das arestas: o vertice repetido, depois o trecho de
          tras para frente, e de novo o vertice repetido (fechamento) */
    resultado->ciclo[0] = percurso[inicioCiclo];
    for (i = 1; i < k; i++)
        resultado->ciclo[i] = percurso[tamanho - i];
    resultado->ciclo[k] = percurso[inicioCiclo];
    resultado->quantidadeCiclo = k + 1;

    free(posicao);
    free(percurso);
    return GRAFO_CICLO;
}

#endif
