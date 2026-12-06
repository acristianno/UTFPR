/* Testes da lista encadeada (Bibliotecas/Cap3) - Fase 2.
   Compilar SEM otimizacao (-O0): o teste de destruicao de 1.000.000 de nohs
   nao pode depender do compilador eliminar a recursao. */
#include <stdio.h>
#include <stdlib.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../Bibliotecas/Cap3/Lista.h"

int valores[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

int comparaIntPtr(void *a, void *b){
    int x = *(int *) a, y = *(int *) b;
    return (x > y) - (x < y);
}

/* confere a ordem da lista contra um vetor de inteiros esperado */
int listaIgual(pDLista l, const int *esperado, int n){
    pNoh atual = l->primeiro;
    pNoh ultimo = NULL;
    int i = 0;
    while (atual != NULL){
        if (i >= n || *(int *) atual->info != esperado[i]) return 0;
        ultimo = atual;
        atual = atual->prox;
        i++;
    }
    return i == n && l->quantidade == n && l->ultimo == ultimo;
}

long liberadasPeloTeste = 0;
void liberaContando(void *p){ liberadasPeloTeste++; free(p); }

/* FuncaoAlocacao do "usuario": copia um int e registra a copia, para que o
   teste consiga medir (e depois liberar) copias que a lista nao liberou */
void *copiasFeitas[16];
int   nCopias = 0;
void *copiaInt(void *info){
    if (info == NULL) return NULL;          /* info NULL -> copia NULL (nao e falha) */
    int *c = malloc(sizeof(int));
    if (c != NULL){ *c = *(int *) info; copiasFeitas[nCopias++] = c; }
    return c;
}
void liberaInt(void *p){ free(p); }

/* lista com 5 infos (valores 1..5) */
pDLista listaCinco(void){
    pDLista l = criarLista();
    int i;
    for (i = 1; i <= 5; i++) incluirInfo(l, &valores[i]);
    return l;
}

int main(void){
    pDLista l;

    printf("Teste da lista (Cap3)\n");

    secao("criacao e destruicao de lista vazia");
    l = criarLista();
    VERIFICA(l != NULL, "criarLista");
    VERIFICA(l->quantidade == 0 && l->primeiro == NULL && l->ultimo == NULL, "campos iniciais");
    destruirLista(l);
    free(l);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");

    secao("inclusao no fim, inicio, meio e ordenada");
    l = criarLista();
    VERIFICA(incluirInfo(l, &valores[2]) == 1, "incluirInfo retorna 1");
    incluirInfo(l, &valores[3]);
    VERIFICA(incluirInfoInicio(l, &valores[1]) == 1, "incluirInfoInicio retorna 1");
    { int e[] = {1, 2, 3}; VERIFICA(listaIgual(l, e, 3), "ordem 1 2 3 e ponteiro ultimo"); }
    VERIFICA(incluirInfoMeio(l, &valores[9], 2) == 1, "incluirInfoMeio (prototipo corrigido)");
    { int e[] = {1, 9, 2, 3}; VERIFICA(listaIgual(l, e, 4), "ordem 1 9 2 3"); }
    destruirLista(l);
    VERIFICA(l->quantidade == 0 && l->primeiro == NULL && l->ultimo == NULL, "lista zerada apos destruir");
    incluirInfoOrdenada(l, &valores[5], comparaIntPtr);
    incluirInfoOrdenada(l, &valores[7], comparaIntPtr);
    incluirInfoOrdenada(l, &valores[6], comparaIntPtr);
    VERIFICA(l->quantidade == 3, "incluirInfoOrdenada inclui 3");
    destruirLista(l);
    free(l);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");

    secao("exclusao (correcao do ponteiro ultimo)");
    l = criarLista();
    incluirInfo(l, &valores[4]);
    VERIFICA(excluirInfo(l, &valores[4], comparaIntPtr) == 1, "exclui o unico elemento");
    VERIFICA(l->primeiro == NULL && l->ultimo == NULL && l->quantidade == 0,
             "ultimo == NULL apos excluir o unico (antes ficava pendente)");
    incluirInfo(l, &valores[5]);
    { int e[] = {5}; VERIFICA(listaIgual(l, e, 1), "lista reutilizavel apos exclusao"); }
    incluirInfo(l, &valores[6]);
    incluirInfo(l, &valores[7]);
    VERIFICA(*(int *) excluirInfoPos(l, 3) == 7, "excluirInfoPos do ultimo");
    VERIFICA(*(int *) excluirInfoPos(l, 1) == 5, "excluirInfoPos do primeiro");
    { int e[] = {6}; VERIFICA(listaIgual(l, e, 1), "restou 6, ultimo correto"); }
    VERIFICA(excluirInfo(l, &valores[9], comparaIntPtr) == 0, "excluir inexistente retorna 0");
    destruirLista(l);
    free(l);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");

    secao("criarListaComTamanho e destruirListaInfo");
    l = criarListaComTamanho(5);
    VERIFICA(l != NULL && l->quantidade == 5, "5 nohs criados");
    destruirListaNormal(l);
    VERIFICA(l->quantidade == 0 && l->primeiro == NULL, "destruirListaNormal (nome corrigido)");
    {
        int i;
        for (i = 0; i < 10; i++){
            int *p = malloc(sizeof(int));
            *p = i;
            incluirInfo(l, p);
        }
    }
    destruirListaInfo(l, liberaContando);
    VERIFICA(liberadasPeloTeste == 10, "destruirListaInfo libera as 10 infos");
    free(l);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");

    secao("falhas de alocacao (simuladas)");
    memIniciarCenario(1);
    VERIFICA(criarLista() == NULL, "criarLista retorna NULL se malloc falhar");
    memIniciarCenario(0);
    l = criarLista();
    incluirInfo(l, &valores[1]);
    memIniciarCenario(1);
    VERIFICA(incluirInfo(l, &valores[2]) == 0, "incluirInfo retorna 0 se malloc falhar");
    memIniciarCenario(1);
    VERIFICA(incluirInfoInicio(l, &valores[2]) == 0, "incluirInfoInicio retorna 0");
    memIniciarCenario(1);
    VERIFICA(incluirInfoOrdenada(l, &valores[2], comparaIntPtr) == 0, "incluirInfoOrdenada retorna 0");
    memIniciarCenario(0);
    { int e[] = {1}; VERIFICA(listaIgual(l, e, 1), "lista inalterada apos as falhas"); }
    destruirLista(l);
    free(l);
    {
        long k;
        int  semVazamento = 1, falhouCerto = 1;
        for (k = 1; k <= 7; k++){
            memIniciarCenario(k);
            pDLista t = criarListaComTamanho(5);   /* 6 alocacoes no total */
            if (k <= 6 && t != NULL) falhouCerto = 0;
            if (t != NULL){ destruirLista(t); free(t); }
            if (memVivos != 0) semVazamento = 0;
        }
        memIniciarCenario(0);
        VERIFICA(falhouCerto, "criarListaComTamanho retorna NULL em cada falha possivel");
        VERIFICA(semVazamento, "nenhum vazamento em criacao parcial");
    }

    secao("duplicarLista e duplicarListaInfo (N3)");
    {
        pDLista orig = listaCinco(), copia;
        long base = memVivos;
        nCopias = 0;
        copia = duplicarLista(orig, copiaInt);
        {
            int e[] = {1, 2, 3, 4, 5};
            VERIFICA(copia != NULL && listaIgual(copia, e, 5), "copia com os mesmos valores e ultimo correto");
        }
        VERIFICA(copia != NULL && copia->primeiro->info != orig->primeiro->info, "infos sao copias, nao referencias");
        destruirListaInfo(copia, liberaInt);
        free(copia);
        VERIFICA(memVivos == base, "copia liberada por completo");

        pDLista vazia = criarLista();
        copia = duplicarLista(vazia, copiaInt);
        VERIFICA(copia != NULL && copia->quantidade == 0 && copia->primeiro == NULL, "duplicar lista vazia");
        free(copia);
        free(vazia);

        pDLista nulos = criarListaComTamanho(3);   /* infos NULL */
        copia = duplicarListaInfo(nulos, copiaInt, liberaInt);
        VERIFICA(copia != NULL && copia->quantidade == 3, "info NULL copiada como NULL nao e falha");
        destruirLista(copia); free(copia);
        destruirLista(nulos); free(nulos);
        VERIFICA(memVivos == base, "sem vazamento");

        /* ordem das alocacoes com 5 elementos: 1 = descritor, 2..6 = nohs,
           7..11 = copias feitas por fa */
        long k;
        int nuloSempre = 1, semVazamentoInfo = 1, semVazamentoNohs = 1, vazamentoExato = 1;
        for (k = 1; k <= 11; k++){
            /* com fl: nenhuma falha pode vazar */
            nCopias = 0;
            memIniciarCenario(k);
            copia = duplicarListaInfo(orig, copiaInt, liberaInt);
            memIniciarCenario(0);
            if (copia != NULL) nuloSempre = 0;
            if (memVivos != base) semVazamentoInfo = 0;

            /* sem fl (duplicarLista original): falhas da propria lista (k <= 6)
               nao vazam; falha dentro de fa deixa exatamente k - 7 copias */
            nCopias = 0;
            memIniciarCenario(k);
            copia = duplicarLista(orig, copiaInt);
            memIniciarCenario(0);
            if (copia != NULL) nuloSempre = 0;
            if (k <= 6 && memVivos != base) semVazamentoNohs = 0;
            if (k >= 7 && memVivos - base != k - 7) vazamentoExato = 0;
            { int j; for (j = 0; j < nCopias; j++) free(copiasFeitas[j]); }  /* limpeza do teste */
        }
        VERIFICA(nuloSempre, "retorna NULL em todas as 11 posicoes de falha");
        VERIFICA(semVazamentoInfo, "duplicarListaInfo: nenhum vazamento em nenhuma falha");
        VERIFICA(semVazamentoNohs, "duplicarLista: falha na alocacao de nohs nao vaza (antes vazava)");
        VERIFICA(vazamentoExato, "duplicarLista: falha dentro de fa deixa so as copias anteriores (limitacao documentada)");
        destruirLista(orig);
        free(orig);
        VERIFICA(memVivos == 0, "nenhum bloco vivo");
    }

    secao("insercao no fim O(1): 250.000 x 1.000.000 nohs");
    {
        double t0, t1, t2, t3;
        int i;
        l = criarLista();
        t0 = agoraSegundos();
        for (i = 0; i < 250000; i++) incluirInfo(l, &valores[0]);
        t1 = agoraSegundos();
        destruirLista(l);
        t2 = agoraSegundos();
        for (i = 0; i < 1000000; i++) incluirInfo(l, &valores[0]);
        t3 = agoraSegundos();
        printf("    250.000 inclusoes: %.4f s | 1.000.000 inclusoes: %.4f s | razao %.2f (linear ~4, quadratico ~16)\n",
               t1 - t0, t3 - t2, (t3 - t2) / (t1 - t0));
        VERIFICA(l->quantidade == 1000000, "1.000.000 nohs incluidos");
        VERIFICA((t3 - t2) / (t1 - t0) < 8.0, "crescimento compativel com O(1) por inclusao");

        secao("destruicao iterativa de 1.000.000 de nohs (-O0)");
        double t4 = agoraSegundos();
        destruirLista(l);            /* a versao recursiva estourava a pilha */
        double t5 = agoraSegundos();
        printf("    destruirLista(1.000.000): %.4f s\n", t5 - t4);
        VERIFICA(l->quantidade == 0 && l->primeiro == NULL && l->ultimo == NULL, "lista vazia apos destruir");
        free(l);
        VERIFICA(memVivos == 0, "todos os 1.000.000 nohs liberados");
    }

    secao("verificador de memoria");
    VERIFICA(memErros == 0, "nenhum free invalido ou duplicado");
    VERIFICA(memVivos == 0, "nenhum vazamento ao final");
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas);

    memLiberarTabela();
    return resumoTestes("testeLista");
}
