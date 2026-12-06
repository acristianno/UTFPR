#ifndef CRIAR_LISTA_COM_TAMANHO_H
#define CRIAR_LISTA_COM_TAMANHO_H

/* ADAPTADO (Projeto CPM): retorna NULL se alguma alocacao falhar
   (liberando o que ja tinha sido alocado). A chamada a incluirInfoMeio
   agora tem prototipo em TAD_ListaLinear.h. */
pDLista criarListaComTamanho(int tam){
    /* aloca memoria para o descritor */
    pDLista pd = malloc(sizeof(DLista));
    if (pd == NULL)
        return NULL;

    /* seta os campos com os valores default */
    pd->quantidade = 0;
    pd->primeiro   = NULL;
    pd->ultimo     = NULL;

    int i;
    for(i=1; i<=tam; i++){
       if (!incluirInfoMeio(pd, NULL, i)){
          destruirLista(pd);
          free(pd);
          return NULL;
       }
    }

    return pd;
}

#endif
