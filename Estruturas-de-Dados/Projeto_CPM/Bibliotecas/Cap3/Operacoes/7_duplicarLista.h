#ifndef DUPLICAR_LISTA_H
#define DUPLICAR_LISTA_H

/* ADAPTADO (Projeto CPM): tratamento completo de falhas de alocacao.
   A copia e feita em duas etapas:
   1) cria a lista e TODOS os nohs (com info NULL). Se faltar memoria aqui,
      nenhuma info foi copiada ainda: desfaz e retorna NULL sem vazamento;
   2) copia cada info com fa. Se fa retornar NULL para uma info nao NULL,
      considera falha: as copias ja feitas sao liberadas com fl (quando
      informada), a lista e destruida e o retorno e NULL.
   duplicarLista mantem a assinatura original e equivale a
   duplicarListaInfo(pd, fa, NULL): como a lista nao sabe liberar o que fa
   alocou, uma falha DENTRO de fa deixa as copias anteriores sem liberar.
   Para desfazer tambem esse caso, use duplicarListaInfo com fl. */

/* -------------------------------------*/
pDLista duplicarListaInfo(pDLista pd, FuncaoAlocacao fa, FuncaoLiberacao fl)
{
    pDLista pNovaLista = criarLista();
    if (pNovaLista == NULL)
        return NULL;

    /* etapa 1: um noh vazio para cada noh da lista original */
    pNoh atual = pd->primeiro;
    while (atual != NULL)
    {
       if (!incluirInfo(pNovaLista, NULL)){
          destruirLista(pNovaLista);
          free(pNovaLista);
          return NULL;
       }
       atual = atual->prox;
    }

    /* etapa 2: aloca memoria e copia o valor do campo info */
    pNoh destino = pNovaLista->primeiro;
    atual = pd->primeiro;
    while (atual != NULL)
    {
       destino->info = fa(atual->info);
       if (destino->info == NULL && atual->info != NULL){
          /* fa falhou: libera as copias feitas ate aqui */
          if (fl != NULL){
             pNoh copia = pNovaLista->primeiro;
             while (copia != destino){
                if (copia->info != NULL)
                   fl(copia->info);
                copia = copia->prox;
             }
          }
          destruirLista(pNovaLista);
          free(pNovaLista);
          return NULL;
       }
       atual   = atual->prox;
       destino = destino->prox;
    }
    return pNovaLista;
}

/* -------------------------------------*/
pDLista duplicarLista(pDLista pd, FuncaoAlocacao fa)
{
    return duplicarListaInfo(pd, fa, NULL);
}

#endif
