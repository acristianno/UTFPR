/* Medicao da contagem e da enumeracao dos caminhos criticos - Fase 6,
   RF3 (parte 2). NAO substitui o benchmark final da Fase 9.

   Uso: desempenhoCaminhosCriticos <V1> [V2 ...]
        le build/projeto_<V>.txt, criado por GeradorProjeto (semente fixa,
        3 dependencias por tarefa: E ~ 3V). Ver "mingw32-make desempenho-caminhos".

   Cada tempo e a MEDIANA de REPETICOES execucoes, em segundos. Nenhuma
   impressao dentro dos trechos medidos: a enumeracao usa uma funcao de
   processamento que so conta (contarApenas). A liberacao das estruturas
   auxiliares da contagem e da enumeracao acontece DENTRO das operacoes
   (incluida nos tempos); os resultados de ordenacao e CPM ja foram medidos
   nas Fases 4 e 5.

   A) projetos gerados: carregar, Kahn, CPM, contagem, enumeracao e, a parte,
      validarEntradasCaminhosCPM (que a contagem e a enumeracao executam antes
      de comecar: O(V+E), mesma validacao da ordenacao da Fase 5);
   B) "escadas" de k ramificacoes binarias (2^k caminhos de 2k+1 tarefas):
      contagem x enumeracao, tempo por caminho e por vertice entregue;
      a mesma enumeracao com a Pilha do Cap4 (variante SO desta ferramenta,
      para sustentar a decisao D51); e enumerar + escrever num arquivo
      (volume de saida em bytes);
   C) cadeia de 100.000 tarefas (1 caminho de 100.000 vertices);
   D) contagens impraticaveis de enumerar (2^30, 2^63, 2^64+): so contagem. */
#include "../CPM/CPM.h"

#define REPETICOES 5
#define LIMITE_ENUMERAR 20000000ULL     /* acima disso, so a contagem */

int comparaDouble(const void *a, const void *b){
    double x = *(const double *) a, y = *(const double *) b;
    return (x > y) - (x < y);
}
double mediana(double *v){
    qsort(v, REPETICOES, sizeof(double), comparaDouble);
    return v[REPETICOES / 2];
}

typedef struct { unsigned long long caminhos, vertices; int maior; } Contador;
int contarApenas(pVertice const *cam, int n, void *contexto){
    Contador *c = (Contador *) contexto;
    (void) cam;
    c->caminhos++;
    c->vertices += (unsigned long long) n;
    if (n > c->maior) c->maior = n;
    return CPM_CAMINHO_CONTINUAR;
}

/* --------------------------------------------------------------------- */
/* projetos montados em memoria                                          */
/* --------------------------------------------------------------------- */
int tarefa(pDProjeto p, const char *id, int d){ return incluirTarefa(p, id, "t", d) == PROJETO_SUCESSO; }
int dep(pDProjeto p, const char *a, const char *b){ return incluirDependencia(p, a, b) == PROJETO_SUCESSO; }

/* X0 -> {A0,B0} -> X1 -> ... -> Xk, duracao 1: 2^k caminhos de 2k+1 tarefas */
pDProjeto projetoEscada(int k){
    char a[32], b[32], x[32], y[32];
    int i, ok = 1;
    pDProjeto p = criarProjeto();
    for (i = 0; i <= k && ok; i++){
        snprintf(a, sizeof a, "X%d", i); ok = tarefa(p, a, 1);
        if (i < k){
            snprintf(a, sizeof a, "A%d", i); ok = ok && tarefa(p, a, 1);
            snprintf(a, sizeof a, "B%d", i); ok = ok && tarefa(p, a, 1);
        }
    }
    for (i = 0; i < k && ok; i++){
        snprintf(x, sizeof x, "X%d", i); snprintf(y, sizeof y, "X%d", i + 1);
        snprintf(a, sizeof a, "A%d", i); snprintf(b, sizeof b, "B%d", i);
        ok = dep(p, x, a) && dep(p, a, y) && dep(p, x, b) && dep(p, b, y);
    }
    if (!ok){ fprintf(stderr, "falha ao montar a escada\n"); exit(3); }
    return p;
}
pDProjeto projetoCadeia(int n){
    char id[32], ant[32];
    int i;
    pDProjeto p = criarProjeto();
    for (i = 0; i < n; i++){
        snprintf(id, sizeof id, "T%d", i);
        if (!tarefa(p, id, (int) ((unsigned) i * 7u % 11u))) exit(3);
    }
    for (i = 1; i < n; i++){
        snprintf(ant, sizeof ant, "T%d", i - 1); snprintf(id, sizeof id, "T%d", i);
        if (!dep(p, ant, id)) exit(3);
    }
    return p;
}
void preparar(pDProjeto p, pResultadoOrdenacao ord, pResultadoCPM cpm){
    if (ordenacaoTopologica(p->grafo, ord) != GRAFO_SUCESSO || calcularCPM(p, ord, cpm) != CPM_SUCESSO){
        fprintf(stderr, "falha no Kahn/CPM\n"); exit(1);
    }
}

