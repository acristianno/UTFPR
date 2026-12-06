/* Medicao da ordenacao topologica (Kahn) e da identificacao de ciclos -
   Fase 4, RF2. NAO substitui o benchmark final do CPM (Fase 9).

   Uso: desempenhoOrdenacao <V1> [V2 ...]
        le build/projeto_<V>.txt, criado por GeradorProjeto (semente fixa,
        3 dependencias por tarefa: E ~ 3V). Ver "mingw32-make desempenho-ordenacao".

   Cenarios, para cada V (cada coluna = MEDIANA de REPETICOES execucoes;
   nenhuma impressao de vertices dentro dos trechos medidos):
   A) DAG gerado (arquivo):
      carregar = lerProjeto (arquivo + grafo); kahn = ordenacaoTopologica;
      liberar = liberarResultadoOrdenacao.
   B) o mesmo DAG + 1 aresta de retorno, partindo da ultima tarefa da ordem:
      B1) para T1, a unica tarefa sem predecessores: o grafo inteiro fica
          bloqueado e o Kahn nao processa nenhuma tarefa;
      B2) para o primeiro predecessor dessa ultima tarefa (ciclo de 2):
          o Kahn processa quase tudo antes de parar.
      total = ordenacaoTopologica (Kahn + identificacao do ciclo);
      ciclo = identificarCiclo isolado, sobre o mesmo resultado parcial;
      liberar.
   C) anel de V vertices (0 -> 1 -> ... -> V-1 -> 0), ids inteiros,
      construido em memoria (E = V): construir = incluirVertice/incluirAresta;
      total, ciclo e liberar como em B. O percurso de identificacao tem V passos.

   A coluna "kahn*" de B e C e uma ESTIMATIVA: mediana(total) - mediana(ciclo);
   o Kahn nao e medido isoladamente nesses cenarios porque a ordenacao chama
   identificarCiclo ao detectar o ciclo. */
#include "../Projeto/Projeto.h"

#define REPETICOES 5

int comparaDouble(const void *a, const void *b){
    double x = *(const double *) a, y = *(const double *) b;
    return (x > y) - (x < y);
}
double mediana(double *v){
    qsort(v, REPETICOES, sizeof(double), comparaDouble);
    return v[REPETICOES / 2];
}

int comparaVerticeInteiro(void *v1, void *v2){
    int a = *(int *) ((pVertice) v1)->id, b = *(int *) ((pVertice) v2)->id;
    return (a > b) - (a < b);
}
unsigned long hashVerticeInteiro(void *v){
    return (unsigned long) (*(int *) ((pVertice) v)->id) * 2654435761UL;
}

/* mede o ciclo isolado: descarta o ciclo do resultado e identifica de novo */
double medirCicloIsolado(pDGrafo g, pResultadoOrdenacao r){
    free(r->ciclo);
    r->ciclo = NULL;
    r->quantidadeCiclo = 0;
    double t0 = relogioProjeto();
    int cod = identificarCiclo(g, r);
    double t1 = relogioProjeto();
    if (cod != GRAFO_CICLO){ fprintf(stderr, "identificarCiclo falhou (%d)\n", cod); exit(1); }
    return t1 - t0;
}

/* cenario B: paraT1 = 1 (B1) ou 0 (B2, primeiro predecessor da ultima tarefa) */
int cenarioB(const char *v, int paraT1){
    char caminho[256];
    snprintf(caminho, sizeof caminho, "build/projeto_%s.txt", v);
    double tTot[REPETICOES], tCic[REPETICOES], tLib[REPETICOES];
    int nv = 0, ne = 0, tamCiclo = 0, ordenados = 0, rep;
    for (rep = 0; rep < REPETICOES; rep++){
        ResultadoLeitura rl;
        ResultadoOrdenacao r;
        pDProjeto p = lerProjeto(caminho, &rl, NULL);
        if (p == NULL){ fprintf(stderr, "%s: %s\n", caminho, rl.mensagem); return 1; }
        ordenacaoTopologica(p->grafo, &r);
        pVertice fim = r.ordem[r.quantidadeOrdenada - 1];
        liberarResultadoOrdenacao(&r);
        const char *destino = "T1";
        if (!paraT1){
            if (fim->listaPredecessores->primeiro == NULL){ fprintf(stderr, "sem predecessor\n"); return 1; }
            destino = ((pTarefa) ((pVertice) fim->listaPredecessores->primeiro->info)->id)->id;
        }
        if (incluirDependencia(p, ((pTarefa) fim->id)->id, destino) != PROJETO_SUCESSO){
            fprintf(stderr, "falha ao incluir a aresta de retorno\n"); return 1;
        }
        nv = quantidadeTarefas(p);
        ne = quantidadeDependencias(p);
        double t0 = relogioProjeto();
        int cod = ordenacaoTopologica(p->grafo, &r);
        double t1 = relogioProjeto();
        if (cod != GRAFO_CICLO){ fprintf(stderr, "esperado ciclo (%d)\n", cod); return 1; }
        tamCiclo  = r.quantidadeCiclo - 1;
        ordenados = r.quantidadeOrdenada;
        tTot[rep] = t1 - t0;
        tCic[rep] = medirCicloIsolado(p->grafo, &r);
        double t2 = relogioProjeto();
        liberarResultadoOrdenacao(&r);
        double t3 = relogioProjeto();
        tLib[rep] = t3 - t2;
        destruirProjeto(p);
    }
    double mt = mediana(tTot), mc = mediana(tCic);
    printf("%8d %8d %10.4f %10.6f %10.4f %10.6f %10d %8d\n", nv, ne, mt, mc, mt - mc,
           mediana(tLib), ordenados, tamCiclo);
    return 0;
}

