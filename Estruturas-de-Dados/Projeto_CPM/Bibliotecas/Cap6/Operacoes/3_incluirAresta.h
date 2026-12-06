#ifndef INCLUIR_ARESTA_H
#define INCLUIR_ARESTA_H

/* ADAPTADO (Projeto CPM):
   - grafo DIRIGIDO: a aresta origem -> destino coloca destino na lista de
     sucessores (listaAdjacencias) da origem e origem na lista de predecessores
     do destino; atualiza grau (saida) da origem e grauEntrada do destino;
   - arestas repetidas sao recusadas (GRAFO_JA_EXISTE):
       * grafo com hash: consulta a tabela de arestas, O(1) esperado;
       * grafo sem hash: percorre a MENOR entre a lista de sucessores da
         origem e a de predecessores do destino, O(min(grau, grauEntrada));
   - lacos (v -> v) sao aceitos: representam um ciclo e serao detectados
     pela ordenacao topologica;
   - retorna GRAFO_SUCESSO, GRAFO_JA_EXISTE, GRAFO_NAO_ENCONTRADO (algum dos
     vertices nao existe) ou GRAFO_ERRO_MEMORIA. Em qualquer erro o grafo fica
     exatamente como estava (sucessores, predecessores e graus consistentes).
   - a mensagem "Erro! Um dos vertices e NULL" deixou de ser impressa. */

/* --------------------------- */
int incluirAresta (pDGrafo grafo, void *idOrig, void *idDest, FuncaoComparacao fc){

   pVertice vOrig, vDest;
   vOrig = buscarVertice(grafo, idOrig, fc);
   vDest = buscarVertice(grafo, idDest, fc);

   if (vOrig == NULL || vDest == NULL)
       return GRAFO_NAO_ENCONTRADO;

   pAresta aresta = NULL;

   if (grafo->tabelaArestas != NULL){
       Aresta chave;
       chave.origem  = vOrig;
       chave.destino = vDest;
       if (buscarInfoHash(grafo->tabelaArestas, &chave) != NULL)
           return GRAFO_JA_EXISTE;

       aresta = malloc(sizeof(Aresta));
       if (aresta == NULL)
           return GRAFO_ERRO_MEMORIA;
       aresta->origem  = vOrig;
       aresta->destino = vDest;
       if (incluirInfoHash(grafo->tabelaArestas, aresta) != HASH_SUCESSO){
           free(aresta);
           return GRAFO_ERRO_MEMORIA;
       }
   }
   else {
       /* sem hash: procura na menor lista, comparando ponteiros */
       pNoh atual;
       pVertice procurado;
       if (vOrig->listaAdjacencias->quantidade <= vDest->listaPredecessores->quantidade){
           atual     = vOrig->listaAdjacencias->primeiro;
           procurado = vDest;
       } else {
           atual     = vDest->listaPredecessores->primeiro;
           procurado = vOrig;
       }
       while (atual != NULL){
           if (atual->info == procurado)
               return GRAFO_JA_EXISTE;
           atual = atual->prox;
       }
   }

   // implementacao de grafo dirigido
   if (!incluirInfo(vOrig->listaAdjacencias, vDest)){
       if (aresta != NULL){
           excluirInfoHash(grafo->tabelaArestas, aresta);
           free(aresta);
       }
       return GRAFO_ERRO_MEMORIA;
   }
   if (!incluirInfo(vDest->listaPredecessores, vOrig)){
       /* desfaz a inclusao do sucessor (era o ultimo da lista) */
       excluirInfoPos(vOrig->listaAdjacencias, vOrig->listaAdjacencias->quantidade);
       if (aresta != NULL){
           excluirInfoHash(grafo->tabelaArestas, aresta);
           free(aresta);
       }
       return GRAFO_ERRO_MEMORIA;
   }

   vOrig->grau++;
   vDest->grauEntrada++;
   grafo->quantidadeArestas++;
   return GRAFO_SUCESSO;
}

#endif
