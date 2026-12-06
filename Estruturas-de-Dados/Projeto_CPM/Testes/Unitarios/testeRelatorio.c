/* Testes do modulo Relatorio - Fase 7 (RF4 relatorio definitivo, RF5 Gantt
   em texto e HTML/SVG) e integracao com o ProjetoApp.

   Referencias INDEPENDENTES do codigo testado:
   - valores calculados a mao (exemplo do enunciado e projeto realista de
     18 tarefas: ES, EF, LS, LF, folga, ordem, caminho critico);
   - ordenacao: qsort sobre os pares (ES, posicao topologica) - qsort so
     aqui, nos testes;
   - geometria do SVG: x = 180 + t*1000/T calculado com multiplicacao direta
     (valores pequenos) e, para valores grandes, aritmetica de 128 bits
     feita no teste com partes de 32 bits;
   - texto e HTML conferidos no conteudo (dados, cores, coordenadas,
     marcadores, caminhos), nao so pela existencia do arquivo.

   Executar a partir de Projeto_CPM/ (usa Testes/... e build/...). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#ifdef _WIN32
/* Fase 9B (S1), so deste teste: observador do fclose. Desarmado, nao muda
   nada; armado com um caminho, depois do fclose abre esse arquivo sem
   FILE_SHARE_DELETE (como outro processo - antivirus, indexador - que examina
   o temporario recem-escrito), fazendo a substituicao do destino falhar. */
#include <windows.h>
const char *travarAposFechar = NULL;
HANDLE      travaS1 = INVALID_HANDLE_VALUE;
int fcloseObservado(FILE *f){
    int r = fclose(f);
    if (travarAposFechar != NULL){
        travaS1 = CreateFileA(travarAposFechar, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        travarAposFechar = NULL;
    }
    return r;
}
#define fclose fcloseObservado
#endif
#include "../../Relatorio/Relatorio.h"  /* traz CPM, Projeto, grafo e Heap */

/* ================================================================== */
/* montagem e preparacao                                               */
/* ================================================================== */
/* tarefas "A:3,B:2"; dependencias "A>C,A>D" (C depende de A) */
pDProjeto montarProjeto(const char *tarefas, const char *dependencias){
    char tmp[8192], desc[64];
    char *p;
    pDProjeto projeto = criarProjeto();
    if (projeto == NULL) return NULL;
    if (tarefas != NULL && tarefas[0] != '\0'){
        strcpy(tmp, tarefas);
        for (p = strtok(tmp, ","); p != NULL; p = strtok(NULL, ",")){
            char *dois = strchr(p, ':');
            *dois = '\0';
            snprintf(desc, sizeof desc, "tarefa %s", p);
            if (incluirTarefa(projeto, p, desc, (int) strtol(dois + 1, NULL, 10)) != PROJETO_SUCESSO){
                destruirProjeto(projeto);
                return NULL;
            }
        }
    }
    if (dependencias != NULL && dependencias[0] != '\0'){
        strcpy(tmp, dependencias);
        for (p = strtok(tmp, ","); p != NULL; p = strtok(NULL, ",")){
            char *seta = strchr(p, '>');
            *seta = '\0';
            if (incluirDependencia(projeto, p, seta + 1) != PROJETO_SUCESSO){
                destruirProjeto(projeto);
                return NULL;
            }
        }
    }
    return projeto;
}

typedef struct {
    ResultadoOrdenacao ord;
    ResultadoCPM       cpm;
    ContagemCaminhos   contagem;
    OrdemRelatorio     ordem;
} Dados;

/* Kahn + CPM + contagem + ordenacao por ES; 1 se tudo deu certo */
int preparar(pDProjeto p, Dados *d){
    iniciarOrdemRelatorio(&d->ordem);
    if (ordenacaoTopologica(p->grafo, &d->ord) != GRAFO_SUCESSO) return 0;
    if (calcularCPM(p, &d->ord, &d->cpm) != CPM_SUCESSO) return 0;
    if (contarCaminhosCriticos(p, &d->ord, &d->cpm, &d->contagem) != CPM_SUCESSO) return 0;
    return ordenarTarefasES(p, &d->ord, &d->cpm, &d->ordem) == RELATORIO_SUCESSO;
}
void liberarDados(Dados *d){
    liberarOrdemRelatorio(&d->ordem);
    liberarResultadoCPM(&d->cpm);
    liberarResultadoOrdenacao(&d->ord);
}

const char *idV(pVertice v){ return ((pTarefa) v->id)->id; }

/* ids da ordem do relatorio separados por espaco (buffer do chamador) */
void idsOrdem(const OrdemRelatorio *o, char *buf, size_t tam){
    int i;
    buf[0] = '\0';
    for (i = 0; i < o->quantidade; i++){
        if (i > 0) strncat(buf, " ", tam - strlen(buf) - 1);
        strncat(buf, idV(o->vertices[i]), tam - strlen(buf) - 1);
    }
}

/* ================================================================== */
/* arquivos                                                            */
/* ================================================================== */
/* le um arquivo inteiro (sem '\r'); devolve bloco alocado (free) ou NULL */
char *lerArquivo(const char *caminho, long *tamanho){
    FILE *f = fopen(caminho, "rb");
    long n, i, j = 0;
    char *buf;
    if (f == NULL) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t) n + 1);
    if (buf == NULL){ fclose(f); return NULL; }
    n = (long) fread(buf, 1, (size_t) n, f);
    fclose(f);
    for (i = 0; i < n; i++)
        if (buf[i] != '\r') buf[j++] = buf[i];
    buf[j] = '\0';
    if (tamanho != NULL) *tamanho = j;
    return buf;
}
int existeArquivo(const char *caminho){
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) return 0;
    fclose(f);
    return 1;
}
int arquivoContem(const char *caminho, const char *trecho){
    char *t = lerArquivo(caminho, NULL);
    int r = t != NULL && strstr(t, trecho) != NULL;
    free(t);
    return r;
}
int arquivoIgual(const char *caminho, const char *esperado){
    char *t = lerArquivo(caminho, NULL);
    int r = t != NULL && strcmp(t, esperado) == 0;
    if (t != NULL && !r){
        /* mostra a primeira diferenca (diagnostico) */
        size_t i = 0;
        while (t[i] != '\0' && t[i] == esperado[i]) i++;
        printf("      diferenca na posicao %lu: obtido \"%.40s\" esperado \"%.40s\"\n",
               (unsigned long) i, t + i, esperado + i);
    }
    free(t);
    return r;
}
long contarOcorrencias(const char *texto, const char *trecho){
    long n = 0;
    const char *p = texto;
    size_t k = strlen(trecho);
    while ((p = strstr(p, trecho)) != NULL){ n++; p += k; }
    return n;
}
void gravarTexto(const char *caminho, const char *texto){
    FILE *f = fopen(caminho, "wb");
    if (f != NULL){ fputs(texto, f); fclose(f); }
}

/* executa uma funcao de saida num arquivo e devolve o codigo */
#define SAIDA_TESTE "build/teste_relatorio_saida.txt"

int executarApp(const char *argumentos, const char *saida){
    char cmd[1024];
#ifdef _WIN32
    snprintf(cmd, sizeof cmd, "build\\ProjetoApp.exe %s > %s 2>&1", argumentos, saida);
    return system(cmd);
#else
    snprintf(cmd, sizeof cmd, "./build/ProjetoApp %s > %s 2>&1", argumentos, saida);
    int s = system(cmd);
    return (s >> 8) & 0xFF;
#endif
}
int executarAppSaidaSomenteLeitura(const char *argumentos, const char *erros){
    char cmd[1024];
    gravarTexto("build/saida_somente_leitura7.txt", "x\n");
#ifdef _WIN32
    snprintf(cmd, sizeof cmd, "build\\ProjetoApp.exe %s 1<build\\saida_somente_leitura7.txt 2>%s", argumentos, erros);
    return system(cmd);
#else
    snprintf(cmd, sizeof cmd, "./build/ProjetoApp %s 1<build/saida_somente_leitura7.txt 2>%s", argumentos, erros);
    int s = system(cmd);
    return (s >> 8) & 0xFF;
#endif
}

/* ================================================================== */
/* referencias independentes                                           */
/* ================================================================== */
/* ordenacao de referencia: qsort sobre (ES, posicao topologica) */
typedef struct { long long es; int pos; pVertice v; } ParRef;
int comparaParRef(const void *a, const void *b){
    const ParRef *x = (const ParRef *) a, *y = (const ParRef *) b;
    if (x->es != y->es) return x->es < y->es ? -1 : 1;
    return (x->pos > y->pos) - (x->pos < y->pos);
}
/* 1 se a ordem do relatorio e igual a referencia e cumpre as propriedades */
int ordemConfere(pDProjeto p, Dados *d){
    int V = quantidadeTarefas(p), i, ok = 1;
    ParRef *ref = malloc(sizeof(ParRef) * (size_t) (V > 0 ? V : 1));
    int *posicao = malloc(sizeof(int) * (size_t) (V > 0 ? V : 1));
    if (ref == NULL || posicao == NULL){ free(ref); free(posicao); return 0; }
    for (i = 0; i < V; i++){
        pVertice v = d->ord.ordem[i];
        ref[i].es = d->cpm.tempos[v->indice].ES;
        ref[i].pos = i;
        ref[i].v = v;
        posicao[v->indice] = i;
    }
    qsort(ref, (size_t) V, sizeof(ParRef), comparaParRef);
    if (d->ordem.quantidade != V) ok = 0;
    for (i = 0; i < V && ok; i++){
        if (d->ordem.vertices[i] != ref[i].v) ok = 0;
        if (i > 0){
            long long a = d->cpm.tempos[d->ordem.vertices[i - 1]->indice].ES;
            long long b = d->cpm.tempos[d->ordem.vertices[i]->indice].ES;
            if (a > b) ok = 0;
            if (a == b && posicao[d->ordem.vertices[i - 1]->indice] > posicao[d->ordem.vertices[i]->indice]) ok = 0;
        }
    }
    free(ref); free(posicao);
    return ok;
}

/* assinatura do grafo (indices, graus, ponteiros e ordem das listas) */
unsigned long long assinaturaGrafo(pDProjeto p){
    unsigned long long h = 1469598103934665603ULL;
    pNoh nv, na;
    for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        pTarefa t = (pTarefa) v->id;
        h = (h ^ (unsigned long long) (size_t) v) * 1099511628211ULL;
        h = (h ^ (unsigned long long) (v->indice * 31 + v->grau * 7 + v->grauEntrada)) * 1099511628211ULL;
        h = (h ^ (unsigned long long) t->duracao ^ ((unsigned long long) t->duracaoOriginal << 32)) * 1099511628211ULL;
        for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox)
            h = (h ^ (unsigned long long) (size_t) na->info) * 1099511628211ULL;
        for (na = v->listaPredecessores->primeiro; na != NULL; na = na->prox)
            h = (h ^ (unsigned long long) (size_t) na->info) * 1099511628211ULL;
    }
    return h;
}