int main(int argc, char *argv[]){

    if (argc < 2){
        fprintf(stderr, "Uso: %s <V1> [V2 ...]   (le build/projeto_<V>.txt)\n", argv[0]);
        return 2;
    }

    printf("Ordenacao topologica e ciclos (mediana de %d repeticoes, segundos; -O2)\n\n", REPETICOES);
    printf("A) DAG gerado\n");
    printf("%8s %8s %10s %10s %10s %12s\n", "V", "E", "carregar", "kahn", "liberar", "kahn us/(V+E)");
    int a;
    for (a = 1; a < argc; a++){
        char caminho[256];
        snprintf(caminho, sizeof caminho, "build/projeto_%s.txt", argv[a]);
        double tCarga[REPETICOES], tKahn[REPETICOES], tLib[REPETICOES];
        int v = 0, e = 0, rep;
        for (rep = 0; rep < REPETICOES; rep++){
            ResultadoLeitura rl;
            ResultadoOrdenacao r;
            double t0 = relogioProjeto();
            pDProjeto p = lerProjeto(caminho, &rl, NULL);
            double t1 = relogioProjeto();
            if (p == NULL){ fprintf(stderr, "%s: %s\n", caminho, rl.mensagem); return 1; }
            v = quantidadeTarefas(p);
            e = quantidadeDependencias(p);
            double t2 = relogioProjeto();
            int cod = ordenacaoTopologica(p->grafo, &r);
            double t3 = relogioProjeto();
            if (cod != GRAFO_SUCESSO){ fprintf(stderr, "esperado DAG (%d)\n", cod); return 1; }
            double t4 = relogioProjeto();
            liberarResultadoOrdenacao(&r);
            double t5 = relogioProjeto();
            tCarga[rep] = t1 - t0; tKahn[rep] = t3 - t2; tLib[rep] = t5 - t4;
            destruirProjeto(p);
        }
        double mk = mediana(tKahn);
        printf("%8d %8d %10.4f %10.4f %10.6f %12.4f\n", v, e, mediana(tCarga), mk,
               mediana(tLib), mk * 1e6 / (double) (v + e));
    }

    printf("\nB1) DAG gerado + aresta de retorno ultima -> T1 (grafo inteiro bloqueado)\n");
    printf("%8s %8s %10s %10s %10s %10s %10s %8s\n", "V", "E", "total", "ciclo", "kahn*",
           "liberar", "ordenados", "|ciclo|");
    for (a = 1; a < argc; a++) if (cenarioB(argv[a], 1)) return 1;

    printf("\nB2) DAG gerado + aresta de retorno ultima -> seu predecessor (bloqueio no fim)\n");
    printf("%8s %8s %10s %10s %10s %10s %10s %8s\n", "V", "E", "total", "ciclo", "kahn*",
           "liberar", "ordenados", "|ciclo|");
    for (a = 1; a < argc; a++) if (cenarioB(argv[a], 0)) return 1;

    printf("\nC) anel de V vertices (todos no ciclo, E = V)\n");
    printf("%8s %8s %10s %10s %10s %10s %10s %8s\n",
           "V", "E", "construir", "total", "ciclo", "kahn*", "liberar", "|ciclo|");
    for (a = 1; a < argc; a++){
        int n = atoi(argv[a]), i, rep, tamCiclo = 0;
        int *ids = malloc(sizeof(int) * (size_t) n);
        if (ids == NULL){ fprintf(stderr, "sem memoria\n"); return 3; }
        for (i = 0; i < n; i++) ids[i] = i;
        double tCons[REPETICOES], tTot[REPETICOES], tCic[REPETICOES], tLib[REPETICOES];
        for (rep = 0; rep < REPETICOES; rep++){
            ResultadoOrdenacao r;
            double t0 = relogioProjeto();
            pDGrafo g = criarGrafoComHash(0, hashVerticeInteiro, comparaVerticeInteiro);
            for (i = 0; i < n; i++) incluirVertice(g, &ids[i], comparaVerticeInteiro);
            for (i = 0; i < n; i++) incluirAresta(g, &ids[i], &ids[(i + 1) % n], comparaVerticeInteiro);
            double t1 = relogioProjeto();
            int cod = ordenacaoTopologica(g, &r);
            double t2 = relogioProjeto();
            if (cod != GRAFO_CICLO){ fprintf(stderr, "esperado ciclo (%d)\n", cod); return 1; }
            tamCiclo = r.quantidadeCiclo - 1;
            tCons[rep] = t1 - t0;
            tTot[rep]  = t2 - t1;
            tCic[rep]  = medirCicloIsolado(g, &r);
            double t3 = relogioProjeto();
            liberarResultadoOrdenacao(&r);
            double t4 = relogioProjeto();
            tLib[rep] = t4 - t3;
            destruirGrafo(g, NULL);
        }
        double mt = mediana(tTot), mc = mediana(tCic);
        printf("%8d %8d %10.4f %10.4f %10.4f %10.4f %10.6f %8d\n", n, n, mediana(tCons), mt, mc,
               mt - mc, mediana(tLib), tamCiclo);
        free(ids);
    }
    return 0;
}
