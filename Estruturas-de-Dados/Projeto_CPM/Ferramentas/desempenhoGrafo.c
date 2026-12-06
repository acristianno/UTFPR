/* Medicao de desempenho da biblioteca de grafo adaptada - Fase 2.

   Para cada V em {1.000, 10.000, 50.000, 100.000}:
   - ids textuais "T0".."T(V-1)" (como os ids das tarefas);
   - E ~ 3V arestas u -> v com u < v sorteado (um DAG); as repetidas sorteadas
     sao recusadas pela biblioteca e contadas;
   - mede SEPARADAMENTE: inclusao dos vertices, inclusao das arestas (cada uma
     busca os dois vertices pelo id, como fara o leitor) e destruicao.
   Cada medida e o MENOR tempo de 3 repeticoes.
   O modo sem hash (busca sequencial original) e medido so ate 10.000 vertices,
   para comparacao: acima disso leva minutos. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../Bibliotecas/Cap6/Grafo.h"

#define ARESTAS_POR_VERTICE 3
#define REPETICOES          3

int comparaVerticeTexto(void *v1, void *v2){
    return strcmp((char *) ((pVertice) v1)->id, (char *) ((pVertice) v2)->id);
}
unsigned long hashVerticeTexto(void *v){
    return hashString((char *) ((pVertice) v)->id);
}

double agoraSegundos(void){
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double) ts.tv_sec + (double) ts.tv_nsec / 1e9;
}

/* gerador pseudoaleatorio xorshift (rand() do Windows so vai ate 32767) */
unsigned long long estado = 88172645463325252ULL;
unsigned long long sorteio(void){
    estado ^= estado << 13;
    estado ^= estado >> 7;
    estado ^= estado << 17;
    return estado;
}

typedef struct {
    double vertices, arestas, destruir;
    long   arestasIncluidas, repetidas;
} Medida;

Medida medir(int nVertices, char **ids, int *origem, int *destino, long nSorteadas, int comHash){
    Medida m;
    pDGrafo g;
    long i;
    double t0, t1, t2, t3;

    g = comHash ? criarGrafoComHash(0, hashVerticeTexto, comparaVerticeTexto) : criarGrafo();
    if (g == NULL){ printf("sem memoria\n"); exit(1); }

    t0 = agoraSegundos();
    for (i = 0; i < nVertices; i++)
        if (incluirVertice(g, ids[i], comparaVerticeTexto) != GRAFO_SUCESSO){
            printf("falha ao incluir vertice\n"); exit(1);
        }
    t1 = agoraSegundos();

    m.repetidas = 0;
    for (i = 0; i < nSorteadas; i++){
        int r = incluirAresta(g, ids[origem[i]], ids[destino[i]], comparaVerticeTexto);
        if (r == GRAFO_JA_EXISTE) m.repetidas++;
        else if (r != GRAFO_SUCESSO){ printf("falha ao incluir aresta\n"); exit(1); }
    }
    t2 = agoraSegundos();
    m.arestasIncluidas = g->quantidadeArestas;

    /* verificacao rapida de consistencia O(V): soma dos graus == E */
    {
        long saida = 0, entrada = 0;
        pNoh a;
        for (a = g->listaVertices->primeiro; a != NULL; a = a->prox){
            saida   += ((pVertice) a->info)->listaAdjacencias->quantidade;
            entrada += ((pVertice) a->info)->listaPredecessores->quantidade;
        }
        if (saida != m.arestasIncluidas || entrada != m.arestasIncluidas ||
            m.arestasIncluidas + m.repetidas != nSorteadas){
            printf("INCONSISTENCIA nos graus\n"); exit(1);
        }
    }

    destruirGrafo(g, NULL);
    t3 = agoraSegundos();

    m.vertices = t1 - t0;
    m.arestas  = t2 - t1;
    m.destruir = t3 - t2;
    return m;
}

void executar(int nVertices, int comHash, int repeticoes){
    long nSorteadas = 0, i;
    int  j, v;
    char **ids     = malloc(nVertices * sizeof(char *));
    char  *textos  = malloc((size_t) nVertices * 12);
    int   *origem  = malloc((size_t) nVertices * ARESTAS_POR_VERTICE * sizeof(int));
    int   *destino = malloc((size_t) nVertices * ARESTAS_POR_VERTICE * sizeof(int));
    if (!ids || !textos || !origem || !destino){ printf("sem memoria\n"); exit(1); }

    for (i = 0; i < nVertices; i++){
        ids[i] = textos + i * 12;
        sprintf(ids[i], "T%ld", i);
    }
    estado = 88172645463325252ULL;              /* mesmas arestas em todas as execucoes */
    for (v = 1; v < nVertices; v++)
        for (j = 0; j < ARESTAS_POR_VERTICE; j++){
            origem[nSorteadas]  = (int) (sorteio() % (unsigned long long) v);
            destino[nSorteadas] = v;
            nSorteadas++;
        }

    Medida melhor = medir(nVertices, ids, origem, destino, nSorteadas, comHash);
    int r;
    for (r = 1; r < repeticoes; r++){
        Medida m = medir(nVertices, ids, origem, destino, nSorteadas, comHash);
        if (m.vertices < melhor.vertices) melhor.vertices = m.vertices;
        if (m.arestas  < melhor.arestas)  melhor.arestas  = m.arestas;
        if (m.destruir < melhor.destruir) melhor.destruir = m.destruir;
    }

    printf("| %-8s | %7d | %7ld | %5ld | %10.4f | %10.4f | %10.4f | %8.0f | %8.0f | %8.0f |\n",
           comHash ? "hash" : "sem hash", nVertices, melhor.arestasIncluidas, melhor.repetidas,
           melhor.vertices, melhor.arestas, melhor.destruir,
           melhor.vertices / nVertices * 1e9,
           melhor.arestas / nSorteadas * 1e9,
           melhor.destruir / (nVertices + melhor.arestasIncluidas) * 1e9);
    fflush(stdout);

    free(ids); free(textos); free(origem); free(destino);
}

int main(void){
    int tamanhos[] = {1000, 10000, 50000, 100000};
    int i;

    printf("Desempenho da biblioteca de grafo (tempos em segundos; menor de %d repeticoes)\n\n",
           REPETICOES);
    printf("| modo     |       V |       E | rep.  | vertices   | arestas    | destruir   | ns/vert. | ns/arest.| ns/(V+E) |\n");
    printf("|----------|---------|---------|-------|------------|------------|------------|----------|----------|----------|\n");
    for (i = 0; i < 4; i++)
        executar(tamanhos[i], 1, REPETICOES);
    for (i = 0; i < 2; i++)
        executar(tamanhos[i], 0, 1);
    printf("\nrep. = arestas sorteadas repetidas, recusadas com GRAFO_JA_EXISTE.\n");
    printf("ns/arest. considera todas as tentativas (incluidas + repetidas).\n");
    return 0;
}
