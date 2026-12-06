#ifndef VERIFICACAO_H
#define VERIFICACAO_H
/* Apoio minimo para os programas de teste: conta verificacoes por secao e
   imprime somente as que falharem. */

#include <stdio.h>
#include <time.h>

int  verifTotalOk = 0, verifTotalFalhas = 0;
int  verifSecaoOk = 0, verifSecaoFalhas = 0;
const char *verifSecaoNome = NULL;
char verifSecaoBuffer[128];          /* copia do nome: o chamador pode reusar o seu */

#define VERIFICA(condicao, descricao)                                      \
    do {                                                                   \
        if (condicao) { verifSecaoOk++; verifTotalOk++; }                  \
        else {                                                             \
            verifSecaoFalhas++; verifTotalFalhas++;                        \
            printf("    FALHOU: %s  [%s:%d]\n", (descricao), __FILE__, __LINE__); \
        }                                                                  \
    } while (0)

void fimSecao(void){
    if (verifSecaoNome != NULL)
        printf("  %-62s %s (%d verificacoes)\n", verifSecaoNome,
               verifSecaoFalhas == 0 ? "OK   " : "FALHA", verifSecaoOk + verifSecaoFalhas);
    verifSecaoNome = NULL;
}

void secao(const char *nome){
    fimSecao();
    snprintf(verifSecaoBuffer, sizeof verifSecaoBuffer, "%s", nome);
    verifSecaoNome   = verifSecaoBuffer;
    verifSecaoOk     = 0;
    verifSecaoFalhas = 0;
}

/* retorna o codigo de saida do programa (0 = tudo aprovado) */
int resumoTestes(const char *programa){
    fimSecao();
    printf("== %s: %d verificacoes aprovadas, %d falhas ==\n\n",
           programa, verifTotalOk, verifTotalFalhas);
    return verifTotalFalhas == 0 ? 0 : 1;
}

/* relogio de alta resolucao (C11) em segundos */
double agoraSegundos(void){
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double) ts.tv_sec + (double) ts.tv_nsec / 1e9;
}

#endif
