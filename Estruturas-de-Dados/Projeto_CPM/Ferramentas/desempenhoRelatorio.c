/* Medicao do relatorio da Fase 7 (RF4 ordenacao por ES com Heap Binario,
   RF5 Gantt em texto e HTML/SVG). NAO substitui o benchmark final da Fase 9.

   Uso: desempenhoRelatorio <V1> [V2 ...]
        le build/projeto_<V>.txt, criado por GeradorProjeto (semente fixa,
        3 dependencias por tarefa: E ~ 3V). Ver "mingw32-make desempenho-relatorio".

   Cada tempo e a MEDIANA de REPETICOES execucoes, em segundos, -O2.
   Etapas medidas SEPARADAMENTE (D80):
   - carregar, Kahn, CPM, contagem dos caminhos (contexto; Fases 3 a 6);
   - ordenacao por ES decomposta como em ordenarTarefasES:
       preparar  = alocacoes + prepararItensRelatorio + vetor de ponteiros (O(V))
       construir = construirHeap (O(V))
       extrair   = V x extrairMinimo (O(V log V))
     e a operacao completa ordenarTarefasES (inclui as liberacoes);
   - relatorio em texto (tabela + caminhos), Gantt em texto e HTML, cada um
     ESCRITO num arquivo em build/ (escrita incluida no tempo; o HTML inclui
     temporario, fclose e rename). Tamanhos dos arquivos em bytes.
   As comparacoes do Heap sao contadas numa execucao A PARTE (nao medida):
   referencia teorica <= 2V na construcao e <= 2 V log2 V nas extracoes.

   Tempo total x tempo por elemento: as colunas "us/V" dividem o total por V
   (ordenacao, Gantt) e "us/(V+E)" por V+E. */
#include <math.h>
#include "../Relatorio/Relatorio.h"

#define REPETICOES 5

int comparaDouble(const void *a, const void *b){       /* so para a mediana */
    double x = *(const double *) a, y = *(const double *) b;
    return (x > y) - (x < y);
}
double mediana(double *v){
    qsort(v, REPETICOES, sizeof(double), comparaDouble);
    return v[REPETICOES / 2];
}
long tamanhoArquivo(const char *caminho){
    FILE *f = fopen(caminho, "rb");
    long n;
    if (f == NULL) return -1;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fclose(f);
    return n;
}

/* contagem de comparacoes (execucao nao medida) */
unsigned long long comparacoes = 0;
int compararContando(void *a, void *b){
    comparacoes++;
    return compararItensRelatorio(a, b);
}

typedef struct {
    double carregar, kahn, cpm, contagem;
    double preparar, construir, extrair, ordenarTotal;
    double texto, gantt, html;
    long   bytesTexto, bytesGantt, bytesHtml;
    unsigned long long cmpConstruir, cmpExtrair, caminhos;
    int    overflow;
    int    V, E;
} Medidas;

/* etapas da ordenacao, decompostas; devolve 1 se a ordem bate com ordenarTarefasES */
int ordenarDecomposto(pDProjeto p, const ResultadoOrdenacao *ord, const ResultadoCPM *cpm,
                      FuncaoComparacao fc, double *tPrep, double *tConst, double *tExtr,
                      const OrdemRelatorio *referencia){
    int V = quantidadeTarefas(p), i, ok = 1, tam = V > 0 ? V : 1;
    double t0 = relogioProjeto();
    pItemOrdenacaoRelatorio itens = malloc(sizeof(ItemOrdenacaoRelatorio) * (size_t) tam);
    void **ponteiros = malloc(sizeof(void *) * (size_t) tam);
    pVertice *vertices = malloc(sizeof(pVertice) * (size_t) tam);
    pDHeap heap = criarHeap(fc);
    if (itens == NULL || ponteiros == NULL || vertices == NULL || heap == NULL){ fprintf(stderr, "memoria\n"); exit(3); }
    if (prepararItensRelatorio(ord, cpm, itens) != RELATORIO_SUCESSO){ fprintf(stderr, "preparar\n"); exit(5); }
    for (i = 0; i < V; i++) ponteiros[i] = &itens[i];
    double t1 = relogioProjeto();
    construirHeap(heap, ponteiros, V);
    double t2 = relogioProjeto();
    for (i = 0; i < V; i++)
        vertices[i] = ((pItemOrdenacaoRelatorio) extrairMinimo(heap))->vertice;
    double t3 = relogioProjeto();
    if (tPrep) *tPrep = t1 - t0;
    if (tConst) *tConst = t2 - t1;
    if (tExtr) *tExtr = t3 - t2;
    if (referencia != NULL)
        for (i = 0; i < V && ok; i++) ok = vertices[i] == referencia->vertices[i];
    destruirHeap(heap); free(ponteiros); free(itens); free(vertices);
    return ok;
}

