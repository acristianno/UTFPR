/* Testes da biblioteca Heap Binario minimo - Fase 7 (Bibliotecas/Heap).

   Verificacoes:
   - propriedade de heap (pai <= filho em todas as posicoes) depois da
     construcao e depois de CADA extracao nos casos pequenos;
   - sequencia extraida comparada com uma REFERENCIA independente: o vetor
     ordenado por qsort (qsort so aparece aqui, nos testes; a producao usa
     o heap);
   - o vetor do chamador continua sendo uma permutacao dos mesmos ponteiros
     e termina em ordem nao crescente (ver 3_extrairMinimo.h);
   - contagem de comparacoes: build-heap <= 2n (linear) e extracoes
     <= 2 n log2 n;
   - memoria: o heap so aloca o descritor; falha de alocacao tratada;
     destruirHeap nao toca no vetor nem nos elementos.

   Executar a partir de Projeto_CPM/. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../Bibliotecas/Heap/Heap.h"

/* ================================================================== */
/* elementos de teste                                                  */
/* ================================================================== */
long comparacoes = 0;     /* chamadas da funcao de comparacao */

/* inteiros: comparacao RELACIONAL (sem subtracao: INT_MIN/INT_MAX seguros) */
int comparaInt(void *a, void *b){
    int x = *(int *) a, y = *(int *) b;
    comparacoes++;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

/* chave composta (material p. 6): (prioridade, chegada) */
typedef struct { int prioridade; int chegada; } Paciente;
int comparaPaciente(void *a, void *b){
    Paciente *x = (Paciente *) a, *y = (Paciente *) b;
    comparacoes++;
    if (x->prioridade < y->prioridade) return -1;
    if (x->prioridade > y->prioridade) return 1;
    if (x->chegada < y->chegada) return -1;
    if (x->chegada > y->chegada) return 1;
    return 0;
}

/* elementos genericos que nao sao tarefas: textos */
int comparaTexto(void *a, void *b){ comparacoes++; return strcmp((char *) a, (char *) b); }

/* referencia para o qsort (so nos testes) */
int qsortInt(const void *a, const void *b){
    int x = *(const int *) a, y = *(const int *) b;
    return (x > y) - (x < y);
}

/* gerador deterministico (LCG): mesma sequencia em qualquer plataforma */
unsigned long semente = 12345;
int aleatorio(int limite){
    semente = (semente * 1103515245UL + 12345UL) & 0x7fffffffUL;
    return (int) (semente % (unsigned long) limite);
}

/* ================================================================== */
/* auxiliares                                                          */
/* ================================================================== */
/* propriedade de heap: fc(pai, filho) <= 0 para todo filho */
int propriedadeHeap(pDHeap h){
    int i;
    for (i = 1; i < h->quantidade; i++)
        if (h->fc(h->elementos[(i - 1) / 2], h->elementos[i]) > 0)
            return 0;
    return 1;
}

/* constroi um heap sobre ponteiros para valores[0..n-1], extrai tudo
   (conferindo a propriedade a cada passo se "conferirSempre") e compara a
   sequencia extraida com a referencia do qsort. Tambem confere que o vetor
   terminou em ordem nao crescente com os mesmos ponteiros. */
int ordenarEComparar(const int *valores, int n, int conferirSempre){
    int ok = 1, i;
    int *copia = malloc(sizeof(int) * (n > 0 ? n : 1));
    int *referencia = malloc(sizeof(int) * (n > 0 ? n : 1));
    void **vetor = malloc(sizeof(void *) * (n > 0 ? n : 1));
    pDHeap h = criarHeap(comparaInt);
    if (copia == NULL || referencia == NULL || vetor == NULL || h == NULL){
        free(copia); free(referencia); free(vetor); destruirHeap(h);
        return 0;
    }
    for (i = 0; i < n; i++){
        copia[i] = valores[i];
        referencia[i] = valores[i];
        vetor[i] = &copia[i];
    }
    qsort(referencia, (size_t) n, sizeof(int), qsortInt);

    if (construirHeap(h, vetor, n) != HEAP_SUCESSO) ok = 0;
    if (h->quantidade != n || !propriedadeHeap(h)) ok = 0;
    for (i = 0; i < n && ok; i++){
        int *e = (int *) extrairMinimo(h);
        if (e == NULL || *e != referencia[i]) ok = 0;
        if (h->quantidade != n - 1 - i) ok = 0;
        if (conferirSempre && !propriedadeHeap(h)) ok = 0;
    }
    if (!heapVazio(h) || extrairMinimo(h) != NULL) ok = 0;

    /* vetor: permutacao dos mesmos ponteiros, ordem nao crescente */
    {
        char *visto = malloc((size_t) (n > 0 ? n : 1));
        if (visto == NULL) ok = 0; else memset(visto, 0, (size_t) (n > 0 ? n : 1));
        for (i = 0; i < n && ok && visto != NULL; i++){
            long pos = (int *) vetor[i] - copia;
            if (pos < 0 || pos >= n || visto[pos]) ok = 0;
            else visto[pos] = 1;
            if (i > 0 && *(int *) vetor[i - 1] < *(int *) vetor[i]) ok = 0;
        }
        free(visto);
    }
    /* os valores nao foram alterados */
    for (i = 0; i < n; i++)
        if (copia[i] != valores[i]) ok = 0;

    destruirHeap(h);
    free(vetor); free(referencia); free(copia);
    return ok;
}

int teto_log2(long n){ int b = 0; while ((1L << b) < n) b++; return b; }

/* ================================================================== */
int main(void){
    printf("== testeHeap (Heap Binario minimo - Fase 7) ==\n");
    long vivosInicio = memVivos;
    pDHeap h;
    int v[64], i;
    void *p[64];

    secao("criar e destruir: so o descritor");
    {
        long antes = memVivos;
        h = criarHeap(comparaInt);
        VERIFICA(h != NULL && memVivos == antes + 1, "criarHeap aloca exatamente 1 bloco");
        VERIFICA(h->quantidade == 0 && h->elementos == NULL && h->fc == comparaInt, "heap vazio");
        VERIFICA(heapVazio(h) == 1 && extrairMinimo(h) == NULL, "vazio: heapVazio 1, extrair NULL");
        destruirHeap(h);
        VERIFICA(memVivos == antes, "destruirHeap libera o descritor");
        destruirHeap(NULL);
        VERIFICA(heapVazio(NULL) == 1 && extrairMinimo(NULL) == NULL, "NULL aceito");
        VERIFICA(criarHeap(NULL) == NULL && memVivos == antes, "fc NULL: NULL, nada alocado");
    }

    secao("falha de alocacao");
    {
        long antes = memVivos;
        memIniciarCenario(1);
        h = criarHeap(comparaInt);
        memIniciarCenario(0);
        VERIFICA(h == NULL && memVivos == antes && memFalhasGeradas == 1,
                 "criarHeap: NULL e nada alocado (unica alocacao)");
        /* construir e extrair nao alocam: com falha forcada na 1a alocacao
           seguinte, nada muda */
        h = criarHeap(comparaInt);
        for (i = 0; i < 10; i++){ v[i] = 10 - i; p[i] = &v[i]; }
        long aloc = memAlocacoes;
        memIniciarCenario(1);
        int cod = construirHeap(h, p, 10);
        int *m = (int *) extrairMinimo(h);
        memIniciarCenario(0);
        VERIFICA(cod == HEAP_SUCESSO && m != NULL && *m == 1 && memAlocacoes == aloc &&
                 memFalhasGeradas == 1, "construirHeap e extrairMinimo nao alocam nada");
        destruirHeap(h);
    }

    secao("parametros invalidos");
    {
        h = criarHeap(comparaInt);
        for (i = 0; i < 5; i++){ v[i] = i; p[i] = &v[i]; }
        VERIFICA(construirHeap(NULL, p, 5) == HEAP_ERRO_PARAMETRO, "heap NULL");
        VERIFICA(construirHeap(h, NULL, 5) == HEAP_ERRO_PARAMETRO, "vetor NULL com quantidade > 0");
        VERIFICA(construirHeap(h, p, -1) == HEAP_ERRO_PARAMETRO, "quantidade negativa");
        p[3] = NULL;
        VERIFICA(construirHeap(h, p, 5) == HEAP_ERRO_PARAMETRO && h->quantidade == 0 &&
                 h->elementos == NULL, "elemento NULL recusado; heap inalterado");
        VERIFICA(p[0] == &v[0] && p[4] == &v[4], "vetor inalterado no erro");
        VERIFICA(construirHeap(h, NULL, 0) == HEAP_SUCESSO && heapVazio(h), "vetor NULL com 0 elementos: vazio");
        p[3] = &v[3];
        construirHeap(h, p, 5);
        void *antes0 = h->elementos[0];
        peneirarAbaixo(h, -1); peneirarAbaixo(h, 5); peneirarAbaixo(h, 1000); peneirarAbaixo(NULL, 0);
        VERIFICA(h->elementos[0] == antes0 && propriedadeHeap(h), "peneirarAbaixo fora do intervalo: nada");
        destruirHeap(h);
    }

    secao("casos pequenos: 0, 1, 2, par, impar (propriedade a cada extracao)");
    {
        int um[] = {7}, dois[] = {9, 4}, doisIg[] = {5, 5};
        int par[] = {8, 3, 5, 1, 9, 2, 7, 4, 6, 0};
        int impar[] = {8, 3, 5, 1, 9, 2, 7, 4, 6, 0, -3};
        VERIFICA(ordenarEComparar(NULL, 0, 1), "vazio (0 elementos)");
        VERIFICA(ordenarEComparar(um, 1, 1), "um elemento");
        VERIFICA(ordenarEComparar(dois, 2, 1), "dois elementos (so filho esquerdo)");
        VERIFICA(ordenarEComparar(doisIg, 2, 1), "dois elementos iguais");
        VERIFICA(ordenarEComparar(par, 10, 1), "10 elementos (ultimo interno com um filho)");
        VERIFICA(ordenarEComparar(impar, 11, 1), "11 elementos (todos internos com dois filhos)");
        int n, ok = 1;
        for (n = 0; n <= 64 && ok; n++){   /* todos os tamanhos ate 64 */
            int k;
            for (k = 0; k < n; k++) v[k] = aleatorio(20) - 10;
            ok = ordenarEComparar(v, n, 1);
        }
        VERIFICA(ok, "tamanhos 0..64 aleatorios com repetidos e negativos");
    }

    secao("extracao passo a passo: um filho, dois filhos, raiz unica");
    {
        h = criarHeap(comparaInt);
        int w[] = {1, 2, 3};      /* ja e heap: build nao troca nada */
        for (i = 0; i < 3; i++) p[i] = &w[i];
        comparacoes = 0;
        construirHeap(h, p, 3);
        VERIFICA(p[0] == &w[0] && p[1] == &w[1] && p[2] == &w[2] && comparacoes == 2,
                 "build em [1,2,3]: 2 comparacoes, nenhuma troca");
        VERIFICA(*(int *) extrairMinimo(h) == 1, "extrai 1");
        /* raiz recebe o ultimo (3); filhos: so o 2 -> troca */
        VERIFICA(h->quantidade == 2 && *(int *) h->elementos[0] == 2 && *(int *) h->elementos[1] == 3 &&
                 *(int *) h->elementos[2] == 1, "[2,3 | 1]: minimo guardado na posicao liberada");
        VERIFICA(*(int *) extrairMinimo(h) == 2 && h->quantidade == 1 && *(int *) h->elementos[0] == 3,
                 "extrai 2 (raiz com um filho)");
        VERIFICA(*(int *) extrairMinimo(h) == 3 && heapVazio(h), "extrai 3 (raiz unica): vazio");
        VERIFICA(*(int *) p[0] == 3 && *(int *) p[1] == 2 && *(int *) p[2] == 1, "vetor final em ordem nao crescente");
        VERIFICA(extrairMinimo(h) == NULL && extrairMinimo(h) == NULL && h->quantidade == 0,
                 "extrair do heap vazio: NULL repetidamente, quantidade continua 0");
        destruirHeap(h);
    }

    secao("crescente, decrescente, repetidos, negativos e extremos");
    {
        static int g[1000];
        int ok;
        for (i = 0; i < 1000; i++) g[i] = i;
        ok = ordenarEComparar(g, 1000, 0);
        VERIFICA(ok, "1000 crescentes");
        for (i = 0; i < 1000; i++) g[i] = 1000 - i;
        VERIFICA(ordenarEComparar(g, 1000, 0), "1000 decrescentes");
        for (i = 0; i < 1000; i++) g[i] = 42;
        VERIFICA(ordenarEComparar(g, 1000, 0), "1000 iguais");
        for (i = 0; i < 1000; i++) g[i] = aleatorio(3);
        VERIFICA(ordenarEComparar(g, 1000, 0), "1000 com 3 valores distintos");
        for (i = 0; i < 1000; i++) g[i] = -aleatorio(100000);
        VERIFICA(ordenarEComparar(g, 1000, 0), "1000 negativos");
        for (i = 0; i < 1000; i++) g[i] = (i % 3 == 0) ? INT_MIN : (i % 3 == 1 ? INT_MAX : 0);
        VERIFICA(ordenarEComparar(g, 1000, 1), "INT_MIN, INT_MAX e 0 (comparacao sem subtracao)");

        /* crescente: o build so compara, nunca troca */
        h = criarHeap(comparaInt);
        for (i = 0; i < 64; i++){ v[i] = i; p[i] = &v[i]; }
        construirHeap(h, p, 64);
        ok = 1;
        for (i = 0; i < 64; i++) if (p[i] != &v[i]) ok = 0;
        VERIFICA(ok, "entrada crescente ja e heap: nenhuma troca no build");
        destruirHeap(h);
    }

    secao("chave composta: empates resolvidos pela chegada (p. 6)");
    {
        Paciente pac[12];
        void *pp[12];
        int prioridades[12] = {2, 1, 3, 1, 2, 1, 3, 2, 1, 3, 2, 1};
        for (i = 0; i < 12; i++){ pac[i].prioridade = prioridades[i]; pac[i].chegada = i; pp[i] = &pac[i]; }
        h = criarHeap(comparaPaciente);
        construirHeap(h, pp, 12);
        int ok = propriedadeHeap(h), anteriorP = -1, anteriorC = -1;
        for (i = 0; i < 12; i++){
            Paciente *x = (Paciente *) extrairMinimo(h);
            if (x->prioridade < anteriorP || (x->prioridade == anteriorP && x->chegada <= anteriorC)) ok = 0;
            anteriorP = x->prioridade; anteriorC = x->chegada;
            if (!propriedadeHeap(h)) ok = 0;
        }
        VERIFICA(ok, "saida por (prioridade, chegada): ordem total, deterministica");
        destruirHeap(h);

        /* sem a chegada na chave o heap NAO e estavel: so por prioridade, a
           ordem entre iguais depende das trocas (documentado) */
        Paciente a1 = {1, 0}, a2 = {1, 1}, a3 = {1, 2};
        void *trio[3] = {&a1, &a2, &a3};
        h = criarHeap(comparaPaciente);
        construirHeap(h, trio, 3);
        VERIFICA(extrairMinimo(h) == &a1 && extrairMinimo(h) == &a2 && extrairMinimo(h) == &a3,
                 "chave composta com prioridades iguais: chegada crescente");
        destruirHeap(h);
    }

    secao("elementos genericos diferentes de tarefas (textos)");
    {
        char *nomes[] = {"pera", "abacaxi", "uva", "banana", "caju", "acerola", "uva", "manga"};
        const char *esperado[] = {"abacaxi", "acerola", "banana", "caju", "manga", "pera", "uva", "uva"};
        void *vt[8];
        for (i = 0; i < 8; i++) vt[i] = nomes[i];
        h = criarHeap(comparaTexto);
        construirHeap(h, vt, 8);
        int ok = propriedadeHeap(h);
        for (i = 0; i < 8; i++){
            char *s = (char *) extrairMinimo(h);
            if (strcmp(s, esperado[i]) != 0) ok = 0;
        }
        VERIFICA(ok, "textos em ordem alfabetica (strcmp)");
        VERIFICA(strcmp(nomes[0], "pera") == 0 && strcmp(nomes[7], "manga") == 0, "textos nao alterados");
        destruirHeap(h);
    }

    secao("propriedade dos recursos: destruir nao toca vetor nem elementos");
    {
        int *dados = malloc(sizeof(int) * 20);
        void **vet = malloc(sizeof(void *) * 20);
        for (i = 0; i < 20; i++){ dados[i] = 20 - i; vet[i] = &dados[i]; }
        long antes = memVivos;
        h = criarHeap(comparaInt);
        construirHeap(h, vet, 20);
        for (i = 0; i < 5; i++) extrairMinimo(h);     /* destruir no meio */
        destruirHeap(h);
        VERIFICA(memVivos == antes, "so o descritor foi liberado");
        int ok = 1, soma = 0;
        for (i = 0; i < 20; i++) soma += *(int *) vet[i];
        if (soma != 210) ok = 0;
        for (i = 0; i < 20; i++) if (dados[i] != 20 - i) ok = 0;
        VERIFICA(ok, "elementos intactos e o vetor ainda aponta para todos eles");
        free(vet); free(dados);                        /* o chamador libera */

        /* reconstruir com outro vetor substitui o anterior */
        int a[3] = {3, 1, 2}, b[2] = {9, 8};
        void *va[3] = {&a[0], &a[1], &a[2]}, *vb[2] = {&b[0], &b[1]};
        h = criarHeap(comparaInt);
        construirHeap(h, va, 3);
        construirHeap(h, vb, 2);
        VERIFICA(h->elementos == vb && *(int *) extrairMinimo(h) == 8 && *(int *) extrairMinimo(h) == 9 &&
                 heapVazio(h), "nova construcao substitui o vetor");
        destruirHeap(h);
    }

    secao("aleatorios comparados com qsort (varias sementes e tamanhos)");
    {
        int ok = 1, t, n;
        int *g = malloc(sizeof(int) * 5000);
        for (t = 0; t < 40 && ok; t++){
            n = 1 + aleatorio(5000);
            for (i = 0; i < n; i++) g[i] = aleatorio(1 + aleatorio(100000)) - 50000;
            ok = ordenarEComparar(g, n, 0);
        }
        VERIFICA(ok, "40 vetores de 1 a 5000 elementos");
        free(g);
    }

    secao("100.000 elementos e complexidade (comparacoes contadas)");
    {
        int n = 100000, ok;
        int *g = malloc(sizeof(int) * n);
        for (i = 0; i < n; i++) g[i] = aleatorio(INT_MAX) - (INT_MAX / 2);
        double t0 = agoraSegundos();
        ok = ordenarEComparar(g, n, 0);
        double t1 = agoraSegundos();
        VERIFICA(ok, "100.000 aleatorios = qsort");
        printf("      100.000 aleatorios: construir + extrair + conferencias %.3f s (-O0, verificador)\n", t1 - t0);
        for (i = 0; i < n; i++) g[i] = n - i;
        VERIFICA(ordenarEComparar(g, n, 0), "100.000 decrescentes");
        for (i = 0; i < n; i++) g[i] = i % 7;
        VERIFICA(ordenarEComparar(g, n, 0), "100.000 com repetidos");

        /* comparacoes do build-heap: limite teorico 2n (cada no interno
           desce no maximo a sua altura, 2 comparacoes por nivel; soma das
           alturas < n). Medido para tamanhos crescentes. */
        void **vet = malloc(sizeof(void *) * n);
        int tamanhos[] = {1000, 10000, 100000}, k, okBuild = 1, okExtr = 1;
        for (k = 0; k < 3; k++){
            int m = tamanhos[k];
            for (i = 0; i < m; i++){ g[i] = aleatorio(1000000); vet[i] = &g[i]; }
            h = criarHeap(comparaInt);
            comparacoes = 0;
            construirHeap(h, vet, m);
            long cb = comparacoes;
            comparacoes = 0;
            while (!heapVazio(h)) extrairMinimo(h);
            long ce = comparacoes;
            destruirHeap(h);
            /* pior caso (decrescente) */
            for (i = 0; i < m; i++){ g[i] = m - i; vet[i] = &g[i]; }
            h = criarHeap(comparaInt);
            comparacoes = 0;
            construirHeap(h, vet, m);
            long cbPior = comparacoes;
            destruirHeap(h);
            printf("      n=%6d: build %7ld comp. (%.2f/n; decrescente %.2f/n), extracoes %8ld comp. (%.2f / (n log2 n))\n",
                   m, cb, (double) cb / m, (double) cbPior / m, ce, (double) ce / ((double) m * teto_log2(m)));
            if (cb > 2L * m || cbPior > 2L * m) okBuild = 0;
            if (ce > 2L * m * teto_log2(m)) okExtr = 0;
        }
        VERIFICA(okBuild, "build-heap: comparacoes <= 2n em todos os tamanhos (linear)");
        VERIFICA(okExtr, "n extracoes: comparacoes <= 2 n log2 n");
        free(vet);
        free(g);
    }

    secao("memoria");
    VERIFICA(memVivos == vivosInicio, "nenhum bloco restante");
    VERIFICA(memErros == 0, "nenhuma liberacao invalida ou dupla");
    printf("      alocacoes %ld, liberacoes %ld\n", memAlocacoes, memLiberacoes);
    memLiberarTabela();
    return resumoTestes("testeHeap");
}