/* 128 bits com partes de 32 bits: a*b (a, b < 2^63) */
typedef struct { unsigned long long alto, baixo; } U128;
U128 mul128(unsigned long long a, unsigned long long b){
    unsigned long long a0 = a & 0xFFFFFFFFULL, a1 = a >> 32, b0 = b & 0xFFFFFFFFULL, b1 = b >> 32;
    unsigned long long p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
    unsigned long long meio = (p00 >> 32) + (p01 & 0xFFFFFFFFULL) + (p10 & 0xFFFFFFFFULL);
    U128 r;
    r.baixo = (p00 & 0xFFFFFFFFULL) | (meio << 32);
    r.alto  = p11 + (p01 >> 32) + (p10 >> 32) + (meio >> 32);
    return r;
}
int menorIgual128(U128 x, U128 y){ return x.alto < y.alto || (x.alto == y.alto && x.baixo <= y.baixo); }
/* confere q == floor(t*W/T):  q*T <= t*W < (q+1)*T  */
int pisoConfere(long long t, long long T, long long W, long long q){
    U128 tw = mul128((unsigned long long) t, (unsigned long long) W);
    U128 qt = mul128((unsigned long long) q, (unsigned long long) T);
    U128 q1 = mul128((unsigned long long) q + 1, (unsigned long long) T);
    return menorIgual128(qt, tw) && !menorIgual128(q1, tw);
}

/* ================================================================== */
/* dados do exemplo e do projeto realista (calculados A MAO)           */
/* ================================================================== */
typedef struct { const char *id; long long es, ef, ls, lf, folga; int dur; const char *desc; } Esperado;

const Esperado RASTREAMENTO[18] = {   /* ordem de DECLARACAO */
    {"A",  0,  3,  0,  3, 0, 3, "Levantamento de requisitos"},
    {"B",  3,  5,  3,  5, 0, 2, "Definicao da arquitetura"},
    {"C",  3,  5,  9, 11, 6, 2, "Escolha do rastreador"},
    {"D",  3,  7,  8, 12, 5, 4, "Prototipacao da interface"},
    {"E",  5,  8,  5,  8, 0, 3, "Modelagem do banco de dados"},
    {"F",  5,  7,  6,  8, 1, 2, "Configuracao da infraestrutura"},
    {"G",  5,  8, 11, 14, 6, 3, "Estudo do protocolo GT06"},
    {"H",  8, 14,  8, 14, 0, 6, "Desenvolvimento do backend"},
    {"I",  8, 13, 14, 19, 6, 5, "Implementacao do servidor TCP"},
    {"J",  7, 13, 12, 18, 5, 6, "Desenvolvimento do aplicativo"},
    {"K", 13, 16, 19, 22, 6, 3, "Integracao do rastreador"},
    {"L", 14, 18, 14, 18, 0, 4, "Implementacao da API"},
    {"M", 18, 22, 18, 22, 0, 4, "Integracao do aplicativo"},
    {"N", 22, 25, 22, 25, 0, 3, "Monitoramento em tempo real"},
    {"O", 18, 21, 22, 25, 4, 3, "Implementacao do bloqueio"},
    {"P", 25, 29, 25, 29, 0, 4, "Testes de integracao"},
    {"Q", 29, 32, 29, 32, 0, 3, "Correcao de defeitos"},
    {"R", 32, 34, 32, 34, 0, 2, "Implantacao final"},
};
/* ES crescente; empates pela ordem topologica (Kahn FIFO: A B C D E F G J H I L K M O N P Q R) */
#define ORDEM_RASTREAMENTO "A B C D E F G J H I K L M O N P Q R"
#define TOPOLOGICA_RASTREAMENTO "A B C D E F G J H I L K M O N P Q R"

const Esperado *esperadoPorId(const char *id){
    int i;
    for (i = 0; i < 18; i++) if (strcmp(RASTREAMENTO[i].id, id) == 0) return &RASTREAMENTO[i];
    return NULL;
}

#define TABELA_EXEMPLO \
    "Tarefa   ES   EF   LS   LF   Folga   Critica   Duracao   Descricao\n" \
    "A         0    3    0    3       0       Sim         3   Levantamento de requisitos\n" \
    "B         0    2    3    5       3       Nao         2   Compra de equipamentos\n" \
    "C         3    7    3    7       0       Sim         4   Projeto do sistema\n" \
    "D         3    5    5    7       2       Nao         2   Instalacao da rede\n" \
    "E         7   10    7   10       0       Sim         3   Implementacao\n" \
    "F        10   11   10   11       0       Sim         1   Testes e entrega\n"

#define RELATORIO_EXEMPLO \
    "RELATORIO DO PROJETO (CPM)\n\n" \
    "Tarefas: 6\nDependencias: 6\n" \
    "Ordem da tabela: inicio mais cedo (ES) crescente; empates pela ordem topologica.\n\n" \
    TABELA_EXEMPLO \
    "\nDuracao total: 11 unidades de tempo\nTarefas criticas: 4\nTarefas nao criticas: 2\n\n" \
    "CAMINHOS CRITICOS\n\nCaminho 1: A -> C -> E -> F\nDuracao: 11\n\nTotal de caminhos criticos: 1\n"

#define LEGENDA_GANTT(T) \
    "\nLegenda: # tarefa critica   = tarefa nao critica   . folga total   * tarefa de duracao zero (marco)\n" \
    "Barras: intervalo semiaberto [ES, EF); folga: de EF ate LF.\n" \
    "Duracao total: " T " unidades de tempo\n" \
    "Folga total: quanto a tarefa pode atrasar SOZINHA sem mudar o prazo;\n" \
    "as folgas de tarefas no mesmo caminho nao podem ser usadas todas ao mesmo tempo.\n"

#define GANTT_EXEMPLO \
    "DIAGRAMA DE GANTT\n\n" \
    "Escala: 1 coluna = 1 unidade de tempo (exata).\n\n" \
    "Tempo  0         10\n" \
    "       +---------+\n" \
    "A      ###          CRITICA\n" \
    "B      ==...        folga 3\n" \
    "C         ####      CRITICA\n" \
    "D         ==..      folga 2\n" \
    "E             ###   CRITICA\n" \
    "F                #  CRITICA\n" \
    LEGENDA_GANTT("11")

#define PREAMBULO_EXEMPLO \
    "Projeto carregado com sucesso!\n\nTarefas: 6\nDependencias: 6\n\n" \
    "Ordenacao topologica:\nA -> B -> C -> D -> E -> F\n\n" \
    "Projeto viavel: nenhuma dependencia circular.\n\n"

/* linha do Gantt em texto de uma tarefa (procura "id  " no inicio) */
const char *linhaGantt(const char *texto, const char *prefixo){
    static char linha[512];
    const char *p = texto;
    size_t k = strlen(prefixo);
    while (p != NULL && *p != '\0'){
        if (strncmp(p, prefixo, k) == 0){
            const char *fim = strchr(p, '\n');
            size_t n = fim ? (size_t) (fim - p) : strlen(p);
            if (n >= sizeof linha) n = sizeof linha - 1;
            memcpy(linha, p, n);
            linha[n] = '\0';
            return linha;
        }
        p = strchr(p, '\n');
        if (p != NULL) p++;
    }
    return "";
}

/* ================================================================== */
/* falhas de alocacao                                                  */
/* ================================================================== */
/* cada alocacao de ordenarTarefasES, mostrarRelatorio, gerarRelatorioHTML e
   gravarRelatorioHTML forcada a falhar: codigo de memoria, nada restante,
   nenhum arquivo deixado */
void falhasEmCadaPosicao(pDProjeto p, const char *nome){
    Dados d;
    OrdemRelatorio o;
    ContagemCaminhos l;
    long vivos, aloc;
    int k, cod, okOrd = 1, okRel = 1, okHtml = 1, okGrav = 1, nOrd, nRel, nGrav;
    char msg[160];
    FILE *f;

    preparar(p, &d);
    /* quantas alocacoes cada operacao faz */
    aloc = memAlocacoes; ordenarTarefasES(p, &d.ord, &d.cpm, &o); nOrd = (int) (memAlocacoes - aloc);
    liberarOrdemRelatorio(&o);
    f = fopen(SAIDA_TESTE, "wb");
    aloc = memAlocacoes; mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &l); nRel = (int) (memAlocacoes - aloc);
    fclose(f);
    aloc = memAlocacoes; gravarRelatorioHTML("build/teste_falha.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &l);
    nGrav = (int) (memAlocacoes - aloc);
    remove("build/teste_falha.html");

    for (k = 1; k <= nOrd; k++){
        vivos = memVivos;
        memIniciarCenario(k);
        cod = ordenarTarefasES(p, &d.ord, &d.cpm, &o);
        memIniciarCenario(0);
        if (cod != RELATORIO_ERRO_MEMORIA || memVivos != vivos || o.vertices != NULL || o.quantidade != 0) okOrd = 0;
    }
    for (k = 1; k <= nRel; k++){
        vivos = memVivos;
        f = fopen(SAIDA_TESTE, "wb");
        memIniciarCenario(k);
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &l);
        memIniciarCenario(0);
        fclose(f);
        if (cod != RELATORIO_ERRO_MEMORIA || memVivos != vivos) okRel = 0;
        f = fopen(SAIDA_TESTE, "wb");
        memIniciarCenario(k);
        cod = gerarRelatorioHTML(f, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, NULL, &l);
        memIniciarCenario(0);
        fclose(f);
        if (cod != RELATORIO_ERRO_MEMORIA || memVivos != vivos) okHtml = 0;
    }
    gravarTexto("build/teste_falha.html", "ANTIGO\n");
    for (k = 1; k <= nGrav; k++){
        vivos = memVivos;
        memIniciarCenario(k);
        cod = gravarRelatorioHTML("build/teste_falha.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &l);
        memIniciarCenario(0);
        if (cod != RELATORIO_ERRO_MEMORIA || memVivos != vivos || existeArquivo("build/teste_falha.html.tmp") ||
            !arquivoIgual("build/teste_falha.html", "ANTIGO\n")) okGrav = 0;
    }
    remove("build/teste_falha.html");
    snprintf(msg, sizeof msg, "%s: ordenarTarefasES, %d alocacao(oes) falhando uma a uma", nome, nOrd);
    VERIFICA(okOrd && nOrd == 4, msg);
    snprintf(msg, sizeof msg, "%s: mostrarRelatorio e gerarRelatorioHTML, %d alocacao(oes)", nome, nRel);
    VERIFICA(okRel && okHtml && nRel >= 3, msg);
    snprintf(msg, sizeof msg, "%s: gravarRelatorioHTML, %d alocacao(oes): HTML anterior intacto, sem .tmp", nome, nGrav);
    VERIFICA(okGrav && nGrav == nRel + 1, msg);
    liberarDados(&d);
}

/* gera um DAG aleatorio de V tarefas e cerca de grau*V arestas (de indice
   menor para maior; duracoes 0..9) */