/* --------------------------------------------------------------------- */
/* VARIANTE DE COMPARACAO (nao usada pelo programa): a mesma DFS com a    */
/* Pilha do Cap4. Cada quadro e alocado (a pilha guarda void*), cada      */
/* empilhar aloca um noh e, sem "consultar o topo", o quadro e            */
/* desempilhado e reempilhado a cada sucessor critico.                    */
/* --------------------------------------------------------------------- */
typedef struct { pVertice vertice; pNoh proximo; int profundidade; } QuadroPilha;
long long alocacoesPilha = 0;

int enumerarComPilhaCap4(pDProjeto projeto, const ResultadoCPM *cpm, ProcessarCaminho processar, void *ctx){
    int V = quantidadeTarefas(projeto);
    pVertice *caminho = malloc(sizeof(pVertice) * (size_t) (V > 0 ? V : 1));
    pDPilha pilha = criarPilha();
    pNoh atual;
    if (caminho == NULL || pilha == NULL) return CPM_ERRO_MEMORIA;
    for (atual = projeto->grafo->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        pVertice s = (pVertice) atual->info;
        if (inicioCaminhoCritico(cpm, s) != 1) continue;
        QuadroPilha *q = malloc(sizeof *q);
        q->vertice = s; q->proximo = s->listaAdjacencias->primeiro; q->profundidade = 0;
        empilharInfo(pilha, q); alocacoesPilha += 2;
        while (pilhaVazia(pilha) != 0){
            q = (QuadroPilha *) desempilharInfo(pilha);
            caminho[q->profundidade] = q->vertice;
            if (q->vertice->grau == 0){
                processar((pVertice const *) caminho, q->profundidade + 1, ctx);
                free(q);
                continue;
            }
            while (q->proximo != NULL && arestaCritica(cpm, q->vertice, (pVertice) q->proximo->info) != 1)
                q->proximo = q->proximo->prox;
            if (q->proximo == NULL){ free(q); continue; }
            pVertice w = (pVertice) q->proximo->info;
            q->proximo = q->proximo->prox;
            empilharInfo(pilha, q); alocacoesPilha += 1;              /* reempilha o pai */
            QuadroPilha *f = malloc(sizeof *f);
            f->vertice = w; f->proximo = w->listaAdjacencias->primeiro; f->profundidade = q->profundidade + 1;
            empilharInfo(pilha, f); alocacoesPilha += 2;
        }
    }
    destruirPilha(pilha);
    free(caminho);
    return CPM_SUCESSO;
}

/* escreve num arquivo, como o ProjetoApp (volume de saida) */
int medirEscrita(pDProjeto p, const ResultadoOrdenacao *ord, const ResultadoCPM *cpm, long *bytes){
    FILE *f = fopen("build/caminhos_desempenho.txt", "wb");
    ContagemCaminhos impressos;
    if (f == NULL) return 0;
    int cod = mostrarCaminhosCriticos(p, ord, cpm, f, &impressos);
    *bytes = ftell(f);
    fclose(f);
    remove("build/caminhos_desempenho.txt");
    return cod == CPM_SUCESSO;
}

