/* Medicao da simulacao de atrasos - Fase 8, RF6. NAO substitui o benchmark
   final da Fase 9.

   Uso: desempenhoSimulacao <V1> [V2 ...]
        le build/projeto_<V>.txt, criado por GeradorProjeto (semente fixa,
        3 dependencias por tarefa: E ~ 3V). Ver "mingw32-make desempenho-simulacao".

   Cada tempo e a MEDIANA de REPETICOES execucoes, em segundos (D96). Em cada
   repeticao o projeto e carregado de novo (carregar, Kahn e CPM original
   tambem sao medianas). Etapas medidas SEPARADAMENTE, sem impressao no
   console dentro dos trechos medidos:
     validar   validarSimulacao (ordenacao + CPM original + tarefa + limites)
     recalc    calcularCPM com a duracao simulada ativa (mesma ordenacao)
     compCam   compararCaminhosCriticos (comparacao estrutural exata)
     compTar   compararTarefasCriticas
     contagem  contarCaminhosCriticos do cenario simulado
     simular   simularAtraso completo (= validar + contagem anterior + recalc
               + contagem simulada + comparacoes), SEM apresentacao
     apresR    mostrarSimulacao modo resumo, escrevendo num arquivo
     apresC    mostrarSimulacao modo completo, escrevendo num arquivo: INCLUI
               formatacao, a tabela de tempos alterados, a ENUMERACAO dos
               caminhos antes e depois e a escrita (so quando viavel)
   Liberacoes ficam fora dos trechos medidos (um free cada).

   A) projetos gerados, 4 cenarios: atraso em tarefa critica (+5), atraso
      menor que a folga (folga - 1), igual a folga, maior que a folga (+1);
   B) muitos caminhos criticos (escadas 2^k, overflow): simulacao e
      apresentacao resumo; apresentacao completa so em k = 14;
   C) cadeia de 100.000 tarefas (todas criticas). */
#include "../Simulacao/Simulacao.h"

#define REPETICOES 5
#define LIMITE_APRESENTAR 200000ULL    /* caminhos (antes + depois) para o modo completo */
#define ARQ_SAIDA "build/simulacao_desempenho.txt"

int comparaDouble(const void *a, const void *b){
    double x = *(const double *) a, y = *(const double *) b;
    return (x > y) - (x < y);
}
double mediana(double *v){
    qsort(v, REPETICOES, sizeof(double), comparaDouble);
    return v[REPETICOES / 2];
}
long long maxLL(long long a, long long b){ return a > b ? a : b; }