unsigned long semente = 2024;
int aleatorio(int limite){
    semente = (semente * 1103515245UL + 12345UL) & 0x7fffffffUL;
    return (int) (semente % (unsigned long) limite);
}
pDProjeto projetoAleatorio(int V, int grau){
    char id[16], id2[16];
    int i, k;
    pDProjeto p = criarProjeto();
    for (i = 0; i < V; i++){
        snprintf(id, sizeof id, "T%d", i);
        incluirTarefa(p, id, "gerada", aleatorio(10));
    }
    for (i = 1; i < V; i++)
        for (k = 0; k < grau; k++){
            snprintf(id, sizeof id, "T%d", aleatorio(i));
            snprintf(id2, sizeof id2, "T%d", i);
            incluirDependencia(p, id, id2);
        }
    return p;
}

/* ================================================================== */
int main(void){
    printf("== testeRelatorio (relatorio RF4, Gantt RF5 e HTML/SVG - Fase 7) ==\n");
    long vivosInicio = memVivos;
    pDProjeto p;
    Dados d;
    char ids[4096];
    int cod;
    ContagemCaminhos listados;
    FILE *f;

    /* ================================================================ */
    secao("exemplo do enunciado: ordem, tabela e relatorio exatos");
    {
        ResultadoLeitura rl;
        p = lerProjeto("Testes/exemplo_enunciado.txt", &rl, NULL);
        VERIFICA(p != NULL && preparar(p, &d), "preparado");
        idsOrdem(&d.ordem, ids, sizeof ids);
        VERIFICA(strcmp(ids, "A B C D E F") == 0, "ordem por ES: A B C D E F");
        VERIFICA(ordemConfere(p, &d), "ordem = referencia qsort (ES, posicao)");
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarTabelaRelatorio(p, &d.cpm, &d.ordem, f);
        fclose(f);
        VERIFICA(cod == RELATORIO_SUCESSO && arquivoIgual(SAIDA_TESTE, TABELA_EXEMPLO),
                 "tabela identica (7 primeiras colunas = enunciado; + Duracao, Descricao)");
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        fclose(f);
        VERIFICA(cod == RELATORIO_SUCESSO && listados.quantidade == 1 && arquivoIgual(SAIDA_TESTE, RELATORIO_EXEMPLO),
                 "relatorio completo identico (tabela, totais, caminho A -> C -> E -> F)");
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        fclose(f);
        VERIFICA(cod == RELATORIO_SUCESSO && arquivoIgual(SAIDA_TESTE, GANTT_EXEMPLO),
                 "Gantt em texto identico ao esperado (A ###, B ==..., ..., F #)");
        liberarDados(&d);
        destruirProjeto(p);
    }

    /* ================================================================ */
    secao("projeto realista (18 tarefas): valores calculados a mao");
    {
        ResultadoLeitura rl;
        int i, okValores = 1, okDur = 1;
        p = lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL);
        VERIFICA(p != NULL && quantidadeTarefas(p) == 18 && quantidadeDependencias(p) == 24 && rl.avisos == 0,
                 "18 vertices, 24 arestas, sem avisos");
        VERIFICA(preparar(p, &d), "acilico; CPM e ordenacao calculados");
        for (i = 0; i < 18; i++){
            const TemposTarefa *t = buscarTemposTarefa(p, &d.cpm, RASTREAMENTO[i].id);
            pTarefa tr = buscarTarefa(p, RASTREAMENTO[i].id);
            if (t == NULL || t->ES != RASTREAMENTO[i].es || t->EF != RASTREAMENTO[i].ef || t->LS != RASTREAMENTO[i].ls ||
                t->LF != RASTREAMENTO[i].lf || t->folga != RASTREAMENTO[i].folga) okValores = 0;
            if (tr == NULL || tr->duracao != RASTREAMENTO[i].dur || strcmp(tr->descricao, RASTREAMENTO[i].desc) != 0) okDur = 0;
        }
        VERIFICA(okValores, "ES, EF, LS, LF e folga das 18 tarefas = calculo manual");
        VERIFICA(okDur, "duracoes e descricoes lidas do arquivo");
        VERIFICA(d.cpm.duracaoTotal == 34 && contarTarefasCriticas(&d.cpm) == 10, "duracao 34; 10 criticas, 8 nao criticas");
        mostrarSequenciaTarefas(d.ord.ordem, d.ord.quantidadeOrdenada, 0, NULL == NULL ? stdout : stdout);
        printf("  <- ordem topologica (Kahn)\n");
        idsOrdem(&d.ordem, ids, sizeof ids);
        VERIFICA(strcmp(ids, ORDEM_RASTREAMENTO) == 0, "ordem por ES: A B C D E F G J H I K L M O N P Q R");
        {
            char topo[256] = "";
            for (i = 0; i < 18; i++){ if (i) strcat(topo, " "); strcat(topo, idV(d.ord.ordem[i])); }
            VERIFICA(strcmp(topo, TOPOLOGICA_RASTREAMENTO) == 0,
                     "ordem topologica tem L antes de K (ES 14 > 13): ES crescente != ordem topologica");
        }
        VERIFICA(ordemConfere(p, &d), "ordem = referencia qsort");
        VERIFICA(d.contagem.quantidade == 1 && !d.contagem.overflow, "1 caminho critico");

        /* tabela: cada linha com os valores calculados a mao */
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        fclose(f);
        {
            char *texto = lerArquivo(SAIDA_TESTE, NULL), linha[200], *pos = texto, *prox;
            int okLinhas = 1;
            char ordemLida[18][4];
            for (i = 0; i < 18; i++){
                const Esperado *e = esperadoPorId(strtok(i == 0 ? strcpy(ids, ORDEM_RASTREAMENTO) : NULL, " "));
                snprintf(linha, sizeof linha, "%-6s %4lld %4lld %4lld %4lld %7lld %9s   %7d   %s\n", e->id,
                         e->es, e->ef, e->ls, e->lf, e->folga, e->folga == 0 ? "Sim" : "Nao", e->dur, e->desc);
                prox = strstr(pos, linha);
                if (prox == NULL) okLinhas = 0;      /* falta ou fora de ordem */
                else pos = prox + strlen(linha);
                snprintf(ordemLida[i], sizeof ordemLida[i], "%s", e->id);
            }
            VERIFICA(cod == RELATORIO_SUCESSO && okLinhas, "18 linhas da tabela, com os valores manuais, na ordem por ES");
            VERIFICA(strstr(texto, "Duracao total: 34 unidades de tempo\nTarefas criticas: 10\nTarefas nao criticas: 8\n") &&
                     strstr(texto, "Caminho 1: A -> B -> E -> H -> L -> M -> N -> P -> Q -> R\nDuracao: 34\n\n"
                                   "Total de caminhos criticos: 1\n"), "totais e caminho critico A -> B -> E -> H -> L -> M -> N -> P -> Q -> R");
            free(texto);
        }
        /* Gantt em texto: escala exata (34 colunas), linhas conferidas */
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        fclose(f);
        {
            char *texto = lerArquivo(SAIDA_TESTE, NULL), esperado[200], barra[64];
            int okG = 1, c;
            for (i = 0; i < 18; i++){
                const Esperado *e = esperadoPorId(i == 0 ? strtok(strcpy(ids, ORDEM_RASTREAMENTO), " ") : strtok(NULL, " "));
                char sufixo[32];
                memset(barra, ' ', 34); barra[34] = '\0';
                for (c = (int) e->es; c < e->ef; c++) barra[c] = e->folga == 0 ? '#' : '=';
                for (c = (int) e->ef; c < e->lf; c++) barra[c] = '.';
                if (e->folga == 0) snprintf(sufixo, sizeof sufixo, "CRITICA");
                else snprintf(sufixo, sizeof sufixo, "folga %lld", e->folga);
                snprintf(esperado, sizeof esperado, "%-5s  %s  %s\n", e->id, barra, sufixo);
                if (strstr(texto, esperado) == NULL){ okG = 0; printf("      faltou: %s", esperado); }
            }
            VERIFICA(cod == RELATORIO_SUCESSO && okG, "18 linhas do Gantt: barra em [ES, EF), folga ate LF, sufixo");
            VERIFICA(strstr(texto, "Tempo  0         10        20        30\n       +---------+---------+---------+---\n") != NULL &&
                     strstr(texto, "Escala: 1 coluna = 1 unidade de tempo (exata).") != NULL, "eixo e escala exata");
            free(texto);
        }
        /* HTML/SVG: dados, cores e coordenadas */
        cod = gravarRelatorioHTML("build/teste_rastreamento.html", "Testes/Entradas/projeto_rastreamento.txt",
                                  p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        {
            char *html = lerArquivo("build/teste_rastreamento.html", NULL), esperado[300];
            int okSvg = 1, okTab = 1;
            VERIFICA(cod == RELATORIO_SUCESSO && html != NULL && listados.quantidade == 1 &&
                     !existeArquivo("build/teste_rastreamento.html.tmp"), "HTML gerado, sem temporario");
            for (i = 0; i < 18 && html != NULL; i++){
                const Esperado *e = esperadoPorId(i == 0 ? strtok(strcpy(ids, ORDEM_RASTREAMENTO), " ") : strtok(NULL, " "));
                int y = 36 + 24 * i + 5;
                long x0 = 180 + e->es * 1000 / 34, x1 = 180 + e->ef * 1000 / 34, xf = 180 + e->lf * 1000 / 34;
                snprintf(esperado, sizeof esperado, "<rect class=\"%s\" x=\"%ld\" y=\"%d\" width=\"%ld\" height=\"14\"/>",
                         e->folga == 0 ? "c" : "n", x0, y, x1 - x0);
                if (strstr(html, esperado) == NULL){ okSvg = 0; printf("      faltou: %s\n", esperado); }
                if (e->folga > 0){
                    snprintf(esperado, sizeof esperado, "<rect class=\"f\" x=\"%ld\" y=\"%d\" width=\"%ld\" height=\"14\"/>",
                             x1, y, xf - x1);
                    if (strstr(html, esperado) == NULL){ okSvg = 0; printf("      faltou: %s\n", esperado); }
                }
                snprintf(esperado, sizeof esperado, "<tr%s><td class=\"t\">%s</td><td class=\"d\">%s</td><td>%d</td>"
                         "<td>%lld</td><td>%lld</td><td>%lld</td><td>%lld</td><td>%lld</td><td%s</td></tr>",
                         e->folga == 0 ? " class=\"c\"" : "", e->id, e->desc, e->dur, e->es, e->ef, e->ls, e->lf,
                         e->folga, e->folga == 0 ? " class=\"s\">Sim" : ">N&atilde;o");
                if (strstr(html, esperado) == NULL){ okTab = 0; printf("      faltou: %s\n", esperado); }
            }
            VERIFICA(okSvg, "SVG: 18 barras (vermelho=critica, azul=nao critica) e 8 folgas nas coordenadas esperadas");
            VERIFICA(okTab, "HTML: 18 linhas da tabela na ordem por ES, criticas destacadas");
            VERIFICA(html != NULL && contarOcorrencias(html, "<rect class=\"c\" x=") == 10 + 1 &&
                     contarOcorrencias(html, "<rect class=\"n\" x=") == 8 + 1 && contarOcorrencias(html, "<rect class=\"f\" x=") == 8 + 1,
                     "10 barras vermelhas, 8 azuis, 8 folgas tracejadas (+1 de cada na legenda)");
            VERIFICA(html != NULL && strstr(html, "<li>A &rarr; B &rarr; E &rarr; H &rarr; L &rarr; M &rarr; N &rarr; P &rarr; Q &rarr; R</li>") &&
                     strstr(html, "Total de caminhos cr&iacute;ticos: <b>1</b>") &&
                     strstr(html, "<span>Dura&ccedil;&atilde;o total</span><b>34</b>") &&
                     strstr(html, "<span>Depend&ecirc;ncias</span><b>24</b>") &&
                     strstr(html, "<span>Tarefas cr&iacute;ticas</span><b>10</b>") &&
                     strstr(html, "<span>Tarefas n&atilde;o cr&iacute;ticas</span><b>8</b>"),
                     "HTML: resumo e caminho critico");
            VERIFICA(html != NULL && strstr(html, "<text class=\"e\" x=\"180\" y=\"16\">0</text>") &&
                     strstr(html, "<text class=\"e\" x=\"1180\" y=\"16\">34</text>") &&
                     strstr(html, "x=\"327\" y=\"16\">5</text>") /* 180 + 5000/34 = 327 */,
                     "eixo do SVG: 0, 5 (passo redondo) ... e o fim 34");
            VERIFICA(html != NULL && strstr(html, "<!DOCTYPE html>") == html &&
                     strstr(html, "</html>\n") != NULL && strstr(html, "<script") == NULL &&
                     strstr(html, "http://") == strstr(html, "http://www.w3.org/2000/svg") &&
                     strstr(html, "https://") == NULL, "autocontido: sem script nem recursos externos");
            VERIFICA(html != NULL && textoUTF8Valido(html), "documento em UTF-8 valido");
            free(html);
        }
        liberarDados(&d);
        destruirProjeto(p);
    }

    /* ================================================================ */
    secao("ordenacao: fora de ordem, ES != topologica, empates");
    {
        ResultadoLeitura rl;
        p = lerProjeto("Testes/Entradas/fora_de_ordem.txt", &rl, NULL);
        VERIFICA(p != NULL && preparar(p, &d), "fora de ordem: preparado");
        idsOrdem(&d.ordem, ids, sizeof ids);
        VERIFICA(strcmp(ids, "A B C D E F") == 0 && ordemConfere(p, &d), "declaracao fora de ordem: A B C D E F");
        liberarDados(&d); destruirProjeto(p);

        p = montarProjeto("A:5,B:1,C:1,D:1", "A>C,B>D");
        preparar(p, &d);
        idsOrdem(&d.ordem, ids, sizeof ids);
        VERIFICA(d.ord.ordem[2] == buscarVerticeTarefa(p, "C") && strcmp(ids, "A B D C") == 0,
                 "topologica A B C D (ES 0 0 5 1) -> relatorio A B D C");
        liberarDados(&d); destruirProjeto(p);

        /* todos com o mesmo ES: a ordem do relatorio e a topologica */
        p = montarProjeto("Z:0,Y:0,X:0,W:0,V:3", "Z>Y,Y>X,X>W");
        preparar(p, &d);
        idsOrdem(&d.ordem, ids, sizeof ids);
        VERIFICA(strcmp(ids, "Z V Y X W") == 0, "duracao zero com ES 0: Z V Y X W (posicao topologica; precedencia mantida)");
        VERIFICA(ordemConfere(p, &d), "= referencia");
        liberarDados(&d); destruirProjeto(p);

        /* muitos empates e varios ES */
        p = montarProjeto("A:2,B:2,C:2,D:0,E:0,F:2,G:0,H:1", "A>D,B>D,C>E,D>F,E>F,E>G,G>H");
        preparar(p, &d);
        VERIFICA(ordemConfere(p, &d), "empates em ES 0, 2 e 4 resolvidos pela posicao topologica");
        liberarDados(&d); destruirProjeto(p);

        /* 600 DAGs aleatorios pequenos comparados com a referencia */
        int t, ok = 1;
        for (t = 0; t < 600 && ok; t++){
            p = projetoAleatorio(1 + aleatorio(40), 1 + aleatorio(3));
            ok = preparar(p, &d) && ordemConfere(p, &d);
            liberarDados(&d); destruirProjeto(p);
        }
        VERIFICA(ok, "600 DAGs aleatorios (1 a 40 tarefas) = referencia qsort");
    }

    /* ================================================================ */
    secao("preservacao: grafo, ordenacao topologica, CPM e duracoes");
    {
        ResultadoLeitura rl;
        p = lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL);
        preparar(p, &d);
        liberarOrdemRelatorio(&d.ordem);
        unsigned long long assinatura = assinaturaGrafo(p);
        pVertice copiaOrdem[18];
        TemposTarefa copiaTempos[18];
        long long total = d.cpm.duracaoTotal;
        memcpy(copiaOrdem, d.ord.ordem, sizeof copiaOrdem);
        memcpy(copiaTempos, d.cpm.tempos, sizeof copiaTempos);
        pVertice *vetorOrdem = d.ord.ordem;

        ordenarTarefasES(p, &d.ord, &d.cpm, &d.ordem);
        f = fopen(SAIDA_TESTE, "wb");
        mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        gerarRelatorioHTML(f, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, "x", &listados);
        fclose(f);

        VERIFICA(assinaturaGrafo(p) == assinatura, "grafo (indices, graus, listas, duracoes) inalterado");
        VERIFICA(d.ord.ordem == vetorOrdem && memcmp(copiaOrdem, d.ord.ordem, sizeof copiaOrdem) == 0 &&
                 d.ord.quantidadeOrdenada == 18 && d.ord.ciclo == NULL, "ordenacao topologica inalterada (mesmo vetor e conteudo)");
        VERIFICA(memcmp(copiaTempos, d.cpm.tempos, sizeof copiaTempos) == 0 && d.cpm.duracaoTotal == total,
                 "ResultadoCPM inalterado (nada recalculado)");
        VERIFICA(d.ordem.vertices != d.ord.ordem, "a ordem do relatorio e um vetor novo");
        VERIFICA(validarEntradasCaminhosCPM(p, &d.ord, &d.cpm) == CPM_SUCESSO, "entradas continuam validas para a Fase 6/8");
        liberarDados(&d); destruirProjeto(p);
    }

    /* ================================================================ */
    secao("duracao zero, duracao total zero e componentes desconectados");
    {
        char *texto;
        /* marcos no inicio, no meio e no instante final */
        p = montarProjeto("M0:0,A:4,B:1,M1:0,X:2", "M0>A,M0>B,A>M1,B>M1");
        preparar(p, &d);
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        fclose(f);
        texto = lerArquivo(SAIDA_TESTE, NULL);
        VERIFICA(cod == RELATORIO_SUCESSO && strstr(texto, "A ultima coluna representa o instante final") != NULL &&
                 /* 5 colunas: 0..3 + coluna extra do instante final 4 */
                 strcmp(linhaGantt(texto, "M0 "), "M0     *      CRITICA") == 0 &&
                 strcmp(linhaGantt(texto, "A      "), "A      ####   CRITICA") == 0 &&
                 strcmp(linhaGantt(texto, "B "),  "B      =...   folga 3") == 0 &&
                 strcmp(linhaGantt(texto, "X "),  "X      ==..   folga 2") == 0 &&
                 strcmp(linhaGantt(texto, "M1 "), "M1         *  CRITICA") == 0,
                 "marco no inicio (col 0), no instante final (coluna extra 4) e componente X desconectado");
        free(texto);
        cod = gravarRelatorioHTML("build/teste_marcos.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        texto = lerArquivo("build/teste_marcos.html", NULL);
        /* T = 4: x(t) = 180 + 250 t; linhas: M0 (0), X (1), A (2), B (3), M1 (4) por ES e posicao */
        VERIFICA(cod == RELATORIO_SUCESSO && texto != NULL &&
                 strstr(texto, "<polygon class=\"c\" points=\"180,41 187,48 180,55 173,48\"/>") &&   /* M0, linha 0 */
                 strstr(texto, "<polygon class=\"c\" points=\"1180,137 1187,144 1180,151 1173,144\"/>") && /* M1, linha 4 em T */
                 strstr(texto, "<rect class=\"n\" x=\"180\" y=\"113\" width=\"250\" height=\"14\"/>") &&   /* B [0,1) */
                 strstr(texto, "<rect class=\"f\" x=\"430\" y=\"113\" width=\"750\" height=\"14\"/>"),     /* folga B ate 4 */
                 "SVG: losangos vermelhos em x(0) e x(T); barra e folga de B");
        free(texto);
        idsOrdem(&d.ordem, ids, sizeof ids);
        VERIFICA(strcmp(ids, "M0 X A B M1") == 0, "ordem: M0 X A B M1");
        VERIFICA(d.contagem.quantidade == 1, "um caminho critico M0 -> A -> M1 (X e mais curto)");
        liberarDados(&d); destruirProjeto(p);

        /* duracao total zero */
        p = montarProjeto("A:0,B:0,C:0", "A>B");
        preparar(p, &d);
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        fclose(f);
        texto = lerArquivo(SAIDA_TESTE, NULL);
        VERIFICA(cod == RELATORIO_SUCESSO && strstr(texto, "Tempo  0\n       +\nA      *  CRITICA\nC      *  CRITICA\nB      *  CRITICA\n") != NULL,
                 "T = 0: uma coluna (instante 0), marcos; ordem A C B (posicao topologica)");
        free(texto);
        cod = gravarRelatorioHTML("build/teste_total_zero.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        texto = lerArquivo("build/teste_total_zero.html", NULL);
        VERIFICA(cod == RELATORIO_SUCESSO && texto != NULL && contarOcorrencias(texto, "<polygon class=\"c\" points=\"180,") == 3 &&
                 strstr(texto, "Dura&ccedil;&atilde;o total zero") != NULL && listados.quantidade == 2,
                 "HTML com T = 0: 3 losangos em x = 180, sem divisao por zero; 2 caminhos (A->B, C)");
        free(texto);
        liberarDados(&d); destruirProjeto(p);

        /* componentes com a mesma duracao: ambos criticos */
        p = montarProjeto("A:3,B:2,X:4,Y:1", "A>B,X>Y");
        preparar(p, &d);
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        fclose(f);
        VERIFICA(cod == RELATORIO_SUCESSO && arquivoContem(SAIDA_TESTE, "Caminho 1: A -> B\nCaminho 2: X -> Y\nDuracao: 5\n\nTotal de caminhos criticos: 2\n"),
                 "componentes desconectados de mesma duracao: 2 caminhos");
        liberarDados(&d); destruirProjeto(p);
    }

    /* ================================================================ */
    secao("multiplos caminhos criticos (texto e HTML)");
    {
        ResultadoLeitura rl;
        p = lerProjeto("Testes/Entradas/multiplos_caminhos.txt", &rl, NULL);
        preparar(p, &d);
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        fclose(f);
        VERIFICA(cod == RELATORIO_SUCESSO && listados.quantidade == 2 &&
                 arquivoContem(SAIDA_TESTE, "Caminho 1: A -> B -> D\nCaminho 2: A -> C -> D\nDuracao: 6\n"), "texto: os dois");
        cod = gravarRelatorioHTML("build/teste_multiplos.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        VERIFICA(cod == RELATORIO_SUCESSO && listados.quantidade == 2 &&
                 arquivoContem("build/teste_multiplos.html", "<li>A &rarr; B &rarr; D</li>\n<li>A &rarr; C &rarr; D</li>\n</ol>") &&
                 arquivoContem("build/teste_multiplos.html", "Total de caminhos cr&iacute;ticos: <b>2</b>"), "HTML: os dois, na ordem");
        liberarDados(&d); destruirProjeto(p);

        /* escada 2^12 = 4096 caminhos no HTML */
        {
            char tarefas[4096] = "X0:1", deps[8192] = "", tmp[64];
            int i, k = 12;
            for (i = 0; i < k; i++){
                snprintf(tmp, sizeof tmp, ",A%d:1,B%d:1,X%d:1", i, i, i + 1); strcat(tarefas, tmp);
                snprintf(tmp, sizeof tmp, "%sX%d>A%d,X%d>B%d,A%d>X%d,B%d>X%d", i ? "," : "", i, i, i, i, i, i + 1, i, i + 1);
                strcat(deps, tmp);
            }
            p = montarProjeto(tarefas, deps);
            preparar(p, &d);
            cod = gravarRelatorioHTML("build/teste_escada12.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
            char *html = lerArquivo("build/teste_escada12.html", NULL);
            VERIFICA(cod == RELATORIO_SUCESSO && d.contagem.quantidade == 4096 && listados.quantidade == 4096 &&
                     html != NULL && contarOcorrencias(html, "<li>X0 &rarr; ") == 4096, "escada 2^12: 4096 caminhos no HTML");
            free(html);
            liberarDados(&d); destruirProjeto(p);
        }
    }

    /* ================================================================ */
    secao("contagem grande ou com overflow: aviso previo e conferencia");
    {
        ContagemCaminhos falsa;
        p = montarProjeto("A:1,B:2", "A>B");
        preparar(p, &d);
        falsa.quantidade = ULLONG_MAX; falsa.overflow = 1;
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &falsa, f, &listados);
        fclose(f);
        char aviso[200];
        snprintf(aviso, sizeof aviso, "Aviso: a quantidade de caminhos criticos e mais de %llu (excede o limite representavel).", ULLONG_MAX);
        VERIFICA(cod == RELATORIO_ERRO_CAMINHOS && arquivoContem(SAIDA_TESTE, aviso),
                 "overflow: aviso ANTES da lista; listados != contados -> RELATORIO_ERRO_CAMINHOS");
        f = fopen(SAIDA_TESTE, "wb");
        cod = gerarRelatorioHTML(f, p, &d.ord, &d.cpm, &d.ordem, &falsa, NULL, &listados);
        fclose(f);
        snprintf(aviso, sizeof aviso, "<b>mais de %llu (excede o limite represent&aacute;vel)</b>", ULLONG_MAX);
        VERIFICA(cod == RELATORIO_ERRO_CAMINHOS && arquivoContem(SAIDA_TESTE, aviso) &&
                 arquivoContem(SAIDA_TESTE, "class=\"aviso\""), "HTML: \"mais de ULLONG_MAX\" (nunca o valor saturado) e aviso");
        falsa.quantidade = 100000; falsa.overflow = 0;
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &falsa, f, &listados);
        fclose(f);
        VERIFICA(cod == RELATORIO_ERRO_CAMINHOS && listados.quantidade == 1 &&
                 arquivoContem(SAIDA_TESTE, "Aviso: 100000 caminhos criticos serao listados"), ">= 100.000: aviso previo");
        liberarDados(&d); destruirProjeto(p);
    }

    /* ================================================================ */
    secao("duracoes acima de INT_MAX e escala aproximada");
    {
        char *texto;
        p = montarProjeto("A:2147483647,B:1,C:2147483647,D:0,E:2147483647", "A>C,C>D");
        preparar(p, &d);
        VERIFICA(d.cpm.duracaoTotal == 4294967294LL, "T = 2 * INT_MAX = 4294967294");
        f = fopen(SAIDA_TESTE, "wb");
        mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        cod = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        fclose(f);
        texto = lerArquivo(SAIDA_TESTE, NULL);
        char barra[128], esperado[256];
        memset(barra, '#', 40); memset(barra + 40, ' ', 40); barra[80] = '\0';
        snprintf(esperado, sizeof esperado, "A      %s   CRITICA\n", barra);
        VERIFICA(strstr(texto, esperado) != NULL, "A [0, INT_MAX): colunas 0..39 (metade de 80)");
        memset(barra, ' ', 40); memset(barra + 40, '#', 40);
        snprintf(esperado, sizeof esperado, "C      %s   CRITICA\n", barra);
        VERIFICA(strstr(texto, esperado) != NULL, "C [INT_MAX, 2 INT_MAX): colunas 40..79");
        barra[0] = '='; memset(barra + 1, '.', 79);
        snprintf(esperado, sizeof esperado, "B      %s   folga 4294967293\n", barra);
        VERIFICA(strstr(texto, esperado) != NULL, "B (duracao 1 em 4,3 bilhoes): 1 coluna + folga ate o fim");
        VERIFICA(strstr(texto, "D                                                                                      *  CRITICA\n") != NULL,
                 "D (duracao zero em T): coluna extra 80");
        VERIFICA(strstr(texto, "Escala APROXIMADA: 80 colunas para 4294967294 unidades") != NULL &&
                 strstr(texto, "Tempo  0                   1073741824          2147483647          3221225471          4294967294\n") != NULL,
                 "escala aproximada informada; rotulos exatos (teto de c*T/80)");
        VERIFICA(strstr(texto, "C      2147483647 4294967294 2147483647 4294967294          0       Sim   2147483647   tarefa C\n") != NULL &&
                 strstr(texto, "B               0          1 4294967293 4294967294 4294967293       Nao            1   tarefa B\n") != NULL,
                 "tabela com os valores exatos de 64 bits");
        free(texto);
        cod = gravarRelatorioHTML("build/teste_intmax.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        texto = lerArquivo("build/teste_intmax.html", NULL);
        /* x(INT_MAX) = 180 + floor(INT_MAX*1000/(2 INT_MAX)) = 680; ordem A B E C D:
           B (linha 1, y = 65): 0 px -> 2 px (aproximada); E (linha 2): 500 px, azul */
        VERIFICA(cod == RELATORIO_SUCESSO && texto != NULL &&
                 strstr(texto, "<rect class=\"c\" x=\"180\" y=\"41\" width=\"500\" height=\"14\"/>") &&
                 strstr(texto, "<rect class=\"c\" x=\"680\" y=\"") && strstr(texto, "<rect class=\"n\" x=\"180\" y=\"65\" width=\"2\" height=\"14\"/>") &&
                 strstr(texto, "<rect class=\"n\" x=\"180\" y=\"89\" width=\"500\" height=\"14\"/>") &&
                 strstr(texto, "<polygon class=\"c\" points=\"1180,") &&
                 strstr(texto, "Representa&ccedil;&atilde;o aproximada: 1 barra(s)") &&
                 strstr(texto, "x=\"1180\" y=\"16\">4294967294</text>"),
                 "SVG: x(INT_MAX) = 680; barra minima de 2 px informada; marco em x(T); fim do eixo exato");
        free(texto);
        liberarDados(&d); destruirProjeto(p);

        /* escalarTempoRelatorio contra referencia de 128 bits */
        int ok = 1, k;
        long long Ts[] = {1, 2, 3, 7, 80, 81, 1000, 2147483647LL, 4294967294LL, 214748364700000LL,
                          4611686014132420609LL /* INT_MAX^2, perto do maximo possivel */};
        int Ws[] = {1, 80, 1000};
        for (k = 0; k < 11; k++){
            int w;
            for (w = 0; w < 3; w++){
                long long T = Ts[k], t;
                int j;
                for (j = 0; j <= 200; j++){
                    t = (j <= 100) ? (long long) ((double) T * j / 100.0) : (long long) (((unsigned long long) aleatorio(INT_MAX) << 31 | (unsigned long long) aleatorio(INT_MAX)) % (unsigned long long) (T + 1));
                    if (t > T) t = T;
                    if (t < 0) t = 0;
                    int q = escalarTempoRelatorio(t, T, Ws[w], 0), qc = escalarTempoRelatorio(t, T, Ws[w], 1);
                    if (!pisoConfere(t, T, Ws[w], q)) ok = 0;
                    /* teto: igual ao piso se exato, senao piso + 1 */
                    U128 tw = mul128((unsigned long long) t, (unsigned long long) Ws[w]), qt = mul128((unsigned long long) q, (unsigned long long) T);
                    int exato = tw.alto == qt.alto && tw.baixo == qt.baixo;
                    if (qc != (exato ? q : q + 1)) ok = 0;
                    if (q < 0 || q > Ws[w]) ok = 0;
                }
            }
        }
        VERIFICA(ok, "escalarTempoRelatorio = floor/ceil(t*W/T) exatos ate T = INT_MAX^2 (referencia 128 bits)");
        VERIFICA(escalarTempoRelatorio(5, 0, 80, 0) == 0 && escalarTempoRelatorio(0, 0, 80, 1) == 0 &&
                 escalarTempoRelatorio(10, 10, 80, 0) == 80 && escalarTempoRelatorio(3, 10, 0, 1) == 0,
                 "T = 0 (sem divisao por zero), t = T, largura 0");
    }

    /* ================================================================ */
    secao("textos longos, caracteres especiais, UTF-8 e Latin-1");
    {
        char *idLongo = malloc(301), *descLonga = malloc(20001), *texto;
        int i;
        for (i = 0; i < 300; i++) idLongo[i] = (char) ('a' + i % 26);
        idLongo[300] = '\0';
        for (i = 0; i < 20000; i++) descLonga[i] = (char) ('A' + i % 26);
        descLonga[20000] = '\0';
        p = criarProjeto();
        incluirTarefa(p, idLongo, descLonga, 3);
        incluirTarefa(p, "X", "<script>alert('x')</script> & \"aspas\" \x01\x7f fim", 2);
        incluirTarefa(p, "U", "Instala\xc3\xa7\xc3\xa3o \xe2\x82\xac \xf0\x9f\x9a\x97 \xc2\x85", 1);
        incluirDependencia(p, idLongo, "X");
        preparar(p, &d);
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        int codG = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        fclose(f);
        texto = lerArquivo(SAIDA_TESTE, NULL);
        char inicio[400];
        snprintf(inicio, sizeof inicio, "%s    0    3    0    3       0       Sim         3   ", idLongo);
        VERIFICA(cod == RELATORIO_SUCESSO && codG == RELATORIO_SUCESSO && strstr(texto, inicio) != NULL &&
                 strstr(texto, descLonga) != NULL, "texto: id de 300 e descricao de 20.000 caracteres completos, sem corte");
        VERIFICA(strstr(texto, "abcdefghijklmnopq...  ###    CRITICA\n") != NULL, "Gantt: id cortado em 20 colunas com \"...\"");
        free(texto);

        cod = gravarRelatorioHTML("build/teste_textos.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        texto = lerArquivo("build/teste_textos.html", NULL);
        VERIFICA(cod == RELATORIO_SUCESSO && texto != NULL && strstr(texto, descLonga) != NULL && strstr(texto, idLongo) != NULL,
                 "HTML: id e descricao completos na tabela");
        VERIFICA(texto != NULL && strstr(texto, "<script") == NULL &&
                 strstr(texto, "&lt;script&gt;alert(&#39;x&#39;)&lt;/script&gt; &amp; &quot;aspas&quot; &#xFFFD;&#xFFFD; fim") != NULL,
                 "escape de < > & \" ' e controles (0x01, 0x7F -> U+FFFD)");
        VERIFICA(texto != NULL && strstr(texto, "Instala\xc3\xa7\xc3\xa3o \xe2\x82\xac \xf0\x9f\x9a\x97 &#xFFFD;") != NULL &&
                 strstr(texto, "Latin-1") == NULL, "UTF-8 preservado (2, 3 e 4 bytes); controle C1 U+0085 -> U+FFFD");
        VERIFICA(texto != NULL && strstr(texto, ">abcdefghijklmnopqrstuv&#8230;</text>") != NULL,
                 "SVG: id cortado em 22 caracteres com reticencias; <title> com o id completo");
        VERIFICA(texto != NULL && textoUTF8Valido(texto), "documento UTF-8 valido");
        free(texto);
        liberarDados(&d); destruirProjeto(p);
        free(idLongo); free(descLonga);

        /* Latin-1 / Windows-1252 */
        gravarTexto("build/teste_latin1.txt", "A ; Instala\xe7\xe3o el\xe9trica \x93" "cp1252\x94 \x81 ; 3 ;\nB\xe9 ; Revis\xe3o ; 1 ; A\n");
        ResultadoLeitura rl;
        p = lerProjeto("build/teste_latin1.txt", &rl, NULL);
        VERIFICA(p != NULL && preparar(p, &d), "arquivo Latin-1 lido (bytes preservados)");
        cod = gravarRelatorioHTML("build/teste_latin1.html", "build/teste_latin1.txt", p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        texto = lerArquivo("build/teste_latin1.html", NULL);
        VERIFICA(cod == RELATORIO_SUCESSO && texto != NULL &&
                 strstr(texto, "Instala&#xE7;&#xE3;o el&#xE9;trica &#x201C;cp1252&#x201D; &#xFFFD;") != NULL &&
                 strstr(texto, "<li>A &rarr; B&#xE9;</li>") != NULL && strstr(texto, "Latin-1") != NULL,
                 "Latin-1: c-cedilha, til, agudo, aspas 0x93/0x94 do Windows-1252, 0x81 indefinido -> U+FFFD");
        VERIFICA(texto != NULL && textoUTF8Valido(texto) && strstr(texto, "<meta charset=\"utf-8\">") != NULL,
                 "documento declarado e efetivamente UTF-8 (so ASCII + referencias)");
        free(texto);
        liberarDados(&d); destruirProjeto(p);

        VERIFICA(textoUTF8Valido("abc") && textoUTF8Valido("\xc3\xa7") && !textoUTF8Valido("\xe7") &&
                 !textoUTF8Valido("\xc0\x80") && !textoUTF8Valido("\xed\xa0\x80") && !textoUTF8Valido("\xf4\x90\x80\x80") &&
                 !textoUTF8Valido("\xe2\x82") && textoUTF8Valido("\xf4\x8f\xbf\xbf"),
                 "validador UTF-8: formas longas, substitutos, > U+10FFFF e sequencias truncadas recusados");
    }

    /* ================================================================ */
    secao("parametros invalidos");
    {
        OrdemRelatorio o;
        p = montarProjeto("A:1,B:1", "A>B");
        preparar(p, &d);
        VERIFICA(ordenarTarefasES(NULL, &d.ord, &d.cpm, &o) == RELATORIO_ERRO_PARAMETRO && o.vertices == NULL &&
                 ordenarTarefasES(p, NULL, &d.cpm, &o) == RELATORIO_ERRO_PARAMETRO &&
                 ordenarTarefasES(p, &d.ord, NULL, &o) == RELATORIO_ERRO_PARAMETRO &&
                 ordenarTarefasES(p, &d.ord, &d.cpm, NULL) == RELATORIO_ERRO_PARAMETRO, "NULL recusado");
        ResultadoOrdenacao parcial = d.ord;
        parcial.quantidadeOrdenada = 1;
        VERIFICA(ordenarTarefasES(p, &parcial, &d.cpm, &o) == RELATORIO_ERRO_PARAMETRO, "ordenacao incompleta recusada");
        ResultadoCPM vazio = d.cpm;
        vazio.tempos = NULL;
        VERIFICA(ordenarTarefasES(p, &d.ord, &vazio, &o) == RELATORIO_ERRO_PARAMETRO, "CPM vazio recusado");
        OrdemRelatorio curta = d.ordem;
        curta.quantidade = 1;
        VERIFICA(mostrarTabelaRelatorio(p, &d.cpm, &curta, stdout) == RELATORIO_ERRO_PARAMETRO &&
                 mostrarGanttTexto(p, &d.cpm, &curta, stdout) == RELATORIO_ERRO_PARAMETRO &&
                 mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, NULL, stdout, NULL) == RELATORIO_ERRO_PARAMETRO &&
                 gerarRelatorioHTML(NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, NULL, NULL) == RELATORIO_ERRO_PARAMETRO &&
                 gravarRelatorioHTML("", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, NULL) == RELATORIO_ERRO_PARAMETRO,
                 "ordem de outro tamanho, contagem NULL, arquivo NULL, destino vazio");
        liberarOrdemRelatorio(NULL);
        liberarOrdemRelatorio(&d.ordem);
        liberarOrdemRelatorio(&d.ordem);
        VERIFICA(d.ordem.vertices == NULL && d.ordem.quantidade == 0, "liberar repetido e NULL: seguro");
        /* adulterado: CPM desatualizado -> as operacoes de caminhos recusam */
        liberarDados(&d);
        preparar(p, &d);
        buscarTarefa(p, "A")->duracao = 5;
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        fclose(f);
        VERIFICA(cod == RELATORIO_ERRO_ENTRADAS, "CPM desatualizado: enumeracao recusa (RELATORIO_ERRO_ENTRADAS)");
        buscarTarefa(p, "A")->duracao = 1;
        liberarDados(&d);
        liberarDados(&d);     /* segunda vez: seguro (vetores ja NULL) */
        destruirProjeto(p);
        /* projeto vazio */
        p = criarProjeto();
        VERIFICA(preparar(p, &d) && d.ordem.quantidade == 0, "projeto vazio: ordem vazia");
        f = fopen(SAIDA_TESTE, "wb");
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        int c2 = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        int c3 = gerarRelatorioHTML(f, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, NULL, &listados);
        fclose(f);
        VERIFICA(cod == RELATORIO_SUCESSO && c2 == RELATORIO_SUCESSO && c3 == RELATORIO_SUCESSO, "projeto vazio: texto, Gantt e HTML");
        liberarDados(&d); destruirProjeto(p);
    }

    /* ================================================================ */
    secao("falhas de alocacao em cada posicao");
    {
        ResultadoLeitura rl;
        p = lerProjeto("Testes/exemplo_enunciado.txt", &rl, NULL);
        falhasEmCadaPosicao(p, "exemplo");
        destruirProjeto(p);
        p = montarProjeto("A:2,B:3,C:3,D:1", "A>B,A>C,B>D,C>D");
        falhasEmCadaPosicao(p, "dois caminhos");
        destruirProjeto(p);
        p = criarProjeto();
        falhasEmCadaPosicao(p, "projeto vazio");
        destruirProjeto(p);
        VERIFICA(!existeArquivo("build/teste_falha.html.tmp"), "nenhum temporario restante");
    }

    /* ================================================================ */
    secao("falhas de abertura, escrita e descarregamento");
    {
        ResultadoLeitura rl;
        p = lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL);
        preparar(p, &d);
        cod = gravarRelatorioHTML("build/nao_existe_dir/x.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        VERIFICA(cod == RELATORIO_ERRO_ABERTURA && !existeArquivo("build/nao_existe_dir/x.html"), "diretorio inexistente: _ABERTURA");
        gravarTexto(SAIDA_TESTE, "conteudo\n");
        f = fopen(SAIDA_TESTE, "rb");          /* escrita impossivel */
        cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
        int cg = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
        int ct = mostrarTabelaRelatorio(p, &d.cpm, &d.ordem, f);
        int ch = gerarRelatorioHTML(f, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, NULL, &listados);
        fclose(f);
        VERIFICA(cod == RELATORIO_ERRO_ESCRITA && cg == RELATORIO_ERRO_ESCRITA && ct == RELATORIO_ERRO_ESCRITA &&
                 ch == RELATORIO_ERRO_ESCRITA, "arquivo sem escrita: texto, Gantt, tabela e HTML devolvem _ESCRITA");
        VERIFICA(arquivoIgual(SAIDA_TESTE, "conteudo\n"), "arquivo nao alterado");
        /* destino e um diretorio: o rename falha -> _ESCRITA, temporario removido */
        cod = gravarRelatorioHTML("build", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        VERIFICA(cod == RELATORIO_ERRO_ESCRITA && !existeArquivo("build.tmp"), "destino e um diretorio: _ESCRITA, sem temporario");
        /* HTML existente: substituido so quando o novo fica completo */
        gravarTexto("build/teste_existente.html", "ANTIGO\n");
        cod = gravarRelatorioHTML("build/teste_existente.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        VERIFICA(cod == RELATORIO_SUCESSO && arquivoContem("build/teste_existente.html", "Fim do relat&oacute;rio.") &&
                 !existeArquivo("build/teste_existente.html.tmp"), "HTML existente substituido pelo relatorio completo");
        /* Fase 9B, A1: <destino>.tmp preexistente nunca e sobrescrito nem removido */
        {
            long vivosA1 = memVivos;
            remove("build/teste_a1.html");
            gravarTexto("build/teste_a1.html.tmp", "dados do usuario\n");
            cod = gravarRelatorioHTML("build/teste_a1.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
            VERIFICA(cod == RELATORIO_ERRO_TEMPORARIO_EXISTE && arquivoIgual("build/teste_a1.html.tmp", "dados do usuario\n") &&
                     !existeArquivo("build/teste_a1.html") && memVivos == vivosA1,
                     "A1: .tmp preexistente (sem destino): _TEMPORARIO_EXISTE, .tmp intacto, nada criado, nada alocado");
            gravarTexto("build/teste_a1.html", "ANTIGO\n");
            cod = gravarRelatorioHTML("build/teste_a1.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
            VERIFICA(cod == RELATORIO_ERRO_TEMPORARIO_EXISTE && arquivoIgual("build/teste_a1.html.tmp", "dados do usuario\n") &&
                     arquivoIgual("build/teste_a1.html", "ANTIGO\n") && memVivos == vivosA1,
                     "A1: .tmp preexistente com relatorio anterior: ambos intactos");
            remove("build/teste_a1.html.tmp");          /* remocao manual pelo usuario */
            cod = gravarRelatorioHTML("build/teste_a1.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
            VERIFICA(cod == RELATORIO_SUCESSO && arquivoContem("build/teste_a1.html", "Fim do relat&oacute;rio.") &&
                     !existeArquivo("build/teste_a1.html.tmp"), "A1: apos remover o .tmp, o relatorio e gerado e o .tmp proprio some");
        }
#ifdef _WIN32
        /* Fase 9B, S1: a substituicao falha (temporario em uso por outro processo) */
        {
            long vivosS1 = memVivos;
            int travou, tmpCompleto;
            gravarTexto("build/teste_s1.html", "ANTIGO\n");
            remove("build/teste_s1.html.tmp");
            travarAposFechar = "build/teste_s1.html.tmp";
            cod = gravarRelatorioHTML("build/teste_s1.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
            travou = travaS1 != INVALID_HANDLE_VALUE;
            tmpCompleto = arquivoContem("build/teste_s1.html.tmp", "Fim do relat&oacute;rio.");
            if (travou) CloseHandle(travaS1);
            travaS1 = INVALID_HANDLE_VALUE;
            VERIFICA(travou && cod == RELATORIO_ERRO_ESCRITA && arquivoIgual("build/teste_s1.html", "ANTIGO\n") &&
                     tmpCompleto && memVivos == vivosS1,
                     "S1: substituicao falha: relatorio anterior preservado, _ESCRITA; so o .tmp proprio (em uso) resta");
            remove("build/teste_s1.html.tmp");
        }
#endif
        liberarDados(&d); destruirProjeto(p);
    }

    /* ================================================================ */
    secao("mesmo arquivo: caminhos relativos, absolutos e aliases");
    {
        gravarTexto("build/teste_mesmo.txt", "A ; a ; 1 ;\n");
        VERIFICA(mesmoArquivoRelatorio("build/teste_mesmo.txt", "build/teste_mesmo.txt") == 1, "mesmo texto");
        VERIFICA(mesmoArquivoRelatorio("build/teste_mesmo.txt", "./build/../build/teste_mesmo.txt") == 1, "com . e ..");
#ifdef _WIN32
        VERIFICA(mesmoArquivoRelatorio("build/teste_mesmo.txt", "BUILD\\TESTE_MESMO.TXT") == 1, "maiusculas e barra invertida (Windows)");
        {
            char absoluto[1024];
            DWORD n = GetFullPathNameA("build/teste_mesmo.txt", sizeof absoluto, absoluto, NULL);
            VERIFICA(n > 0 && n < sizeof absoluto && mesmoArquivoRelatorio(absoluto, "build/teste_mesmo.txt") == 1, "caminho absoluto");
            remove("build/teste_mesmo_link.txt");
            if (CreateHardLinkA("build/teste_mesmo_link.txt", "build/teste_mesmo.txt", NULL))
                VERIFICA(mesmoArquivoRelatorio("build/teste_mesmo_link.txt", "build/teste_mesmo.txt") == 1, "link fisico (hard link)");
            else
                printf("      (link fisico nao suportado neste volume: verificacao omitida)\n");
        }
#endif
        VERIFICA(mesmoArquivoRelatorio("build/teste_mesmo.txt", "Testes/exemplo_enunciado.txt") == 0, "arquivos diferentes");
        VERIFICA(mesmoArquivoRelatorio("build/teste_mesmo.txt", "build/nao_existe.txt") == 0 &&
                 mesmoArquivoRelatorio(NULL, "x") == 0, "inexistente / NULL: 0");

        /* gravarRelatorioHTML recusa a entrada (e o .tmp sobre a entrada) */
        ResultadoLeitura rl;
        p = lerProjeto("build/teste_mesmo.txt", &rl, NULL);
        preparar(p, &d);
        cod = gravarRelatorioHTML("./build/teste_mesmo.txt", "build/teste_mesmo.txt", p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        VERIFICA(cod == RELATORIO_ERRO_MESMO_ARQUIVO && arquivoIgual("build/teste_mesmo.txt", "A ; a ; 1 ;\n"),
                 "destino = entrada: recusado, entrada intacta");
        gravarTexto("build/teste_mesmo2.html.tmp", "A ; a ; 1 ;\n");
        cod = gravarRelatorioHTML("build/teste_mesmo2.html", "build/teste_mesmo2.html.tmp", p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
        VERIFICA(cod == RELATORIO_ERRO_MESMO_ARQUIVO && arquivoIgual("build/teste_mesmo2.html.tmp", "A ; a ; 1 ;\n"),
                 "temporario = entrada: recusado, entrada intacta");
        liberarDados(&d); destruirProjeto(p);
    }

    /* ================================================================ */
    secao("projetos grandes: ordenacao, Gantt e HTML (sem recursao)");
    {
        int tamanhos[] = {1000, 10000, 50000, 100000}, k, ok = 1;
        for (k = 0; k < 4; k++){
            p = projetoAleatorio(tamanhos[k], 3);
            double t0 = agoraSegundos();
            ok = preparar(p, &d);
            double t1 = agoraSegundos();
            ok = ok && ordemConfere(p, &d);
            printf("      %6d tarefas, %6d dependencias: Kahn+CPM+contagem+ordenacao %.3f s (-O0, verificador)\n",
                   tamanhos[k], quantidadeDependencias(p), t1 - t0);
            liberarDados(&d); destruirProjeto(p);
            if (!ok) break;
        }
        VERIFICA(ok, "1.000, 10.000, 50.000 e 100.000 tarefas aleatorias = referencia qsort");

        /* cadeia de 100.000 com INT_MAX: escala limitada, 100.000 linhas */
        {
            int n = 100000, i;
            char id[16], ant[16];
            p = criarProjeto();
            for (i = 0; i < n; i++){
                snprintf(id, sizeof id, "C%d", i);
                incluirTarefa(p, id, "cadeia", INT_MAX);
                if (i > 0){ snprintf(ant, sizeof ant, "C%d", i - 1); incluirDependencia(p, ant, id); }
            }
            VERIFICA(preparar(p, &d) && d.cpm.duracaoTotal == 214748364700000LL && ordemConfere(p, &d),
                     "cadeia de 100.000 x INT_MAX: T = 214.748.364.700.000, ordem = cadeia");
            f = fopen(SAIDA_TESTE, "wb");
            double t0 = agoraSegundos();
            cod = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
            double t1 = agoraSegundos();
            fclose(f);
            long tam;
            char *texto = lerArquivo(SAIDA_TESTE, &tam);
            long linhas = contarOcorrencias(texto, "CRITICA\n");
            int maxLargura = 0;
            char *q = texto, *fim;
            while ((fim = strchr(q, '\n')) != NULL){ if (fim - q > maxLargura) maxLargura = (int) (fim - q); q = fim + 1; }
            VERIFICA(cod == RELATORIO_SUCESSO && linhas == n && maxLargura <= 120,
                     "Gantt texto: 100.000 linhas, nenhuma com mais de 120 caracteres (escala limitada)");
            VERIFICA(strstr(texto, "C0      ##") == texto + (strstr(texto, "C0      ##") - texto) &&
                     strstr(texto, "C99999  ") != NULL, "primeira e ultima tarefas presentes");
            printf("      Gantt texto 100.000 tarefas: %.3f s, %ld bytes\n", t1 - t0, tam);
            free(texto);
            t0 = agoraSegundos();
            cod = gravarRelatorioHTML("build/teste_cadeia100k.html", NULL, p, &d.ord, &d.cpm, &d.ordem, &d.contagem, &listados);
            t1 = agoraSegundos();
            texto = lerArquivo("build/teste_cadeia100k.html", &tam);
            VERIFICA(cod == RELATORIO_SUCESSO && texto != NULL && contarOcorrencias(texto, "<g><title>") == n &&
                     contarOcorrencias(texto, "<svg xmlns=") == n / GANTT_SVG_TAREFAS_POR_BLOCO &&
                     strstr(texto, "Tarefas 99501 a 100000 de 100000 (mesma escala).") != NULL &&
                     contarOcorrencias(texto, "<li>") == 1,
                     "HTML: 100.000 tarefas em 200 blocos SVG de 500 (nenhuma omitida); 1 caminho de 100.000");
            printf("      HTML 100.000 tarefas: %.3f s, %ld bytes (-O0, verificador)\n", t1 - t0, tam);
            free(texto);
            remove("build/teste_cadeia100k.html");
            liberarDados(&d); destruirProjeto(p);
        }

        /* projeto gerado de 100.000 tarefas e ~300.000 dependencias */
        {
            ResultadoLeitura rl;
            p = lerProjeto("build/projeto_100000.txt", &rl, NULL);
            VERIFICA(p != NULL && quantidadeDependencias(p) > 290000, "build/projeto_100000.txt lido (~300.000 arestas)");
            if (p != NULL){
                double t0 = agoraSegundos();
                int okp = preparar(p, &d);
                double t1 = agoraSegundos();
                VERIFICA(okp && ordemConfere(p, &d), "ordem por ES = referencia qsort");
                printf("      projeto_100000: Kahn+CPM+contagem+ordenacao %.3f s (-O0)\n", t1 - t0);
                f = fopen(SAIDA_TESTE, "wb");
                cod = mostrarRelatorio(p, &d.ord, &d.cpm, &d.ordem, &d.contagem, f, &listados);
                int cg = mostrarGanttTexto(p, &d.cpm, &d.ordem, f);
                fclose(f);
                VERIFICA(cod == RELATORIO_SUCESSO && cg == RELATORIO_SUCESSO, "relatorio em texto e Gantt de 100.000 tarefas");
                liberarDados(&d); destruirProjeto(p);
            }
        }
    }

    /* ================================================================ */
    secao("integracao com o ProjetoApp");
    {
        int s;
        char *texto;
        s = executarApp("Testes/exemplo_enunciado.txt", "build/app_rel_padrao.txt");
        VERIFICA(s == 0 && arquivoIgual("build/app_rel_padrao.txt", PREAMBULO_EXEMPLO RELATORIO_EXEMPLO),
                 "padrao: saida completa = preambulo + relatorio definitivo");
        s = executarApp("Testes/exemplo_enunciado.txt --gantt", "build/app_rel_gantt.txt");
        VERIFICA(s == 0 && arquivoIgual("build/app_rel_gantt.txt", PREAMBULO_EXEMPLO RELATORIO_EXEMPLO "\n" GANTT_EXEMPLO),
                 "--gantt: relatorio + Gantt em texto, saida completa");
        remove("build/app_rel.html");
        s = executarApp("Testes/exemplo_enunciado.txt --html build/app_rel.html", "build/app_rel_html.txt");
        texto = lerArquivo("build/app_rel_html.txt", NULL);
        VERIFICA(s == 0 && texto != NULL &&
                 strstr(texto, PREAMBULO_EXEMPLO "Duracao total: 11 unidades de tempo\nTarefas criticas: 4\nTarefas nao criticas: 2\n"
                               "Caminhos criticos: 1\n\nRelatorio HTML gerado: build/app_rel.html\n") == texto &&
                 strstr(texto, "Caminho 1:") == NULL && strstr(texto, "Tarefa   ES") == NULL,
                 "--html: console com totais e confirmacao, sem tabela nem caminhos");
        free(texto);
        texto = lerArquivo("build/app_rel.html", NULL);
        VERIFICA(texto != NULL && strstr(texto, "<li>A &rarr; C &rarr; E &rarr; F</li>") &&
                 strstr(texto, "<title>Relat&oacute;rio CPM - Testes/exemplo_enunciado.txt</title>") &&
                 contarOcorrencias(texto, "<tr class=\"c\">") == 4 && contarOcorrencias(texto, "<g><title>") == 6 &&
                 strstr(texto, "<rect class=\"c\" x=\"180\" y=\"41\" width=\"272\" height=\"14\"/>") /* A: 3000/11 = 272 */ &&
                 strstr(texto, "<rect class=\"f\" x=\"361\" y=\"65\" width=\"273\" height=\"14\"/>") /* folga B [2,5): 454 - 181 */ &&
                 !existeArquivo("build/app_rel.html.tmp"), "--html: arquivo com caminho, 4 criticas, 6 barras e folgas nas coordenadas");
        free(texto);

        s = executarApp("Testes/exemplo_enunciado.txt --resumo", "build/app_rel_resumo.txt");
        texto = lerArquivo("build/app_rel_resumo.txt", NULL);
        VERIFICA(s == 0 && texto != NULL && strstr(texto, "Caminhos criticos (contados, nao listados): 1\n") &&
                 strstr(texto, "RELATORIO") == NULL && strstr(texto, "DIAGRAMA") == NULL && strstr(texto, "Caminho 1") == NULL &&
                 strstr(texto, "Resultado CPM (resumo):\n\nDuracao total: 11 unidades de tempo\n") != NULL,
                 "--resumo inalterado: sem tabela, sem Gantt, sem enumeracao");
        free(texto);

        /* argumentos */
        const char *invalidos[] = {"", "Testes/exemplo_enunciado.txt --html", "Testes/exemplo_enunciado.txt --gantt --gantt",
                                   "Testes/exemplo_enunciado.txt --resumo --gantt", "Testes/exemplo_enunciado.txt --gantt --html x.html",
                                   "Testes/exemplo_enunciado.txt --html --gantt", "Testes/exemplo_enunciado.txt --html a.html b.html",
                                   "Testes/exemplo_enunciado.txt --xyz", "Testes/exemplo_enunciado.txt --GANTT",
                                   "Testes/exemplo_enunciado.txt --html \"\"", "Testes/exemplo_enunciado.txt --resumo --resumo"};
        int i, okArgs = 1;
        for (i = 0; i < 11; i++){
            s = executarApp(invalidos[i], "build/app_rel_uso.txt");
            if (s != 2 || !arquivoContem("build/app_rel_uso.txt", "Uso: ProjetoApp")){ okArgs = 0; printf("      falhou: [%s] -> %d\n", invalidos[i], s); }
        }
        VERIFICA(okArgs, "11 combinacoes invalidas (desconhecida, repetida, duas opcoes, --html sem arquivo): saida 2");

        /* saida invalida / sobre a entrada */
        s = executarApp("Testes/exemplo_enunciado.txt --html build/nao_existe_dir/r.html", "build/app_rel_dir.txt");
        VERIFICA(s == 6 && arquivoContem("build/app_rel_dir.txt", "O relatorio HTML NAO foi gerado") &&
                 !existeArquivo("build/nao_existe_dir/r.html"), "caminho de saida invalido: 6, nada gerado");
        gravarTexto("build/app_entrada.txt", "A ; a ; 2 ;\nB ; b ; 1 ; A\n");
        char *original = lerArquivo("build/app_entrada.txt", NULL);
        const char *sobre[] = {"build/app_entrada.txt --html build/app_entrada.txt",
                               "build/app_entrada.txt --html ./build/../build/APP_ENTRADA.TXT",
                               "./build/app_entrada.txt --html build\\app_entrada.txt"};
        int okSobre = 1;
        for (i = 0; i < 3; i++){
            s = executarApp(sobre[i], "build/app_rel_sobre.txt");
            if (s != 2 || !arquivoIgual("build/app_entrada.txt", original) ||
                !arquivoContem("build/app_rel_sobre.txt", "e o proprio arquivo de entrada")) okSobre = 0;
        }
        VERIFICA(okSobre, "--html sobre a entrada (mesmo caminho, alias, barra invertida): 2, entrada intacta");
        gravarTexto("build/app_entrada2.html.tmp", "A ; a ; 2 ;\n");
        s = executarApp("build/app_entrada2.html.tmp --html build/app_entrada2.html", "build/app_rel_sobre.txt");
        VERIFICA(s == 2 && arquivoIgual("build/app_entrada2.html.tmp", "A ; a ; 2 ;\n"), "temporario sobre a entrada: 2, entrada intacta");
        /* Fase 9B, A1: cenario da auditoria pelo app */
        {
            char *entradaA1 = lerArquivo("Testes/exemplo_enunciado.txt", NULL);
            gravarTexto("build/app_a1.html", "RELATORIO ANTERIOR\n");
            gravarTexto("build/app_a1.html.tmp", "dados do usuario\n");
            s = executarApp("Testes/exemplo_enunciado.txt --html build/app_a1.html", "build/app_rel_a1.txt");
            VERIFICA(s == 6 && arquivoIgual("build/app_a1.html.tmp", "dados do usuario\n") &&
                     arquivoIgual("build/app_a1.html", "RELATORIO ANTERIOR\n") &&
                     entradaA1 != NULL && arquivoIgual("Testes/exemplo_enunciado.txt", entradaA1) &&
                     arquivoContem("build/app_rel_a1.txt", "\"build/app_a1.html.tmp\" ja existe") &&
                     arquivoContem("build/app_rel_a1.txt", "nenhum arquivo foi alterado"),
                     "A1 (app): .tmp preexistente -> 6 com motivo; .tmp, relatorio anterior e entrada intactos");
            remove("build/app_a1.html.tmp");
            s = executarApp("Testes/exemplo_enunciado.txt --html build/app_a1.html", "build/app_rel_a1.txt");
            VERIFICA(s == 0 && arquivoContem("build/app_a1.html", "Fim do relat&oacute;rio.") &&
                     !existeArquivo("build/app_a1.html.tmp"), "A1 (app): apos remover o .tmp: 0, relatorio gerado, sem .tmp");
            free(entradaA1);
        }
        /* Fase 9B, S1: substituicao impossivel (destino e um diretorio): mensagem fiel */
        s = executarApp("Testes/exemplo_enunciado.txt --html build", "build/app_rel_s1.txt");
        VERIFICA(s == 6 && !existeArquivo("build.tmp") &&
                 arquivoContem("build/app_rel_s1.txt", "um relatorio anterior com o mesmo nome nao foi alterado") &&
                 arquivoContem("build/app_rel_s1.txt", "Nenhum arquivo temporario foi mantido"),
                 "S1 (app): substituicao falha: 6, mensagem fiel, temporario removido");
#ifdef _WIN32
        remove("build/app_entrada_link.txt");
        if (CreateHardLinkA("build/app_entrada_link.txt", "build/app_entrada.txt", NULL)){
            s = executarApp("build/app_entrada.txt --html build/app_entrada_link.txt", "build/app_rel_sobre.txt");
            VERIFICA(s == 2 && arquivoIgual("build/app_entrada.txt", original), "--html sobre um link fisico da entrada: 2");
        }
#endif
        free(original);

        /* ciclo: 4, sem relatorio nem HTML */
        remove("build/app_ciclo.html");
        s = executarApp("Testes/Entradas/ciclo.txt --html build/app_ciclo.html", "build/app_rel_ciclo.txt");
        VERIFICA(s == 4 && !existeArquivo("build/app_ciclo.html") && !existeArquivo("build/app_ciclo.html.tmp"),
                 "ciclo com --html: 4, nenhum arquivo");
        s = executarApp("Testes/Entradas/ciclo.txt --gantt", "build/app_rel_ciclo.txt");
        VERIFICA(s == 4 && !arquivoContem("build/app_rel_ciclo.txt", "DIAGRAMA") && arquivoContem("build/app_rel_ciclo.txt", "Ciclo: C -> E -> C"),
                 "ciclo com --gantt: 4, sem Gantt");
        s = executarApp("Testes/Entradas/invalido_dependencia.txt --gantt", "build/app_rel_inv.txt");
        VERIFICA(s == 1, "arquivo invalido com --gantt: 1");

        /* erro de escrita (stdout somente leitura: falha so no descarregamento) */
        s = executarAppSaidaSomenteLeitura("Testes/exemplo_enunciado.txt --gantt", "build/app_rel_ro.txt");
        VERIFICA(s == 6 && arquivoContem("build/app_rel_ro.txt", "ficou INCOMPLETA"), "--gantt com saida ilegivel: 6");
        remove("build/app_ro.html");
        s = executarAppSaidaSomenteLeitura("Testes/exemplo_enunciado.txt --html build/app_ro.html", "build/app_rel_ro.txt");
        VERIFICA(s == 6, "--html com console ilegivel: 6 (confirmacao nao escrita)");
        s = executarAppSaidaSomenteLeitura("Testes/Entradas/ciclo.txt --gantt", "build/app_rel_ro.txt");
        VERIFICA(s == 4, "ciclo com saida ilegivel: 4 preservado");

        /* projeto realista pelo app */
        s = executarApp("Testes/Entradas/projeto_rastreamento.txt --gantt", "build/app_rel_rastreamento.txt");
        texto = lerArquivo("build/app_rel_rastreamento.txt", NULL);
        VERIFICA(s == 0 && texto != NULL && strstr(texto, "Ordenacao topologica:\n" "A -> B -> C -> D -> E -> F -> G -> J -> H -> I -> L -> K -> M -> O -> N -> P -> Q -> R\n") &&
                 strstr(texto, "K        13   16   19   22       6       Nao         3   Integracao do rastreador\n"
                               "L        14   18   14   18       0       Sim         4   Implementacao da API\n") &&
                 strstr(texto, "Caminho 1: A -> B -> E -> H -> L -> M -> N -> P -> Q -> R\nDuracao: 34\n") &&
                 strstr(texto, "Total de caminhos criticos: 1\n") &&
                 strstr(texto, "J             ======.....                  folga 5\n"),
                 "projeto realista: K antes de L na tabela, caminho critico, Gantt");
        free(texto);
    }

    /* ================================================================ */
    secao("memoria");
    VERIFICA(memVivos == vivosInicio, "nenhum bloco restante");
    VERIFICA(memErros == 0, "nenhuma liberacao invalida ou dupla");
    printf("      alocacoes %ld, liberacoes %ld\n", memAlocacoes, memLiberacoes);
    memLiberarTabela();
    return resumoTestes("testeRelatorio");
}