void medir(pDProjeto (*obter)(const char *), const char *nome, Medidas *m){
    double v[11][REPETICOES];
    int rep, k;
    for (rep = 0; rep < REPETICOES; rep++){
        ResultadoOrdenacao ord; ResultadoCPM cpm; ContagemCaminhos cont, listados;
        OrdemRelatorio ordem;
        FILE *f;
        double t0 = relogioProjeto();
        pDProjeto p = obter(nome);
        double t1 = relogioProjeto();
        if (p == NULL){ fprintf(stderr, "%s: falha ao carregar\n", nome); exit(1); }
        m->V = quantidadeTarefas(p); m->E = quantidadeDependencias(p);
        if (ordenacaoTopologica(p->grafo, &ord) != GRAFO_SUCESSO){ fprintf(stderr, "Kahn\n"); exit(1); }
        double t2 = relogioProjeto();
        if (calcularCPM(p, &ord, &cpm) != CPM_SUCESSO){ fprintf(stderr, "CPM\n"); exit(1); }
        double t3 = relogioProjeto();
        if (contarCaminhosCriticos(p, &ord, &cpm, &cont) != CPM_SUCESSO){ fprintf(stderr, "contagem\n"); exit(1); }
        double t4 = relogioProjeto();
        if (ordenarTarefasES(p, &ord, &cpm, &ordem) != RELATORIO_SUCESSO){ fprintf(stderr, "ordenar\n"); exit(1); }
        double t5 = relogioProjeto();
        if (!ordenarDecomposto(p, &ord, &cpm, compararItensRelatorio, &v[4][rep], &v[5][rep], &v[6][rep], &ordem)){
            fprintf(stderr, "ordem decomposta divergiu\n"); exit(1);
        }
        double t6 = relogioProjeto();
        f = fopen("build/desemp_relatorio.txt", "wb");
        if (f == NULL || mostrarRelatorio(p, &ord, &cpm, &ordem, &cont, f, &listados) != RELATORIO_SUCESSO){ fprintf(stderr, "texto\n"); exit(6); }
        if (fclose(f) != 0) exit(6);
        double t7 = relogioProjeto();
        f = fopen("build/desemp_gantt.txt", "wb");
        if (f == NULL || mostrarGanttTexto(p, &cpm, &ordem, f) != RELATORIO_SUCESSO){ fprintf(stderr, "gantt\n"); exit(6); }
        if (fclose(f) != 0) exit(6);
        double t8 = relogioProjeto();
        if (gravarRelatorioHTML("build/desemp_relatorio.html", NULL, p, &ord, &cpm, &ordem, &cont, &listados) != RELATORIO_SUCESSO){
            fprintf(stderr, "html\n"); exit(6);
        }
        double t9 = relogioProjeto();
        v[0][rep] = t1 - t0; v[1][rep] = t2 - t1; v[2][rep] = t3 - t2; v[3][rep] = t4 - t3;
        v[7][rep] = t5 - t4; v[8][rep] = t7 - t6; v[9][rep] = t8 - t7; v[10][rep] = t9 - t8;
        if (rep == 0){
            comparacoes = 0;
            /* contagem separada: construir e extrair */
            int V = m->V, i, tam = V > 0 ? V : 1;
            pItemOrdenacaoRelatorio itens = malloc(sizeof(ItemOrdenacaoRelatorio) * (size_t) tam);
            void **pont = malloc(sizeof(void *) * (size_t) tam);
            pDHeap h = criarHeap(compararContando);
            prepararItensRelatorio(&ord, &cpm, itens);
            for (i = 0; i < V; i++) pont[i] = &itens[i];
            construirHeap(h, pont, V);
            m->cmpConstruir = comparacoes;
            for (i = 0; i < V; i++) extrairMinimo(h);
            m->cmpExtrair = comparacoes - m->cmpConstruir;
            destruirHeap(h); free(pont); free(itens);
            m->caminhos = cont.quantidade; m->overflow = cont.overflow;
            m->bytesTexto = tamanhoArquivo("build/desemp_relatorio.txt");
            m->bytesGantt = tamanhoArquivo("build/desemp_gantt.txt");
            m->bytesHtml  = tamanhoArquivo("build/desemp_relatorio.html");
        }
        liberarOrdemRelatorio(&ordem);
        liberarResultadoCPM(&cpm);
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);
    }
    remove("build/desemp_relatorio.txt");
    remove("build/desemp_gantt.txt");
    remove("build/desemp_relatorio.html");
    double *dst[11] = {&m->carregar, &m->kahn, &m->cpm, &m->contagem, &m->preparar, &m->construir,
                       &m->extrair, &m->ordenarTotal, &m->texto, &m->gantt, &m->html};
    for (k = 0; k < 11; k++) *dst[k] = mediana(v[k]);
}

