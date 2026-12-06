#ifndef EXISTE_CAMINHO_H
#define EXISTE_CAMINHO_H

/* ADAPTADO (Projeto CPM): corrigidos os vazamentos de memoria.
   - a lista devolvida por buscarVerticesIncidentes agora e liberada em todos
     os retornos de existeCaminhoRecursivo;
   - a lista destVisitados e criada so depois de validar os vertices e e
     liberada ao final de existeCaminho;
   - falhas de alocacao: retorna GRAFO_ERRO_MEMORIA (-2). Os demais retornos
     sao os originais: 1 = existe caminho, 0 = nao existe.
   Estrategia, recursao e ordem de visita inalteradas. Limitacao herdada: a
   profundidade da recursao pode chegar a V (nao usar em grafos grandes). */

/* ----------------------------------------------------------------
A estratégia empregada para a verificação de existência do caminho
parte do vértice de destino e procede com a busca pelos vértices
que incidem sobre este, e assim sucessivamente, até o momento
que um dos vértices incidentes seja o vértice de origem.
Resumindo, a busca é feita no sentido do vértice de destino para o
vértice de origem.
-------------------------------------------------------------------*/
int existeCaminhoRecursivo(pDGrafo grafo, pVertice vOrig,
                           pVertice vDest, pDLista destVisitados,
                           FuncaoComparacao fc){

   // encontrou o caminho se o vertice de destino coincidir com o de origem
   if(fc(vOrig,vDest) == 0)
      return 1;

   // busca todos os vértices que levam a vDestino e
   // dispara uma chamada recursiva para cada um deles
   pDLista verticesIncidentes = buscarVerticesIncidentes(grafo, vDest, fc);
   if (verticesIncidentes == NULL)
       return GRAFO_ERRO_MEMORIA;

   if (verticesIncidentes->quantidade == 0){
       // não é um caminho possível
       free(verticesIncidentes);          /* lista vazia: so o descritor */
       return 0;
   }

   int flag = 0;
   if (!incluirInfo(destVisitados, vDest))
       flag = GRAFO_ERRO_MEMORIA;

   int cont = 1;
   while(flag == 0 && cont <= verticesIncidentes->quantidade){
       pVertice vIncidente = buscarInfoPos(verticesIncidentes, cont);

       if (contemInfo(destVisitados, vIncidente, fc) == 0){
           /* 1 = achou; GRAFO_ERRO_MEMORIA = falha: ambos encerram o laco */
           flag = existeCaminhoRecursivo(grafo, vOrig, vIncidente, destVisitados, fc);
        }
       cont++;
   }

   destruirLista(verticesIncidentes);
   free(verticesIncidentes);
   return flag;
}


/* --------------------------- */
int existeCaminho(pDGrafo grafo, void *idOrig, void *idDest, FuncaoComparacao fc){

   // busca os vértices para a origem e destino
   pVertice vOrigem  = buscarVertice(grafo, idOrig, fc);
   pVertice vDestino = buscarVertice(grafo, idDest, fc);

   if (vOrigem==NULL || vDestino==NULL){
      return 0;
   }

   pDLista destVisitados = criarLista();
   if (destVisitados == NULL)
      return GRAFO_ERRO_MEMORIA;

   int resultado = existeCaminhoRecursivo(grafo, vOrigem, vDestino, destVisitados, fc);

   destruirLista(destVisitados);
   free(destVisitados);
   return resultado;
}
#endif
