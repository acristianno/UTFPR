/* Medicao do calculo do CPM - Fase 5, RF3 (parte 1). NAO substitui o
   benchmark final da Fase 9.

   Uso: desempenhoCPM <V1> [V2 ...]
        le build/projeto_<V>.txt, criado por GeradorProjeto (semente fixa,
        3 dependencias por tarefa: E ~ 3V). Ver "mingw32-make desempenho-cpm".

   Para cada V, cada coluna e a MEDIANA de REPETICOES execucoes, em segundos
   (nenhuma impressao de tarefas dentro dos trechos medidos):
   - carregar : lerProjeto (arquivo + grafo);
   - kahn     : ordenacaoTopologica;
   - cpm      : calcularCPM completo (validacao + alocacao + ida + volta + folgas);
   - liberar  : liberarResultadoCPM;
   e, numa segunda execucao das etapas chamadas uma a uma sobre a mesma
   ordenacao (o vetor de tempos e alocado aqui, fora das medicoes):
   - validar  : validarOrdenacaoCPM;
   - ida      : calcularIdaCPM;
   - volta    : calcularVoltaCPM;
   - folgas   : calcularFolgasCPM.
   O resultado das etapas e comparado com o do calcularCPM (devem ser iguais).

   Fase 9C (ajuste so de saida, medicoes inalteradas):
   desempenhoCPM --bruto <arquivo.csv> <V1> [V2 ...]
   grava tambem cada repeticao (milissegundos): vertices,arestas,repeticao,
   kahn_ms,cpm_ms,total_ms, com total_ms = kahn_ms + cpm_ms DA MESMA repeticao. */
#include "../CPM/CPM.h"

#define REPETICOES 5

int comparaDouble(const void *a, const void *b){
    double x = *(const double *) a, y = *(const double *) b;
    return (x > y) - (x < y);
}
double mediana(double *v){
    qsort(v, REPETICOES, sizeof(double), comparaDouble);
    return v[REPETICOES / 2];
}