int main(int argc, char *argv[]){

    int a, rep;
    if (argc < 2){
        fprintf(stderr, "Uso: %s <V1> [V2 ...]   (le build/projeto_<V>.txt)\n", argv[0]);
        return 2;
    }
    printf("Caminhos criticos: contagem (DP) e enumeracao (DFS iterativa)\n"
           "mediana de %d repeticoes, segundos; -O2; sem impressao nos trechos medidos\n\n", REPETICOES);

    /* ------------------------------------------------------------------ */
    printf("A) projetos gerados (E ~ 3V)\n");
    printf("%7s %7s %9s %8s %8s %9s %10s %10s %9s %6s %12s %12s\n", "V", "E", "carregar", "kahn", "cpm",
           "validar", "contagem", "enumerar", "caminhos", "maior", "cont us/V+E", "enum us/V+E");
    for (a = 1; a < argc; a++){
        char caminho[256];
        double tCar[REPETICOES], tKahn[REPETICOES], tCpm[REPETICOES], tCont[REPETICOES], tEnum[REPETICOES], tVal[REPETICOES];
        int v = 0, e = 0, maior = 0;
        ContagemCaminhos cont;
        unsigned long long enumerados = 0;
        snprintf(caminho, sizeof caminho, "build/projeto_%s.txt", argv[a]);
        for (rep = 0; rep < REPETICOES; rep++){
            ResultadoLeitura rl; ResultadoOrdenacao ord; ResultadoCPM cpm; ContagemCaminhos proc;
            Contador c = {0, 0, 0};
            double t0 = relogioProjeto();
            pDProjeto p = lerProjeto(caminho, &rl, NULL);
            double t1 = relogioProjeto();
            if (p == NULL){ fprintf(stderr, "%s: %s\n", caminho, rl.mensagem); return 1; }
            v = quantidadeTarefas(p); e = quantidadeDependencias(p);
            int cod = ordenacaoTopologica(p->grafo, &ord);
            double t2 = relogioProjeto();
            cod = cod == GRAFO_SUCESSO ? calcularCPM(p, &ord, &cpm) : cod;
            double t3 = relogioProjeto();
            cod = cod == CPM_SUCESSO ? contarCaminhosCriticos(p, &ord, &cpm, &cont) : cod;
            double t4 = relogioProjeto();
            if (cod != CPM_SUCESSO){ fprintf(stderr, "falha (%d)\n", cod); return 1; }
            double t5 = t4;
            if (!cont.overflow && cont.quantidade <= LIMITE_ENUMERAR){
                cod = enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &c, &proc);
                t5 = relogioProjeto();
                if (cod != CPM_SUCESSO || proc.quantidade != cont.quantidade){ fprintf(stderr, "enumeracao divergiu\n"); return 1; }
            }
            double t6 = relogioProjeto();
            if (validarEntradasCaminhosCPM(p, &ord, &cpm) != CPM_SUCESSO){ fprintf(stderr, "validacao falhou\n"); return 1; }
            tVal[rep] = relogioProjeto() - t6;
            enumerados = c.caminhos; maior = c.maior;
            tCar[rep] = t1 - t0; tKahn[rep] = t2 - t1; tCpm[rep] = t3 - t2; tCont[rep] = t4 - t3; tEnum[rep] = t5 - t4;
            liberarResultadoCPM(&cpm); liberarResultadoOrdenacao(&ord); destruirProjeto(p);
        }
        double mc = mediana(tCont), me = mediana(tEnum);
        printf("%7d %7d %9.4f %8.4f %8.4f %9.6f %10.6f %10.6f %9llu %6d %12.4f %12.4f\n", v, e, mediana(tCar),
               mediana(tKahn), mediana(tCpm), mediana(tVal), mc, me, enumerados, maior,
               mc * 1e6 / (double) (v + e), me * 1e6 / (double) (v + e));
    }

    /* ------------------------------------------------------------------ */
    printf("\nB) escadas: k ramificacoes binarias, 2^k caminhos de 2k+1 tarefas (V = 3k+1, E = 4k)\n");
    printf("%3s %5s %9s %10s %10s %12s %11s %10s %12s %12s %12s\n", "k", "V", "caminhos", "contagem",
           "enumerar", "us/caminho", "ns/vertice", "pilhaCap4", "pilha/vetor", "aloc.pilha", "esc.bytes");
    {
        static const int ks[] = { 10, 12, 14, 16, 18, 20 };
        int i;
        for (i = 0; i < (int) (sizeof ks / sizeof ks[0]); i++){
            int k = ks[i];
            pDProjeto p = projetoEscada(k);
            ResultadoOrdenacao ord; ResultadoCPM cpm; ContagemCaminhos cont, proc;
            double tCont[REPETICOES], tEnum[REPETICOES], tPilha[REPETICOES], tEsc[REPETICOES];
            Contador c = {0, 0, 0};
            long bytes = 0;
            preparar(p, &ord, &cpm);
            for (rep = 0; rep < REPETICOES; rep++){
                Contador cv = {0, 0, 0}, cp = {0, 0, 0};
                double t0 = relogioProjeto();
                contarCaminhosCriticos(p, &ord, &cpm, &cont);
                double t1 = relogioProjeto();
                enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &cv, &proc);
                double t2 = relogioProjeto();
                alocacoesPilha = 0;
                enumerarComPilhaCap4(p, &cpm, contarApenas, &cp);
                double t3 = relogioProjeto();
                if (cv.caminhos != cont.quantidade || cp.caminhos != cont.quantidade){ fprintf(stderr, "divergiu\n"); return 1; }
                tCont[rep] = t1 - t0; tEnum[rep] = t2 - t1; tPilha[rep] = t3 - t2;
                tEsc[rep] = 0;
                if (k <= 16){
                    double t4 = relogioProjeto();
                    if (!medirEscrita(p, &ord, &cpm, &bytes)){ fprintf(stderr, "escrita falhou\n"); return 1; }
                    tEsc[rep] = relogioProjeto() - t4;
                }
                c = cv;
            }
            double me = mediana(tEnum), mp = mediana(tPilha);
            printf("%3d %5d %9llu %10.6f %10.6f %12.4f %11.2f %10.6f %12.2f %12lld", k, quantidadeTarefas(p),
                   cont.quantidade, mediana(tCont), me, me * 1e6 / (double) c.caminhos,
                   me * 1e9 / (double) c.vertices, mp, mp / me, alocacoesPilha);
            if (k <= 16) printf(" %12ld  (enumerar+escrever %.4f s)", bytes, mediana(tEsc));
            else         printf(" %12s  (escrita nao medida)", "-");
            printf("\n");
            liberarResultadoCPM(&cpm); liberarResultadoOrdenacao(&ord); destruirProjeto(p);
        }
    }

    /* ------------------------------------------------------------------ */
    printf("\nC) cadeia de 100.000 tarefas (1 caminho critico de 100.000 vertices)\n");
    {
        pDProjeto p = projetoCadeia(100000);
        ResultadoOrdenacao ord; ResultadoCPM cpm; ContagemCaminhos cont, proc;
        double tCont[REPETICOES], tEnum[REPETICOES];
        Contador c = {0, 0, 0};
        preparar(p, &ord, &cpm);
        for (rep = 0; rep < REPETICOES; rep++){
            Contador cv = {0, 0, 0};
            double t0 = relogioProjeto();
            contarCaminhosCriticos(p, &ord, &cpm, &cont);
            double t1 = relogioProjeto();
            enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &cv, &proc);
            double t2 = relogioProjeto();
            tCont[rep] = t1 - t0; tEnum[rep] = t2 - t1; c = cv;
        }
        printf("   caminhos %llu, comprimento %d; contagem %.6f s; enumeracao %.6f s\n",
               cont.quantidade, c.maior, mediana(tCont), mediana(tEnum));
        liberarResultadoCPM(&cpm); liberarResultadoOrdenacao(&ord); destruirProjeto(p);
    }

    /* ------------------------------------------------------------------ */
    printf("\nD) contagens impraticaveis de enumerar (so contagem)\n");
    {
        int bits = 0, i;
        unsigned long long x;
        for (x = ULLONG_MAX; x != 0; x >>= 1) bits++;
        int ks[3];
        ks[0] = 30; ks[1] = bits - 1; ks[2] = bits;
        for (i = 0; i < 3; i++){
            pDProjeto p = projetoEscada(ks[i]);
            ResultadoOrdenacao ord; ResultadoCPM cpm; ContagemCaminhos cont;
            double t[REPETICOES];
            preparar(p, &ord, &cpm);
            for (rep = 0; rep < REPETICOES; rep++){
                double t0 = relogioProjeto();
                contarCaminhosCriticos(p, &ord, &cpm, &cont);
                t[rep] = relogioProjeto() - t0;
            }
            printf("   2^%d: V = %d; contagem ", ks[i], quantidadeTarefas(p));
            escreverContagemCaminhos(stdout, &cont);
            printf("; %.6f s\n", mediana(t));
            liberarResultadoCPM(&cpm); liberarResultadoOrdenacao(&ord); destruirProjeto(p);
        }
    }
    return 0;
}
