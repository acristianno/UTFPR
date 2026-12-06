#ifndef UNIR_LISTA_H
#define UNIR_LISTA_H

/* ADAPTADO (Projeto CPM): operacao INCOMPLETA no material original (devolve
   uma lista vazia). Mantida porque o agregador a inclui. Os parametros sao
   marcados como nao usados ((void)) para que -Wextra nao acuse aviso;
   o comportamento nao foi alterado. Nao usada pelo CPM. */
pDLista unirListas(pDLista lista1, pDLista lista2, FuncaoComparacao fc )
{
    (void) lista1;
    (void) lista2;
    (void) fc;
    pDLista pNovaLista = criarLista();


    return pNovaLista;
}

#endif
