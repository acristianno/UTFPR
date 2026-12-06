#ifndef BUSCAR_VERTICES_INCIDENTES_H
#define BUSCAR_VERTICES_INCIDENTES_H

/* ADAPTADO (Projeto CPM): usa a lista de predecessores do vertice em vez de
   percorrer todos os vertices e as suas adjacencias.
   Custo: antes O(V + E) por chamada; agora O(k log k), k = grau de entrada
   (mais a busca do vertice: O(1) esperado com hash).

   Semantica preservada:
   - devolve uma NOVA lista (o chamador destroi a lista; os vertices continuam
     pertencendo ao grafo) com os vertices u tais que existe a aresta u -> vDest;
   - na MESMA ORDEM do original, que era a ordem de listaVertices: os
     predecessores sao ordenados pelo indice (= ordem de inclusao no grafo);
   - vDest pode ser um vertice temporario contendo apenas o id (o original
     comparava com fc): o vertice do grafo e localizado por buscarVertice;
     se nao existir, a lista devolvida e vazia.
   Novo: retorna NULL se faltar memoria (o original nao verificava). */

/* --------------------------- */
/* ordena ponteiros de vertice pelo indice (usada com qsort) */
int comparaIndiceVertice(const void *a, const void *b){
   int i1 = (*(const pVertice *) a)->indice;
   int i2 = (*(const pVertice *) b)->indice;
   return (i1 > i2) - (i1 < i2);
}

/* --------------------------- */
pDLista buscarVerticesIncidentes(pDGrafo grafo, pVertice vDest, FuncaoComparacao fc){

   pDLista verticesIncidentes = criarLista();
   if (verticesIncidentes == NULL)
      return NULL;

   pVertice vertice = buscarVertice(grafo, vDest->id, fc);
   if (vertice == NULL || vertice->listaPredecessores->quantidade == 0)
      return verticesIncidentes;

   int quantidade = vertice->listaPredecessores->quantidade;
   pVertice *vetor = malloc(quantidade * sizeof(pVertice));
   if (vetor == NULL){
      free(verticesIncidentes);
      return NULL;
   }

   int i = 0;
   pNoh atual = vertice->listaPredecessores->primeiro;
   while (atual != NULL){
      vetor[i++] = (pVertice) atual->info;
      atual = atual->prox;
   }
   qsort(vetor, quantidade, sizeof(pVertice), comparaIndiceVertice);

   for (i = 0; i < quantidade; i++){
      if (!incluirInfo(verticesIncidentes, vetor[i])){
         destruirLista(verticesIncidentes);
         free(verticesIncidentes);
         free(vetor);
         return NULL;
      }
   }

   free(vetor);
   return verticesIncidentes;
}
#endif
