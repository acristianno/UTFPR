/* Verificacao de compatibilidade de assinaturas (decisao N1).
   Cada operacao alterada e atribuida a um ponteiro para funcao com o tipo
   esperado. No GCC 14, atribuicao entre ponteiros de funcao incompativeis e
   ERRO de compilacao (-Wincompatible-pointer-types): se este arquivo compila
   sem avisos, as assinaturas conferem com os TADs e com os tipos
   FuncaoComparacao / FuncaoAlocacao / FuncaoLiberacao / FuncaoHash.
   A execucao confere ainda que chamadas no estilo original (ignorando o
   retorno int) continuam validas. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Apoio/Verificacao.h"
#include "../../Bibliotecas/Cap6/Grafo.h"
#include "../../Bibliotecas/Cap4/Fila.h"

int comparaVerticeTexto(void *v1, void *v2){
    return strcmp((char *) ((pVertice) v1)->id, (char *) ((pVertice) v2)->id);
}

int main(void){
    printf("Teste de assinaturas (N1)\n");

    secao("ponteiros para funcao com os tipos declarados");
    /* Cap3: void -> int */
    int (*pIncluirInfo)        (pDLista, void *)                   = incluirInfo;
    int (*pIncluirInfoInicio)  (pDLista, void *)                   = incluirInfoInicio;
    int (*pIncluirInfoMeio)    (pDLista, void *, int)              = incluirInfoMeio;
    int (*pIncluirInfoOrdenada)(pDLista, void *, FuncaoComparacao) = incluirInfoOrdenada;
    pDLista (*pDuplicar)    (pDLista, FuncaoAlocacao)                  = duplicarLista;
    pDLista (*pDuplicarInfo)(pDLista, FuncaoAlocacao, FuncaoLiberacao) = duplicarListaInfo;
    void (*pDestruirInfo)   (pDLista, FuncaoLiberacao)                 = destruirListaInfo;
    /* Cap4 */
    int  (*pEmpilhar)   (pDPilha, void *) = empilharInfo;
    int  (*pEnfileirar) (pDFila,  void *) = enfileirarInfo;
    void (*pDestPilha)  (pDPilha)         = destruirPilha;
    void (*pDestFila)   (pDFila)          = destruirFila;
    /* Hash */
    int   (*pIncluirHash)(pDTabelaHash, void *) = incluirInfoHash;
    void* (*pBuscarHash) (pDTabelaHash, void *) = buscarInfoHash;
    /* Cap6 */
    int (*pIncluirVertice)(pDGrafo, void *, FuncaoComparacao)         = incluirVertice;
    int (*pIncluirAresta) (pDGrafo, void *, void *, FuncaoComparacao) = incluirAresta;
    int (*pExisteCaminho) (pDGrafo, void *, void *, FuncaoComparacao) = existeCaminho;
    pDLista (*pGetCaminho)(pDGrafo, void *, void *, FuncaoComparacao, FuncaoAlocacao) = getCaminho;
    pDLista (*pIncidentes)(pDGrafo, pVertice, FuncaoComparacao)       = buscarVerticesIncidentes;
    pDGrafo (*pCriarHash) (int, FuncaoHash, FuncaoComparacao)         = criarGrafoComHash;
    void (*pDestGrafo)    (pDGrafo, FuncaoLiberacao)                  = destruirGrafo;
    /* auxiliares usadas como FuncaoXxx pela propria biblioteca */
    FuncaoHash       fh  = hashArestaGrafo;
    FuncaoComparacao fc  = comparaArestaGrafo;
    FuncaoLiberacao  fl  = liberarArestaGrafo;
    FuncaoAlocacao   fa  = copiarReferencia;
    int (*pQsort)(const void *, const void *) = comparaIndiceVertice;

    VERIFICA(pIncluirInfo && pIncluirInfoInicio && pIncluirInfoMeio && pIncluirInfoOrdenada &&
             pDuplicar && pDuplicarInfo && pDestruirInfo, "Cap3");
    VERIFICA(pEmpilhar && pEnfileirar && pDestPilha && pDestFila, "Cap4");
    VERIFICA(pIncluirHash && pBuscarHash, "Hash");
    VERIFICA(pIncluirVertice && pIncluirAresta && pExisteCaminho && pGetCaminho &&
             pIncidentes && pCriarHash && pDestGrafo, "Cap6");
    VERIFICA(fh && fc && fl && fa && pQsort, "auxiliares compativeis com os tipos de funcao");

    secao("chamadas no estilo original (retorno ignorado) continuam validas");
    {
        int x = 1;
        pDLista l = criarLista();
        incluirInfo(l, &x);                 /* como no codigo do professor */
        incluirInfoInicio(l, &x);
        pDGrafo g = criarGrafo();
        incluirVertice(g, "A", comparaVerticeTexto);
        incluirVertice(g, "B", comparaVerticeTexto);
        incluirAresta(g, "A", "B", comparaVerticeTexto);
        VERIFICA(l->quantidade == 2, "lista");
        VERIFICA(g->quantidadeArestas == 1, "grafo");
        /* chamada atraves dos ponteiros */
        VERIFICA(pIncluirInfo(l, &x) == 1 && pExisteCaminho(g, "A", "B", comparaVerticeTexto) == 1,
                 "chamadas via ponteiro para funcao");
        destruirLista(l);
        free(l);
        destruirGrafo(g, NULL);
    }

    return resumoTestes("testeAssinaturas");
}
