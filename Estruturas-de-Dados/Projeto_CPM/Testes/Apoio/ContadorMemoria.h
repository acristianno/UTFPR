#ifndef CONTADOR_MEMORIA_H
#define CONTADOR_MEMORIA_H
/* Verificador de memoria simples, usado SOMENTE pelos programas de teste
   (nao ha Valgrind, Dr. Memory nem AddressSanitizer no MinGW disponivel).

   Como as bibliotecas sao header-only, basta incluir este arquivo ANTES delas:
   as macros no final redirecionam malloc/free das bibliotecas para as
   funcoes abaixo, que:
   - contam alocacoes, liberacoes e blocos ainda vivos (vazamentos);
   - guardam o endereco de cada bloco vivo e acusam free de ponteiro
     desconhecido ou ja liberado (liberacao dupla) sem executa-lo;
   - podem simular falha: com memFalharNa = N, a N-esima alocacao (contada a
     partir de memIniciarCenario) devolve NULL.
   Limitacao: nao detecta acesso a memoria ja liberada nem estouro de vetor. */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

long memAlocacoes     = 0;   /* total de malloc bem-sucedidos */
long memLiberacoes    = 0;   /* total de free validos */
long memVivos         = 0;   /* blocos alocados e ainda nao liberados */
long memErros         = 0;   /* free invalido ou duplicado */
long memFalhasGeradas = 0;   /* alocacoes que foram forcadas a falhar */
long memFalharNa      = 0;   /* 0 = nunca falhar */
long memContador      = 0;   /* alocacoes tentadas desde memIniciarCenario */

/* conjunto de enderecos vivos: tabela com enderecamento aberto */
#define MEM_CAPACIDADE  (1L << 22)   /* 4.194.304 posicoes */
#define MEM_REMOVIDO    ((void *) 1)
void **memTabela  = NULL;
long   memOcupadas = 0;              /* vivos + marcas de removido */

long memPosicao(void *p){
    uint64_t h = (uint64_t) (uintptr_t) p;
    h = (h >> 4) * 11400714819323198485ULL;
    return (long) (h >> 42);         /* 22 bits */
}

void memReconstruir(void){
    /* elimina as marcas de removido, reinserindo os vivos */
    void **antiga = memTabela;
    long i;
    memTabela = calloc(MEM_CAPACIDADE, sizeof(void *));
    if (memTabela == NULL){ fprintf(stderr, "ContadorMemoria: sem memoria\n"); exit(2); }
    memOcupadas = 0;
    for (i = 0; i < MEM_CAPACIDADE; i++){
        if (antiga[i] != NULL && antiga[i] != MEM_REMOVIDO){
            long j = memPosicao(antiga[i]);
            while (memTabela[j] != NULL) j = (j + 1) & (MEM_CAPACIDADE - 1);
            memTabela[j] = antiga[i];
            memOcupadas++;
        }
    }
    free(antiga);
}

void memRegistrar(void *p){
    if (memTabela == NULL){
        memTabela = calloc(MEM_CAPACIDADE, sizeof(void *));
        if (memTabela == NULL){ fprintf(stderr, "ContadorMemoria: sem memoria\n"); exit(2); }
    }
    if (memOcupadas + 1 > (MEM_CAPACIDADE / 4) * 3)
        memReconstruir();
    long j = memPosicao(p);
    while (memTabela[j] != NULL && memTabela[j] != MEM_REMOVIDO)
        j = (j + 1) & (MEM_CAPACIDADE - 1);
    if (memTabela[j] == NULL) memOcupadas++;
    memTabela[j] = p;
}

int memDesregistrar(void *p){
    if (memTabela == NULL) return 0;
    long j = memPosicao(p);
    while (memTabela[j] != NULL){
        if (memTabela[j] == p){ memTabela[j] = MEM_REMOVIDO; return 1; }
        j = (j + 1) & (MEM_CAPACIDADE - 1);
    }
    return 0;
}

void *memMalloc(size_t tamanho){
    memContador++;
    if (memFalharNa > 0 && memContador == memFalharNa){
        memFalhasGeradas++;
        return NULL;
    }
    void *p = malloc(tamanho);
    if (p == NULL) return NULL;
    memRegistrar(p);
    memAlocacoes++;
    memVivos++;
    return p;
}

void memFree(void *p){
    if (p == NULL) return;              /* free(NULL) e valido */
    if (!memDesregistrar(p)){
        memErros++;
        fprintf(stderr, "  ERRO DE MEMORIA: free de ponteiro invalido ou ja liberado (%p)\n", p);
        return;                         /* nao executa o free indevido */
    }
    free(p);
    memLiberacoes++;
    memVivos--;
}

/* zera o contador de tentativas e define qual alocacao deve falhar */
void memIniciarCenario(long falharNa){
    memContador = 0;
    memFalharNa = falharNa;
}

void memLiberarTabela(void){
    free(memTabela);
    memTabela = NULL;
    memOcupadas = 0;
}

/* a partir daqui, malloc/free de quem incluir este arquivo sao contados */
#define malloc(tamanho) memMalloc(tamanho)
#define free(p)         memFree(p)

#endif
