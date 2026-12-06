/* Testes da fila e da pilha (Bibliotecas/Cap4) - Fase 2. */
#include <stdio.h>
#include <stdlib.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../Bibliotecas/Cap4/Pilha.h"
#include "../../Bibliotecas/Cap4/Fila.h"

#define N_ORDEM   1000
#define N_GRANDE  1000000

int dados[N_ORDEM];

int main(void){
    int i, ok;

    printf("Teste da fila e da pilha (Cap4)\n");
    for (i = 0; i < N_ORDEM; i++) dados[i] = i;

    secao("fila: ordem FIFO");
    pDFila f = criarFila();
    VERIFICA(f != NULL && filaVazia(f) == 0, "fila criada vazia");
    VERIFICA(desenfileirarInfo(f) == NULL, "desenfileirar de fila vazia retorna NULL");
    for (i = 0; i < N_ORDEM; i++) enfileirarInfo(f, &dados[i]);
    VERIFICA(filaVazia(f) == N_ORDEM, "filaVazia retorna a quantidade");
    ok = 1;
    for (i = 0; i < N_ORDEM; i++)
        if (*(int *) desenfileirarInfo(f) != i) ok = 0;
    VERIFICA(ok, "sai na mesma ordem em que entrou (0..999)");
    VERIFICA(filaVazia(f) == 0 && f->pdLista->ultimo == NULL, "vazia apos retirar tudo");
    enfileirarInfo(f, &dados[1]);
    enfileirarInfo(f, &dados[2]);
    VERIFICA(*(int *) desenfileirarInfo(f) == 1, "reutilizacao apos esvaziar");
    destruirFila(f);                    /* destruida com 1 elemento restante */
    VERIFICA(memVivos == 0, "destruirFila libera nohs e descritores");

    secao("pilha: ordem LIFO (topo no inicio da lista)");
    pDPilha p = criarPilha();
    VERIFICA(p != NULL && pilhaVazia(p) == 0, "pilha criada vazia");
    VERIFICA(desempilharInfo(p) == NULL, "desempilhar de pilha vazia retorna NULL");
    for (i = 0; i < N_ORDEM; i++) empilharInfo(p, &dados[i]);
    VERIFICA(*(int *) p->pdLista->primeiro->info == N_ORDEM - 1, "topo e o inicio da lista");
    ok = 1;
    for (i = N_ORDEM - 1; i >= 0; i--)
        if (*(int *) desempilharInfo(p) != i) ok = 0;
    VERIFICA(ok, "sai na ordem inversa (999..0)");
    VERIFICA(pilhaVazia(p) == 0, "vazia apos retirar tudo");
    empilharInfo(p, &dados[1]);
    empilharInfo(p, &dados[2]);
    VERIFICA(*(int *) desempilharInfo(p) == 2, "intercalado: sai 2");
    empilharInfo(p, &dados[3]);
    VERIFICA(*(int *) desempilharInfo(p) == 3, "intercalado: sai 3");
    VERIFICA(*(int *) desempilharInfo(p) == 1, "intercalado: sai 1");
    empilharInfo(p, &dados[4]);
    destruirPilha(p);                   /* destruida com 1 elemento restante */
    VERIFICA(memVivos == 0, "destruirPilha libera nohs e descritores");

    secao("custo O(1): 1.000.000 de operacoes em cada estrutura");
    {
        double t0, t1, t2;
        p = criarPilha();
        f = criarFila();
        t0 = agoraSegundos();
        for (i = 0; i < N_GRANDE; i++) empilharInfo(p, &dados[0]);
        while (pilhaVazia(p) != 0) desempilharInfo(p);
        t1 = agoraSegundos();
        for (i = 0; i < N_GRANDE; i++) enfileirarInfo(f, &dados[0]);
        while (filaVazia(f) != 0) desenfileirarInfo(f);
        t2 = agoraSegundos();
        printf("    pilha: %.4f s | fila: %.4f s (1.000.000 inclusoes + 1.000.000 remocoes)\n",
               t1 - t0, t2 - t1);
        VERIFICA(t1 - t0 < 5.0, "pilha em tempo linear (com topo no fim seria ~5e11 passos)");
        VERIFICA(t2 - t1 < 5.0, "fila em tempo linear");
        destruirPilha(p);
        destruirFila(f);
        VERIFICA(memVivos == 0, "nenhum vazamento");
    }

    secao("falhas de alocacao (simuladas)");
    {
        long k;
        int nulos = 1;
        for (k = 1; k <= 2; k++){
            memIniciarCenario(k);
            pDPilha pp = criarPilha();
            pDFila  ff;
            if (pp != NULL){ nulos = 0; destruirPilha(pp); }
            memIniciarCenario(k);
            ff = criarFila();
            if (ff != NULL){ nulos = 0; destruirFila(ff); }
        }
        memIniciarCenario(0);
        VERIFICA(nulos, "criarPilha/criarFila retornam NULL na 1a e na 2a falha");
        VERIFICA(memVivos == 0, "sem vazamento em criacao parcial");

        p = criarPilha();
        f = criarFila();
        empilharInfo(p, &dados[1]);
        enfileirarInfo(f, &dados[1]);
        memIniciarCenario(1);
        VERIFICA(empilharInfo(p, &dados[2]) == 0, "empilharInfo retorna 0 na falha");
        memIniciarCenario(1);
        VERIFICA(enfileirarInfo(f, &dados[2]) == 0, "enfileirarInfo retorna 0 na falha");
        memIniciarCenario(0);
        VERIFICA(pilhaVazia(p) == 1 && filaVazia(f) == 1, "estruturas inalteradas");
        destruirPilha(p);
        destruirFila(f);
        VERIFICA(memVivos == 0, "nenhum vazamento");
    }

    secao("verificador de memoria");
    VERIFICA(memErros == 0, "nenhum free invalido ou duplicado");
    VERIFICA(memVivos == 0, "nenhum vazamento ao final");
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas);

    memLiberarTabela();
    return resumoTestes("testeFilaPilha");
}