/* fontes de projeto */
pDProjeto lerGerado(const char *caminho){
    ResultadoLeitura rl;
    pDProjeto p = lerProjeto(caminho, &rl, NULL);
    if (p == NULL) fprintf(stderr, "%s: %s\n", caminho, rl.mensagem);
    return p;
}
pDProjeto cadeia(const char *duracaoTexto){
    int n = 100000, i, d = (int) strtol(duracaoTexto, NULL, 10);
    char id[32], ant[32];
    pDProjeto p = criarProjeto();
    for (i = 0; i < n; i++){
        snprintf(id, sizeof id, "T%d", i);
        if (incluirTarefa(p, id, "cadeia", d > 0 ? d : (int) ((unsigned) i * 7u % 11u)) != PROJETO_SUCESSO) exit(3);
        if (i > 0){
            snprintf(ant, sizeof ant, "T%d", i - 1);
            if (incluirDependencia(p, ant, id) != PROJETO_SUCESSO) exit(3);
        }
    }
    return p;
}

void imprimir(const char *rotulo, const Medidas *m){
    double V = m->V > 0 ? m->V : 1, VE = (double) m->V + m->E;
    double log2V = m->V > 1 ? log2(V) : 1;
    printf("%-18s %7d %7d | %8.4f %8.4f %8.4f %8.4f | %8.5f %8.5f %8.5f %8.5f %6.3f | %8.4f %8.4f %8.4f\n",
           rotulo, m->V, m->E, m->carregar, m->kahn, m->cpm, m->contagem,
           m->preparar, m->construir, m->extrair, m->ordenarTotal, m->ordenarTotal * 1e6 / V,
           m->texto, m->gantt, m->html);
    printf("%-18s comparacoes: construir %.2f V (<= 2V), extrair %.2f V log2 V (<= 2); "
           "us/(V+E): kahn %.3f cpm %.3f\n", "", (double) m->cmpConstruir / V,
           (double) m->cmpExtrair / (V * log2V), m->kahn * 1e6 / VE, m->cpm * 1e6 / VE);
    printf("%-18s arquivos: texto %ld B, Gantt %ld B, HTML %ld B; caminhos criticos %s%llu; "
           "us/V: texto %.3f Gantt %.3f HTML %.3f\n\n", "", m->bytesTexto, m->bytesGantt, m->bytesHtml,
           m->overflow ? "> " : "", m->caminhos, m->texto * 1e6 / V, m->gantt * 1e6 / V, m->html * 1e6 / V);
}

int main(int argc, char *argv[]){
    int a;
    Medidas m;
    if (argc < 2){
        fprintf(stderr, "Uso: %s <V1> [V2 ...]   (le build/projeto_<V>.txt)\n", argv[0]);
        return 2;
    }
    printf("Relatorio (Fase 7): ordenacao por ES com Heap Binario, relatorio, Gantt texto e HTML/SVG\n"
           "mediana de %d repeticoes, segundos; -O2; saidas escritas em arquivos de build/ (escrita incluida)\n\n",
           REPETICOES);
    printf("%-18s %7s %7s | %8s %8s %8s %8s | %8s %8s %8s %8s %6s | %8s %8s %8s\n", "entrada", "V", "E",
           "carregar", "kahn", "cpm", "contagem", "preparar", "construir", "extrair", "ordenar", "us/V",
           "texto", "gantt", "html");
    for (a = 1; a < argc; a++){
        char caminho[256], rotulo[64];
        snprintf(caminho, sizeof caminho, "build/projeto_%s.txt", argv[a]);
        snprintf(rotulo, sizeof rotulo, "projeto_%s", argv[a]);
        medir(lerGerado, caminho, &m);
        imprimir(rotulo, &m);
    }
    medir(cadeia, "0", &m);
    imprimir("cadeia 100k", &m);
    medir(cadeia, "2147483647", &m);
    imprimir("cadeia 100k INTMAX", &m);
    printf("ordenar = ordenarTarefasES completo (preparar + construir + extrair + liberacoes);\n"
           "preparar/construir/extrair: as mesmas etapas reproduzidas separadamente.\n"
           "texto inclui a enumeracao (escrita) de todos os caminhos criticos.\n");
    return 0;
}