/* --------------------------------------------------------------------- */
/* projetos montados em memoria                                          */
/* --------------------------------------------------------------------- */
int tarefa(pDProjeto p, const char *id, int d){ return incluirTarefa(p, id, "t", d) == PROJETO_SUCESSO; }
int dep(pDProjeto p, const char *a, const char *b){ return incluirDependencia(p, a, b) == PROJETO_SUCESSO; }
int incluirEscada(pDProjeto p, const char *pre, int k, int d0){
    char a[32], b[32], x[32], y[32];
    int i, ok = 1;
    for (i = 0; i <= k && ok; i++){
        snprintf(a, sizeof a, "%s%d", pre, i); ok = tarefa(p, a, i == 0 ? d0 : 1);
        if (i < k){
            snprintf(a, sizeof a, "%sA%d", pre, i); ok = ok && tarefa(p, a, 1);
            snprintf(a, sizeof a, "%sB%d", pre, i); ok = ok && tarefa(p, a, 1);
        }
    }
    for (i = 0; i < k && ok; i++){
        snprintf(x, sizeof x, "%s%d", pre, i); snprintf(y, sizeof y, "%s%d", pre, i + 1);
        snprintf(a, sizeof a, "%sA%d", pre, i); snprintf(b, sizeof b, "%sB%d", pre, i);
        ok = dep(p, x, a) && dep(p, a, y) && dep(p, x, b) && dep(p, b, y);
    }
    return ok;
}
pDProjeto projetoEscada(int k){
    pDProjeto p = criarProjeto();
    if (!incluirEscada(p, "X", k, 1)){ fprintf(stderr, "falha ao montar a escada\n"); exit(3); }
    return p;
}
pDProjeto projetoDuasEscadas(int k){
    char pk[32], qk[32];
    pDProjeto p = criarProjeto();
    snprintf(pk, sizeof pk, "P%d", k); snprintf(qk, sizeof qk, "Q%d", k);
    if (!(tarefa(p, "S", 0) && tarefa(p, "T", 0) && incluirEscada(p, "P", k, 1) && incluirEscada(p, "Q", k, 0) &&
          dep(p, "S", "P0") && dep(p, "S", "Q0") && dep(p, pk, "T") && dep(p, qk, "T"))){
        fprintf(stderr, "falha ao montar as escadas\n"); exit(3);
    }
    return p;
}
pDProjeto projetoCadeia(int n, int d){
    char id[32], ant[32];
    int i;
    pDProjeto p = criarProjeto();
    for (i = 0; i < n; i++){
        snprintf(id, sizeof id, "T%d", i);
        if (!tarefa(p, id, d)) exit(3);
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
/* medicao de um cenario (uma repeticao)                                 */
/* --------------------------------------------------------------------- */
typedef struct {
    double validar, recalc, compCam, compTar, contagem, simular, apresR, apresC;
    long   bytesC;
    long long aumento;
    int    mudou, apresentouC;
    ContagemCaminhos antes, depois;
} Medida;

void medirCenario(pDProjeto p, const ResultadoOrdenacao *ord, const ResultadoCPM *cpm, pVertice v, int k,
                  int permitirCompleta, Medida *m){
    pTarefa t = (pTarefa) v->id;
    int anterior = t->duracao, cod;
    pVertice achado;
    ResultadoCPM rec;
    ComparacaoCriticas cc;
    ContagemCaminhos cont;
    ResultadoSimulacao sim;
    FILE *f;
    double t0, t1;

    t0 = relogioProjeto();
    cod = validarSimulacao(p, ord, cpm, t->id, k, &achado);
    m->validar = relogioProjeto() - t0;
    if (cod != SIMULACAO_SUCESSO){ fprintf(stderr, "validar: %d\n", cod); exit(1); }

    t->duracao = anterior + k;
    t0 = relogioProjeto();
    cod = calcularCPM(p, ord, &rec);
    t1 = relogioProjeto();
    m->recalc = t1 - t0;
    t0 = relogioProjeto();
    int c2 = contarCaminhosCriticos(p, ord, &rec, &cont);
    m->contagem = relogioProjeto() - t0;
    t->duracao = anterior;
    if (cod != CPM_SUCESSO || c2 != CPM_SUCESSO){ fprintf(stderr, "recalculo: %d %d\n", cod, c2); exit(1); }

    t0 = relogioProjeto();
    int mudou = compararCaminhosCriticos(p, cpm, &rec);
    m->compCam = relogioProjeto() - t0;
    t0 = relogioProjeto();
    cod = compararTarefasCriticas(cpm, &rec, &cc);
    m->compTar = relogioProjeto() - t0;
    if (mudou < 0 || cod != SIMULACAO_SUCESSO){ fprintf(stderr, "comparacao\n"); exit(1); }
    liberarResultadoCPM(&rec);

    t0 = relogioProjeto();
    cod = simularAtraso(p, ord, cpm, t->id, k, &sim);
    m->simular = relogioProjeto() - t0;
    if (cod != SIMULACAO_SUCESSO || sim.caminhosMudaram != mudou || t->duracao != anterior ||
        sim.aumentoPrazo != maxLL(0, (long long) k - cpm->tempos[v->indice].folga)){
        fprintf(stderr, "simulacao incoerente\n"); exit(1);
    }
    m->aumento = sim.aumentoPrazo; m->mudou = sim.caminhosMudaram;
    m->antes = sim.caminhosAntes; m->depois = sim.caminhosDepois;

    f = fopen(ARQ_SAIDA, "wb");
    t0 = relogioProjeto();
    cod = mostrarSimulacao(p, ord, cpm, &sim, 0, f);
    m->apresR = relogioProjeto() - t0;
    fclose(f);
    if (cod != SIMULACAO_SUCESSO){ fprintf(stderr, "apresentacao resumo: %d\n", cod); exit(1); }

    m->apresentouC = 0; m->apresC = 0; m->bytesC = 0;
    if (permitirCompleta && !sim.caminhosAntes.overflow && !sim.caminhosDepois.overflow &&
        sim.caminhosAntes.quantidade + sim.caminhosDepois.quantidade <= LIMITE_APRESENTAR){
        f = fopen(ARQ_SAIDA, "wb");
        t0 = relogioProjeto();
        cod = mostrarSimulacao(p, ord, cpm, &sim, 1, f);
        m->apresC = relogioProjeto() - t0;
        m->bytesC = ftell(f);
        fclose(f);
        if (cod != SIMULACAO_SUCESSO){ fprintf(stderr, "apresentacao completa: %d\n", cod); exit(1); }
        m->apresentouC = 1;
    }
    liberarResultadoSimulacao(&sim);
    remove(ARQ_SAIDA);
}

void escreverContagem(const ContagemCaminhos *c){
    if (c->overflow) printf(" %20s", ">ULLONG_MAX");
    else             printf(" %20llu", c->quantidade);
}

/* medianas de REPETICOES medidas e impressao de uma linha */
void imprimirLinha(const char *rotulo, int V, int E, int k, long long folga, Medida *m){
    double v[8][REPETICOES];
    int r, i;
    for (r = 0; r < REPETICOES; r++){
        v[0][r] = m[r].validar; v[1][r] = m[r].recalc; v[2][r] = m[r].compCam; v[3][r] = m[r].compTar;
        v[4][r] = m[r].contagem; v[5][r] = m[r].simular; v[6][r] = m[r].apresR; v[7][r] = m[r].apresC;
    }
    double med[8];
    for (i = 0; i < 8; i++) med[i] = mediana(v[i]);
    printf("%-22s %7d %10d %6lld %5lld %3d ", rotulo, V, k, folga, m[0].aumento, m[0].mudou);
    escreverContagem(&m[0].antes); escreverContagem(&m[0].depois);
    printf(" %9.6f %9.6f %9.6f %9.6f %9.6f %9.6f %8.3f %9.6f",
           med[0], med[1], med[2], med[3], med[4], med[5], med[5] * 1e6 / (double) (V + E), med[6]);
    if (m[0].apresentouC) printf(" %9.6f %10ld\n", med[7], m[0].bytesC);
    else                  printf(" %9s %10s\n", "-", "-");
}

void cabecalho(void){
    printf("%-22s %7s %10s %6s %5s %3s %20s %20s %9s %9s %9s %9s %9s %9s %8s %9s %9s %10s\n",
           "cenario", "V", "atraso", "folga", "aum", "mud", "cam.antes", "cam.depois", "validar", "recalc",
           "compCam", "compTar", "contagem", "simular", "sim us/el", "apresR", "apresC", "bytesC");
}

/* cenario sobre um projeto ja preparado: REPETICOES medidas e uma linha */
void medirMontado(const char *rotulo, pDProjeto p, const char *id, int k, int completa){
    ResultadoOrdenacao ord; ResultadoCPM cpm;
    Medida m[REPETICOES];
    int r;
    preparar(p, &ord, &cpm);
    pVertice v = buscarVerticeTarefa(p, id);
    for (r = 0; r < REPETICOES; r++) medirCenario(p, &ord, &cpm, v, k, completa, &m[r]);
    imprimirLinha(rotulo, quantidadeTarefas(p), quantidadeDependencias(p), k, cpm.tempos[v->indice].folga, m);
    liberarResultadoCPM(&cpm); liberarResultadoOrdenacao(&ord);
}

int main(int argc, char *argv[]){

    int a, rep, c;
    if (argc < 2){
        fprintf(stderr, "Uso: %s <V1> [V2 ...]   (le build/projeto_<V>.txt)\n", argv[0]);
        return 2;
    }
    printf("Simulacao de atrasos (RF6): mediana de %d repeticoes, segundos; -O2; sem impressao\n"
           "no console nos trechos medidos. \"sim us/el\" = simular em microssegundos por (V + E).\n"
           "apresR/apresC: mostrarSimulacao resumo/completo escrevendo em arquivo (apresC inclui a\n"
           "enumeracao dos caminhos antes e depois, a tabela de tempos alterados e a escrita).\n\n", REPETICOES);

    /* ------------------------------------------------------------------ */
    printf("A) projetos gerados (E ~ 3V)\n\n");
    for (a = 1; a < argc; a++){
        char caminho[256];
        double tCar[REPETICOES], tKahn[REPETICOES], tCpm[REPETICOES];
        Medida m[4][REPETICOES];
        int ks[4], V = 0, E = 0;
        long long folgas[4];
        const char *rotulos[4] = {"critica +5", "atraso < folga", "atraso = folga", "atraso > folga"};
        snprintf(caminho, sizeof caminho, "build/projeto_%s.txt", argv[a]);
        for (rep = 0; rep < REPETICOES; rep++){
            ResultadoLeitura rl; ResultadoOrdenacao ord; ResultadoCPM cpm;
            pNoh nv;
            pVertice critica = NULL, folgada = NULL;
            double t0 = relogioProjeto();
            pDProjeto p = lerProjeto(caminho, &rl, NULL);
            double t1 = relogioProjeto();
            if (p == NULL){ fprintf(stderr, "%s: %s\n", caminho, rl.mensagem); return 1; }
            int cod = ordenacaoTopologica(p->grafo, &ord);
            double t2 = relogioProjeto();
            cod = cod == GRAFO_SUCESSO ? calcularCPM(p, &ord, &cpm) : cod;
            double t3 = relogioProjeto();
            if (cod != CPM_SUCESSO){ fprintf(stderr, "falha (%d)\n", cod); return 1; }
            tCar[rep] = t1 - t0; tKahn[rep] = t2 - t1; tCpm[rep] = t3 - t2;
            V = quantidadeTarefas(p); E = quantidadeDependencias(p);
            for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
                pVertice v = (pVertice) nv->info;
                long long f = cpm.tempos[v->indice].folga;
                if (critica == NULL && f == 0) critica = v;
                if (folgada == NULL && f >= 2) folgada = v;
            }
            if (critica == NULL || folgada == NULL){ fprintf(stderr, "cenarios indisponiveis\n"); return 1; }
            long long f = cpm.tempos[folgada->indice].folga;
            pVertice alvo[4] = {critica, folgada, folgada, folgada};
            ks[0] = 5; ks[1] = (int) f - 1; ks[2] = (int) f; ks[3] = (int) f + 1;
            for (c = 0; c < 4; c++){
                folgas[c] = cpm.tempos[alvo[c]->indice].folga;
                medirCenario(p, &ord, &cpm, alvo[c], ks[c], 1, &m[c][rep]);
            }
            liberarResultadoCPM(&cpm); liberarResultadoOrdenacao(&ord); destruirProjeto(p);
        }
        printf("V = %d, E = %d: carregar %.4f s, Kahn %.4f s, CPM original %.4f s\n",
               V, E, mediana(tCar), mediana(tKahn), mediana(tCpm));
        cabecalho();
        for (c = 0; c < 4; c++) imprimirLinha(rotulos[c], V, E, ks[c], folgas[c], m[c]);
        printf("\n");
    }

    /* ------------------------------------------------------------------ */
    printf("B) muitos caminhos criticos (escadas: k ramificacoes binarias, 2^k caminhos)\n\n");
    cabecalho();
    {
        pDProjeto p;
        char id[32];
        p = projetoEscada(14);
        medirMontado("escada 14, XA0 +1", p, "XA0", 1, 1);
        snprintf(id, sizeof id, "X%d", 14);
        medirMontado("escada 14, X14 +5", p, id, 5, 1);
        destruirProjeto(p);
        p = projetoEscada(20);
        medirMontado("escada 20, XA0 +1", p, "XA0", 1, 0);
        destruirProjeto(p);
        p = projetoEscada(64);
        medirMontado("escada 64, XA0 +1", p, "XA0", 1, 0);
        medirMontado("escada 64, X64 +5", p, "X64", 5, 0);
        destruirProjeto(p);
        p = projetoDuasEscadas(40);
        medirMontado("2 escadas 40, Q0 +2", p, "Q0", 2, 0);
        destruirProjeto(p);
        p = projetoDuasEscadas(64);
        medirMontado("2 escadas 64, Q0 +2", p, "Q0", 2, 0);
        destruirProjeto(p);
    }
    printf("\n");

    /* ------------------------------------------------------------------ */
    printf("C) cadeia de 100.000 tarefas (todas criticas; 1 caminho de 100.000 tarefas)\n\n");
    cabecalho();
    {
        pDProjeto p = projetoCadeia(100000, 3);
        medirMontado("cadeia, T0 +7", p, "T0", 7, 1);
        medirMontado("cadeia, T99999 +7", p, "T99999", 7, 1);
        destruirProjeto(p);
        p = projetoCadeia(100000, INT_MAX - 10);
        medirMontado("cadeia INT_MAX-10, +10", p, "T500", 10, 1);
        destruirProjeto(p);
    }
    return 0;
}