int main(int argc, char *argv[]){

    FILE *bruto = NULL;
    const char *programa = argv[0], *arquivoBruto = NULL;
    if (argc >= 3 && strcmp(argv[1], "--bruto") == 0){
        arquivoBruto = argv[2];
        argv += 2; argc -= 2;
    }
    if (argc < 2){
        fprintf(stderr, "Uso: %s [--bruto <arquivo.csv>] <V1> [V2 ...]   (le build/projeto_<V>.txt)\n", programa);
        return 2;
    }
    if (arquivoBruto != NULL){
        bruto = fopen(arquivoBruto, "w");
        if (bruto == NULL){ fprintf(stderr, "nao foi possivel criar '%s'\n", arquivoBruto); return 1; }
        fprintf(bruto, "vertices,arestas,repeticao,kahn_ms,cpm_ms,total_ms\n");
    }

    printf("CPM: ES, EF, LS, LF e folgas (mediana de %d repeticoes, segundos; -O2)\n\n", REPETICOES);
    printf("A) etapas do programa\n");
    printf("%8s %8s %9s %9s %9s %10s %12s %9s %9s\n", "V", "E", "carregar", "kahn", "cpm",
           "liberar", "cpm us/(V+E)", "total", "criticas");

    int a;
    double medValidar[64], medIda[64], medVolta[64], medFolgas[64];
    int    vs[64], es[64];
    if (argc - 1 > 64){ fprintf(stderr, "no maximo 64 tamanhos\n"); return 2; }

    for (a = 1; a < argc; a++){
        char caminho[256];
        snprintf(caminho, sizeof caminho, "build/projeto_%s.txt", argv[a]);
        double tCarga[REPETICOES], tKahn[REPETICOES], tCPM[REPETICOES], tLib[REPETICOES];
        double tVal[REPETICOES], tIda[REPETICOES], tVolta[REPETICOES], tFolga[REPETICOES];
        int v = 0, e = 0, rep, criticas = 0;
        long long total = 0;

        for (rep = 0; rep < REPETICOES; rep++){
            ResultadoLeitura rl;
            ResultadoOrdenacao ord;
            ResultadoCPM cpm, etapas;

            double t0 = relogioProjeto();
            pDProjeto p = lerProjeto(caminho, &rl, NULL);
            double t1 = relogioProjeto();
            if (p == NULL){ fprintf(stderr, "%s: %s\n", caminho, rl.mensagem); return 1; }
            v = quantidadeTarefas(p);
            e = quantidadeDependencias(p);

            double t2 = relogioProjeto();
            int cod = ordenacaoTopologica(p->grafo, &ord);
            double t3 = relogioProjeto();
            if (cod != GRAFO_SUCESSO){ fprintf(stderr, "esperado DAG (%d)\n", cod); return 1; }

            double t4 = relogioProjeto();
            cod = calcularCPM(p, &ord, &cpm);
            double t5 = relogioProjeto();
            if (cod != CPM_SUCESSO){ fprintf(stderr, "calcularCPM falhou (%d)\n", cod); return 1; }
            total = cpm.duracaoTotal;
            criticas = contarTarefasCriticas(&cpm);

            /* etapas uma a uma */
            double t6 = relogioProjeto();
            cod = validarOrdenacaoCPM(p, &ord);
            double t7 = relogioProjeto();
            if (cod != CPM_SUCESSO){ fprintf(stderr, "validacao falhou (%d)\n", cod); return 1; }
            etapas.tempos = malloc(sizeof(TemposTarefa) * (size_t) (v > 0 ? v : 1));
            if (etapas.tempos == NULL){ fprintf(stderr, "sem memoria\n"); return 3; }
            etapas.quantidadeTarefas = v;
            etapas.duracaoTotal = 0;
            double t8 = relogioProjeto();
            cod = calcularIdaCPM(&ord, &etapas);
            double t9 = relogioProjeto();
            calcularVoltaCPM(&ord, &etapas);
            double t10 = relogioProjeto();
            calcularFolgasCPM(&etapas);
            double t11 = relogioProjeto();
            if (cod != CPM_SUCESSO || etapas.duracaoTotal != cpm.duracaoTotal ||
                memcmp(etapas.tempos, cpm.tempos, sizeof(TemposTarefa) * (size_t) v) != 0){
                fprintf(stderr, "etapas divergem do calcularCPM\n"); return 1;
            }
            liberarResultadoCPM(&etapas);

            double t12 = relogioProjeto();
            liberarResultadoCPM(&cpm);
            double t13 = relogioProjeto();

            tCarga[rep] = t1 - t0;   tKahn[rep]  = t3 - t2;   tCPM[rep]   = t5 - t4;
            tVal[rep]   = t7 - t6;   tIda[rep]   = t9 - t8;   tVolta[rep] = t10 - t9;
            tFolga[rep] = t11 - t10; tLib[rep]   = t13 - t12;
            if (bruto != NULL)
                fprintf(bruto, "%d,%d,%d,%.4f,%.4f,%.4f\n", v, e, rep + 1, tKahn[rep] * 1e3,
                        tCPM[rep] * 1e3, (tKahn[rep] + tCPM[rep]) * 1e3);

            liberarResultadoOrdenacao(&ord);
            destruirProjeto(p);
        }
        double mc = mediana(tCPM);
        printf("%8d %8d %9.4f %9.4f %9.4f %10.6f %12.4f %9lld %9d\n", v, e, mediana(tCarga),
               mediana(tKahn), mc, mediana(tLib), mc * 1e6 / (double) (v + e), total, criticas);
        vs[a - 1] = v; es[a - 1] = e;
        medValidar[a - 1] = mediana(tVal);  medIda[a - 1]    = mediana(tIda);
        medVolta[a - 1]   = mediana(tVolta); medFolgas[a - 1] = mediana(tFolga);
    }

    printf("\nB) etapas do CPM chamadas separadamente\n");
    printf("%8s %8s %9s %9s %9s %9s %11s %11s\n", "V", "E", "validar", "ida", "volta", "folgas",
           "ida us/(V+E)", "volta us/(V+E)");
    for (a = 0; a < argc - 1; a++){
        double n = (double) (vs[a] + es[a]);
        printf("%8d %8d %9.4f %9.4f %9.4f %9.6f %11.4f %11.4f\n", vs[a], es[a], medValidar[a],
               medIda[a], medVolta[a], medFolgas[a], medIda[a] * 1e6 / n, medVolta[a] * 1e6 / n);
    }
    if (bruto != NULL && fclose(bruto) != 0){ fprintf(stderr, "erro ao gravar o CSV\n"); return 1; }
    return 0;
}
