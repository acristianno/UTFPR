#ifndef GET_CAMINHO_H
#define GET_CAMINHO_H

/* ADAPTADO (Projeto CPM):
   - removida a variavel "flag", declarada e nunca usada (aviso de -Wall);
   - corrigidos os vazamentos de memoria. Regra de propriedade: cada chamada
     de getCaminhoRecursivo e DONA de caminhoParcial; ou o devolve (caminho
     encontrado) ou o destroi. A lista de vertices incidentes e sempre
     liberada. Durante a busca, os caminhos parciais guardam apenas
     REFERENCIAS aos vertices (nao ha copias a liberar);
   - so o caminho encontrado e copiado com fa, uma unica vez, ao final. No
     original, o primeiro vertice do resultado era o vertice do grafo e os
     demais eram copias feitas por fa (impossivel liberar de forma uniforme);
     agora TODOS sao copias feitas por fa, e o chamador libera cada info e a
     lista. Com fa == NULL o resultado contem referencias aos vertices do grafo;
   - falta de memoria em qualquer nivel interrompe a busca (parametro interno
     "erro" em getCaminhoRecursivo), em vez de ser confundida com ausencia de
     caminho naquele ramo;
   - retorna NULL se nao houver caminho, se um vertice nao existir ou se faltar
     memoria (limitacao: uma falha dentro de fa na copia final deixa as copias
     anteriores sem liberar, como em duplicarLista).
   - P18 (decisao N5): reativado o controle de vertices visitados que estava
     comentado no original, no mesmo padrao de existeCaminho (lista
     destVisitados + contemInfo). Sem ele, um ciclo alcancavel a partir do
     destino (no sentido inverso) fazia a recursao nao terminar quando a origem
     era inalcancavel. Cada vertice agora e expandido no maximo uma vez: a busca
     sempre termina e o resultado e um caminho simples (sem vertice repetido).
     Encontra caminho se e somente se ele existe (mesma garantia de existeCaminho).
   Estrategia (do destino para a origem), recursao e ordem de visita mantidas. */

/* --------------------------- */
/* "copia" que apenas repete a referencia: usada nos caminhos parciais */
void* copiarReferencia(void *info){
   return info;
}

/* --------------------------- */
/* erro: recebe 1 se faltar memoria em qualquer nivel da recursao. Nesse caso
   a busca e interrompida (sem isso, a falha num ramo seria confundida com
   "nao ha caminho por aqui" e a busca devolveria outro caminho). */
pDLista getCaminhoRecursivo(pDGrafo grafo, pVertice vOrig, pVertice vDest,
                            pDLista caminhoParcial, pDLista destVisitados,
                            FuncaoComparacao fc, FuncaoAlocacao fa, int *erro){

                            // encontrou o caminho se o vertice de destino coincidir com o de origem
   if(fc(vOrig,vDest) == 0)
      return caminhoParcial;

   // busca todos os vértices que levam a vDestino e
   // dispara uma chamada recursiva para cada um deles
   pDLista verticesIncidentes = buscarVerticesIncidentes(grafo, vDest, fc);
   pDLista caminho = NULL;
   if (verticesIncidentes == NULL)
       *erro = 1;                                      /* sem memoria */

   /* ADAPTADO: linha reativada (estava comentada no original) */
   if (!*erro && !incluirInfo(destVisitados, vDest))
       *erro = 1;                                      /* sem memoria */

   int cont = 1;
   while(!*erro && cont <= verticesIncidentes->quantidade){
       pVertice vIncidente = buscarInfoPos(verticesIncidentes, cont);

       /* ADAPTADO: teste reativado (estava comentado no original) */
       if (contemInfo(destVisitados, vIncidente, fc) == 0){
           pDLista novoCaminhoParcial = duplicarLista(caminhoParcial, fa);
           if (novoCaminhoParcial == NULL){
               *erro = 1;                              /* sem memoria */
               break;
           }
           if (!incluirInfoInicio(novoCaminhoParcial, vIncidente)){
               destruirLista(novoCaminhoParcial);
               free(novoCaminhoParcial);
               *erro = 1;                              /* sem memoria */
               break;
           }

           /* a chamada recursiva passa a ser dona de novoCaminhoParcial */
           caminho = getCaminhoRecursivo(grafo, vOrig, vIncidente, novoCaminhoParcial,
                                         destVisitados, fc, fa, erro);
           if (caminho != NULL || *erro)
               break;
        }
       cont++;
   }

   // não é um caminho possível (ou o caminho já foi encontrado)
   if (verticesIncidentes != NULL){
       destruirLista(verticesIncidentes);
       free(verticesIncidentes);
   }
   destruirLista(caminhoParcial);
   free(caminhoParcial);
   return caminho;
}


/* --------------------------- */
pDLista getCaminho(pDGrafo grafo, void *idOrig, void *idDest,
                   FuncaoComparacao fc, FuncaoAlocacao fa){

   // busca os vértices para a origem e destino
   pVertice vOrigem  = buscarVertice(grafo, idOrig, fc);
   pVertice vDestino = buscarVertice(grafo, idDest, fc);

   if (vOrigem==NULL || vDestino==NULL){
      return 0;
   }

   pDLista caminhoParcial = criarLista();
   if (caminhoParcial == NULL)
      return NULL;
   if (!incluirInfoInicio(caminhoParcial, vDestino)){
      free(caminhoParcial);
      return NULL;
   }

   /* vertices ja expandidos (so referencias) */
   pDLista destVisitados = criarLista();
   if (destVisitados == NULL){
      destruirLista(caminhoParcial);
      free(caminhoParcial);
      return NULL;
   }

   /* busca com referencias */
   int erro = 0;
   pDLista caminho = getCaminhoRecursivo(grafo, vOrigem, vDestino,
                                         caminhoParcial, destVisitados,
                                         fc, copiarReferencia, &erro);
   destruirLista(destVisitados);
   free(destVisitados);
   if (caminho == NULL || fa == NULL)
      return caminho;

   /* copia final com fa */
   pDLista resultado = duplicarLista(caminho, fa);
   destruirLista(caminho);
   free(caminho);
   return resultado;
}
#endif
