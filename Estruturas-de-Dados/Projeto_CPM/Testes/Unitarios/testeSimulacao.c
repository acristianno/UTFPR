/* Testes da simulacao de atrasos - Fase 8, RF6. Modulo: Simulacao/
   (converterAtrasoSimulacao, validarSimulacao, simularAtraso,
   compararCaminhosCriticos, compararTarefasCriticas, mostrarSimulacao,
   liberarResultadoSimulacao) e ProjetoApp (--atraso ID k [--resumo]).

   Tipos de verificacao:
   - valores ESPERADOS calculados a mao (exemplo do PDF, projeto de
     rastreamento veicular, casos montados), inclusive o CONJUNTO de caminhos
     antes e depois (texto exato);
   - REFERENCIA independente (grafos pequenos): forca bruta sobre todos os
     caminhos fonte -> sumidouro, somando as duracoes antes e depois do
     atraso e ficando com os de soma maxima. Nao usa folgas, ES/EF,
     arestaCritica nem a comparacao estrutural; compara CONJUNTOS;
   - propriedade aumentoPrazo == max(0, atraso - folgaAnterior);
   - CPM simulado == calcularCPM independente com a duracao simulada;
   - integridade: assinaturas do projeto (inclusive duracoes), da ordenacao
     e do CPM original antes/depois; duracao restaurada em TODA saida;
   - memoria: falha forcada em cada alocacao (simularAtraso e
     mostrarSimulacao), nada restante; erros de escrita, inclusive
     injetado SO durante a listagem "depois" (duracao simulada ativa).

   Executar a partir de Projeto_CPM/ (usa Testes/... e build/...). */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L         /* open, dup2, fileno (Linux, Fase 9) */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */

/* ------------------------------------------------------------------
   Observador de alocacoes (SO neste teste; nada muda nas bibliotecas,
   nos modulos nem no ContadorMemoria): permite injetar um erro de
   escrita EXATAMENTE durante a listagem dos caminhos "depois", quando a
   duracao simulada esta ativa. Na primeira alocacao feita com a duracao
   simulada ativa (a 1a alocacao de mostrarCaminhosCriticos para o cenario
   simulado), o descritor do FILE de saida e trocado (dup2) por um
   descritor somente leitura: tudo o que estiver no buffer e tudo o que for
   escrito depois falha, como na saida 1<arquivo do app. A listagem "antes"
   ja foi descarregada (fflush) e fica intacta no arquivo.
   ------------------------------------------------------------------ */
int        *obsDuracao = NULL;          /* &tarefa->duracao              */
int         obsSimulada = 0;
FILE       *obsSaida = NULL;            /* NULL = observador desarmado   */
const char *obsSomenteLeitura = NULL;
int         obsDisparos = 0, obsTrocou = 0;

int trocarDescritorSomenteLeitura(FILE *f, const char *caminho){
    int ro, ok;
#ifdef _WIN32
    ro = _open(caminho, _O_RDONLY | _O_BINARY);
    if (ro < 0) return 0;
    ok = _dup2(ro, _fileno(f)) == 0;
    _close(ro);
#else
    ro = open(caminho, O_RDONLY);
    if (ro < 0) return 0;
    ok = dup2(ro, fileno(f)) >= 0;
    close(ro);
#endif
    return ok;
}
void *mallocObservado(size_t tamanho){
    if (obsSaida != NULL && obsDuracao != NULL && *obsDuracao == obsSimulada && obsDisparos == 0){
        obsDisparos++;
        obsTrocou = trocarDescritorSomenteLeitura(obsSaida, obsSomenteLeitura);
    }
    return memMalloc(tamanho);
}
#undef malloc
#define malloc(tamanho) mallocObservado(tamanho)

#include "../Apoio/Verificacao.h"
#include "../../Simulacao/Simulacao.h"  /* traz o CPM, o Projeto e o grafo */

/* ================================================================== */
/* montagem de projetos                                                */
/* ================================================================== */
/* tarefas "A:3,B:2"; dependencias "A>C,A>D" (aresta A -> C: C depende de A) */
pDProjeto montarProjeto(const char *tarefas, const char *dependencias){
    char tmp[4096];
    char *p;
    pDProjeto projeto = criarProjeto();
    if (projeto == NULL) return NULL;
    if (tarefas != NULL && tarefas[0] != '\0'){
        strcpy(tmp, tarefas);
        for (p = strtok(tmp, ","); p != NULL; p = strtok(NULL, ",")){
            char *dois = strchr(p, ':');
            *dois = '\0';
            if (incluirTarefa(projeto, p, "descricao", (int) strtol(dois + 1, NULL, 10)) != PROJETO_SUCESSO){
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

#define EXEMPLO_TAREFAS "A:3,B:2,C:4,D:2,E:3,F:1"
#define EXEMPLO_DEPS    "A>C,A>D,B>D,C>E,D>E,E>F"

int tarefa(pDProjeto p, const char *id, int d){ return incluirTarefa(p, id, "t", d) == PROJETO_SUCESSO; }
int dep(pDProjeto p, const char *a, const char *b){ return incluirDependencia(p, a, b) == PROJETO_SUCESSO; }
pTarefa tarefaDe(pDProjeto p, const char *id){ return buscarTarefa(p, id); }

/* escada com prefixo: P0 -> {PA0,PB0} -> P1 -> ... -> Pk (todas duracao d;
   a primeira com duracao d0). 2^k caminhos de 2k+1 tarefas. */
int incluirEscada(pDProjeto p, const char *pre, int k, int d0, int d){
    char a[32], b[32], x[32], y[32];
    int i, ok = 1;
    for (i = 0; i <= k && ok; i++){
        snprintf(a, sizeof a, "%s%d", pre, i); ok = tarefa(p, a, i == 0 ? d0 : d);
        if (i < k){
            snprintf(a, sizeof a, "%sA%d", pre, i); ok = ok && tarefa(p, a, d);
            snprintf(a, sizeof a, "%sB%d", pre, i); ok = ok && tarefa(p, a, d);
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
    if (p == NULL || !incluirEscada(p, "X", k, 1, 1)){ destruirProjeto(p); return NULL; }
    return p;
}
/* S(0) -> P0 e S -> Q0; Pk -> T(0) e Qk -> T. Escada P com P0 = 1 (comprimento
   2k+1), escada Q com Q0 = 0 (comprimento 2k): so P e critica (2^k caminhos). */
pDProjeto projetoDuasEscadas(int k){
    char pk[32], qk[32];
    pDProjeto p = criarProjeto();
    int ok = p != NULL && tarefa(p, "S", 0) && tarefa(p, "T", 0) &&
             incluirEscada(p, "P", k, 1, 1) && incluirEscada(p, "Q", k, 0, 1);
    snprintf(pk, sizeof pk, "P%d", k); snprintf(qk, sizeof qk, "Q%d", k);
    ok = ok && dep(p, "S", "P0") && dep(p, "S", "Q0") && dep(p, pk, "T") && dep(p, qk, "T");
    if (!ok){ destruirProjeto(p); return NULL; }
    return p;
}
pDProjeto projetoCadeia(int n, int d){
    pDProjeto p = criarProjeto();
    char id[32], ant[32];
    int i;
    for (i = 0; i < n; i++){
        snprintf(id, sizeof id, "T%d", i);
        if (!tarefa(p, id, d)){ destruirProjeto(p); return NULL; }
    }
    for (i = 1; i < n; i++){
        snprintf(ant, sizeof ant, "T%d", i - 1);
        snprintf(id, sizeof id, "T%d", i);
        if (!dep(p, ant, id)){ destruirProjeto(p); return NULL; }
    }
    return p;
}

int bitsULL(void){
    int b = 0;
    unsigned long long x;
    for (x = ULLONG_MAX; x != 0; x >>= 1) b++;
    return b;
}

/* Kahn + CPM original; 1 se tudo deu certo */
int preparar(pDProjeto p, pResultadoOrdenacao ord, pResultadoCPM cpm){
    iniciarResultadoCPM(cpm);
    if (p == NULL || ordenacaoTopologica(p->grafo, ord) != GRAFO_SUCESSO) return 0;
    return calcularCPM(p, ord, cpm) == CPM_SUCESSO;
}
void liberarTudo(pDProjeto p, pResultadoOrdenacao ord, pResultadoCPM cpm){
    liberarResultadoCPM(cpm);
    liberarResultadoOrdenacao(ord);
    destruirProjeto(p);
}

/* ================================================================== */
/* assinaturas (preservacao)                                           */
/* ================================================================== */
#define MISTURA(x) do { h ^= (unsigned long long) (x); h *= 1099511628211ULL; } while (0)
unsigned long long assinaturaProjeto(pDProjeto p){
    unsigned long long h = 1469598103934665603ULL;
    pNoh nv, na;
    const char *c;
    MISTURA(p->grafo->listaVertices->quantidade);
    MISTURA(p->grafo->quantidadeArestas);
    for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        pTarefa  t = (pTarefa) v->id;
        MISTURA((uintptr_t) nv); MISTURA((uintptr_t) v); MISTURA((uintptr_t) t);
        MISTURA(v->indice); MISTURA(v->grau); MISTURA(v->grauEntrada);
        MISTURA((uintptr_t) t->id); MISTURA((uintptr_t) t->descricao);
        MISTURA(t->duracao); MISTURA(t->duracaoOriginal);
        for (c = t->id; *c; c++) MISTURA(*c);
        for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox){ MISTURA((uintptr_t) na); MISTURA((uintptr_t) na->info); }
        for (na = v->listaPredecessores->primeiro; na != NULL; na = na->prox){ MISTURA((uintptr_t) na); MISTURA((uintptr_t) na->info); }
    }
    return h;
}
unsigned long long assinaturaOrdenacao(const ResultadoOrdenacao *o){
    unsigned long long h = 1469598103934665603ULL;
    int i;
    MISTURA((uintptr_t) o->ordem); MISTURA((uintptr_t) o->ciclo);
    MISTURA(o->quantidadeOrdenada); MISTURA(o->quantidadeVertices); MISTURA(o->quantidadeCiclo);
    for (i = 0; i < o->quantidadeOrdenada; i++) MISTURA((uintptr_t) o->ordem[i]);
    return h;
}
unsigned long long assinaturaCPM(const ResultadoCPM *r){
    unsigned long long h = 1469598103934665603ULL;
    int i;
    MISTURA((uintptr_t) r->tempos); MISTURA(r->quantidadeTarefas); MISTURA(r->duracaoTotal);
    for (i = 0; i < r->quantidadeTarefas; i++){
        MISTURA(r->tempos[i].ES); MISTURA(r->tempos[i].EF); MISTURA(r->tempos[i].LS);
        MISTURA(r->tempos[i].LF); MISTURA(r->tempos[i].folga);
    }
    return h;
}
int temposIguais(const ResultadoCPM *a, const ResultadoCPM *b){
    int i;
    if (a->quantidadeTarefas != b->quantidadeTarefas || a->duracaoTotal != b->duracaoTotal) return 0;
    for (i = 0; i < a->quantidadeTarefas; i++)
        if (a->tempos[i].ES != b->tempos[i].ES || a->tempos[i].EF != b->tempos[i].EF ||
            a->tempos[i].LS != b->tempos[i].LS || a->tempos[i].LF != b->tempos[i].LF ||
            a->tempos[i].folga != b->tempos[i].folga) return 0;
    return 1;
}
int simulacaoVazia(const ResultadoSimulacao *s){
    return s->vertice == NULL && s->cpmSimulado.tempos == NULL && s->cpmSimulado.quantidadeTarefas == 0 &&
           s->prazoAnterior == 0 && s->prazoSimulado == 0 && s->aumentoPrazo == 0 && s->caminhosMudaram == 0 &&
           s->caminhosAntes.quantidade == 0 && s->caminhosDepois.quantidade == 0 && s->criticas.antes == 0;
}
long long maxLL(long long a, long long b){ return a > b ? a : b; }

/* ================================================================== */
/* conjuntos de caminhos como texto ("A>C>E>F", ordenados)             */
/* ================================================================== */
typedef struct { char **t; long n, cap; } Textos;
int comparaTexto(const void *a, const void *b){ return strcmp(*(char *const *) a, *(char *const *) b); }

char *textoCaminho(pVertice const *cam, int n){
    size_t tam = 1;
    int i;
    for (i = 0; i < n; i++) tam += strlen(((pTarefa) cam[i]->id)->id) + 1;
    char *s = malloc(tam);
    s[0] = '\0';
    for (i = 0; i < n; i++){
        if (i > 0) strcat(s, ">");
        strcat(s, ((pTarefa) cam[i]->id)->id);
    }
    return s;
}
int coletarTexto(pVertice const *cam, int n, void *ctx){
    Textos *t = (Textos *) ctx;
    if (t->n >= t->cap) return CPM_CAMINHO_ERRO;
    t->t[t->n++] = textoCaminho(cam, n);
    return CPM_CAMINHO_CONTINUAR;
}
void iniciarTextos(Textos *t, long cap){ t->t = malloc(sizeof(char *) * (size_t) cap); t->n = 0; t->cap = cap; }
void liberarTextos(Textos *t){ long i; for (i = 0; i < t->n; i++) free(t->t[i]); free(t->t); t->t = NULL; t->n = 0; }
/* juntos e ordenados, separados por '|' (buffer estatico) */
const char *juntarTextos(Textos *t){
    static char buf[1 << 14];
    long i;
    qsort(t->t, (size_t) t->n, sizeof(char *), comparaTexto);
    buf[0] = '\0';
    for (i = 0; i < t->n; i++){
        if (i > 0) strcat(buf, "|");
        strcat(buf, t->t[i]);
    }
    return buf;
}
/* caminhos de um CPM (a duracao ativa deve corresponder a ele) */
int enumerarTextos(pDProjeto p, const ResultadoOrdenacao *o, const ResultadoCPM *cpm, Textos *t, long cap){
    iniciarTextos(t, cap);
    return enumerarCaminhosCriticos(p, o, cpm, coletarTexto, t, NULL);
}
/* caminhos DEPOIS: reativa a duracao simulada so durante a enumeracao */
int enumerarTextosDepois(pDProjeto p, const ResultadoOrdenacao *o, const ResultadoSimulacao *s, Textos *t, long cap){
    pTarefa tf = (pTarefa) s->vertice->id;
    int cod;
    tf->duracao = s->duracaoSimulada;
    cod = enumerarTextos(p, o, &s->cpmSimulado, t, cap);
    tf->duracao = s->duracaoAnterior;
    return cod;
}

/* ================================================================== */
/* referencia independente (forca bruta; so grafos pequenos, V <= 64)  */
/* ================================================================== */
#define REF_CAP 20000
typedef struct {
    pVertice            pilha[64];
    char              **textos;
    long long          *antes, *depois;
    unsigned long long *mascaras;
    long                n;
    int                 indiceAtrasada, atraso;
} RefSim;
typedef struct {
    long long          maiorAntes, maiorDepois;
    Textos             conjAntes, conjDepois;
    unsigned long long critAntes, critDepois;   /* vertices em algum caminho maximo */
    int                mudou;
} RefResultado;

/* todos os caminhos de v ate um sumidouro (recursao: so testes pequenos) */
void refVisitar(RefSim *r, pVertice v, int prof, long long soma, unsigned long long mascara){
    pNoh na;
    r->pilha[prof] = v;
    soma += ((pTarefa) v->id)->duracao;
    mascara |= 1ULL << v->indice;
    if (v->listaAdjacencias->primeiro == NULL){
        if (r->n < REF_CAP){
            int contem = (int) ((mascara >> r->indiceAtrasada) & 1ULL);
            r->textos[r->n]   = textoCaminho((pVertice const *) r->pilha, prof + 1);
            r->antes[r->n]    = soma;
            r->depois[r->n]   = soma + (contem ? r->atraso : 0);
            r->mascaras[r->n] = mascara;
            r->n++;
        }
        return;
    }
    for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox)
        refVisitar(r, (pVertice) na->info, prof + 1, soma, mascara);
}
/* soma(caminho) depois = soma antes + atraso se o caminho contem a tarefa:
   o projeto NAO e alterado pela referencia */
void referenciaSimulacao(pDProjeto p, pVertice atrasada, int atraso, RefResultado *res){
    RefSim r;
    pNoh nv;
    long i;
    r.textos = malloc(sizeof(char *) * REF_CAP);
    r.antes = malloc(sizeof(long long) * REF_CAP);
    r.depois = malloc(sizeof(long long) * REF_CAP);
    r.mascaras = malloc(sizeof(unsigned long long) * REF_CAP);
    r.n = 0; r.indiceAtrasada = atrasada->indice; r.atraso = atraso;
    for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        if (v->listaPredecessores->primeiro == NULL) refVisitar(&r, v, 0, 0, 0);
    }
    res->maiorAntes = res->maiorDepois = 0;
    for (i = 0; i < r.n; i++){
        res->maiorAntes = maxLL(res->maiorAntes, r.antes[i]);
        res->maiorDepois = maxLL(res->maiorDepois, r.depois[i]);
    }
    iniciarTextos(&res->conjAntes, REF_CAP); iniciarTextos(&res->conjDepois, REF_CAP);
    res->critAntes = res->critDepois = 0;
    for (i = 0; i < r.n; i++){
        if (r.antes[i] == res->maiorAntes){
            res->conjAntes.t[res->conjAntes.n++] = r.textos[i];
            res->critAntes |= r.mascaras[i];
        }
        if (r.depois[i] == res->maiorDepois){
            size_t tam = strlen(r.textos[i]) + 1;
            char *c = malloc(tam);
            memcpy(c, r.textos[i], tam);
            res->conjDepois.t[res->conjDepois.n++] = c;
            res->critDepois |= r.mascaras[i];
        }
        if (r.antes[i] != res->maiorAntes) free(r.textos[i]);
    }
    qsort(res->conjAntes.t, (size_t) res->conjAntes.n, sizeof(char *), comparaTexto);
    qsort(res->conjDepois.t, (size_t) res->conjDepois.n, sizeof(char *), comparaTexto);
    res->mudou = res->conjAntes.n != res->conjDepois.n;
    for (i = 0; !res->mudou && i < res->conjAntes.n; i++)
        if (strcmp(res->conjAntes.t[i], res->conjDepois.t[i]) != 0) res->mudou = 1;
    free(r.textos); free(r.antes); free(r.depois); free(r.mascaras);
}
void liberarReferencia(RefResultado *res){ liberarTextos(&res->conjAntes); liberarTextos(&res->conjDepois); }
int contarBits(unsigned long long x){ int n = 0; while (x){ n += (int) (x & 1ULL); x >>= 1; } return n; }
/* 1 se os textos (ja ordenados) coincidem */
int textosIguais(Textos *a, Textos *b){
    long i;
    if (a->n != b->n) return 0;
    for (i = 0; i < a->n; i++) if (strcmp(a->t[i], b->t[i]) != 0) return 0;
    return 1;
}

/* ================================================================== */
/* caso completo                                                        */
/* ================================================================== */
long casosReferencia = 0, caminhosReferencia = 0;

/* Simula id + k e confere: codigo, prazo, mudanca, conjuntos esperados
   (NULL = nao compara com texto fixo), propriedade do aumento, CPM simulado
   == recalculo independente, contagens == enumeracoes, referencia por forca
   bruta (se V <= 12), duracao restaurada e assinaturas preservadas.
   prazoEsperado < 0 / mudouEsperado < 0: nao compara. Devolve 1 se ok. */
int conferirSimulacao(pDProjeto p, const char *id, int k, long long prazoEsperado, int mudouEsperado,
                      const char *antesEsperado, const char *depoisEsperado, const char *nome){
    ResultadoOrdenacao ord;
    ResultadoCPM cpm, recalculo;
    ResultadoSimulacao sim;
    Textos ta, td;
    char d[240];
    int ok = 1, cod, V;
    long falhasAntes = verifTotalFalhas;

    if (!preparar(p, &ord, &cpm)){
        snprintf(d, sizeof d, "%s: projeto montado, Kahn e CPM", nome);
        VERIFICA(0, d);
        destruirProjeto(p);
        return 0;
    }
    V = quantidadeTarefas(p);
    pVertice v = buscarVerticeTarefa(p, id);
    pTarefa  t = (pTarefa) v->id;
    int duracaoAntes = t->duracao, original = t->duracaoOriginal;
    long long folgaAntes = cpm.tempos[v->indice].folga;
    unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord), ac = assinaturaCPM(&cpm);

    cod = simularAtraso(p, &ord, &cpm, id, k, &sim);
    snprintf(d, sizeof d, "%s: simularAtraso devolve SUCESSO", nome);
    VERIFICA(cod == SIMULACAO_SUCESSO, d);
    if (cod != SIMULACAO_SUCESSO){ liberarTudo(p, &ord, &cpm); return 0; }

    snprintf(d, sizeof d, "%s: duracao restaurada (%d), original intacta, projeto/ordenacao/CPM preservados", nome, duracaoAntes);
    VERIFICA(t->duracao == duracaoAntes && t->duracaoOriginal == original && assinaturaProjeto(p) == ap &&
             assinaturaOrdenacao(&ord) == ao && assinaturaCPM(&cpm) == ac, d);
    snprintf(d, sizeof d, "%s: campos (vertice, duracoes, prazos, aumento = simulado - anterior)", nome);
    VERIFICA(sim.vertice == v && sim.duracaoAnterior == duracaoAntes && sim.atraso == k &&
             sim.duracaoSimulada == duracaoAntes + k && sim.prazoAnterior == cpm.duracaoTotal &&
             sim.prazoSimulado == sim.cpmSimulado.duracaoTotal &&
             sim.aumentoPrazo == sim.prazoSimulado - sim.prazoAnterior && sim.cpmSimulado.tempos != cpm.tempos, d);
    snprintf(d, sizeof d, "%s: aumento == max(0, atraso - folga anterior) = max(0, %d - %lld)", nome, k, folgaAntes);
    VERIFICA(sim.aumentoPrazo == maxLL(0, (long long) k - folgaAntes), d);
    if (prazoEsperado >= 0){
        snprintf(d, sizeof d, "%s: prazo %lld (obtido %lld)", nome, prazoEsperado, sim.prazoSimulado);
        VERIFICA(sim.prazoSimulado == prazoEsperado, d);
    }
    if (mudouEsperado >= 0){
        snprintf(d, sizeof d, "%s: caminhos mudaram = %d", nome, mudouEsperado);
        VERIFICA(sim.caminhosMudaram == mudouEsperado, d);
    }

    /* CPM simulado == calcularCPM independente com a duracao simulada */
    t->duracao = duracaoAntes + k;
    cod = calcularCPM(p, &ord, &recalculo);
    t->duracao = duracaoAntes;
    snprintf(d, sizeof d, "%s: CPM simulado identico a um recalculo independente", nome);
    VERIFICA(cod == CPM_SUCESSO && temposIguais(&recalculo, &sim.cpmSimulado), d);
    liberarResultadoCPM(&recalculo);

    /* conjuntos enumerados, contagens e comparacao estrutural */
    int ca = enumerarTextos(p, &ord, &cpm, &ta, 20000);
    int cd = enumerarTextosDepois(p, &ord, &sim, &td, 20000);
    snprintf(d, sizeof d, "%s: contagens antes/depois == caminhos enumerados", nome);
    VERIFICA(ca == CPM_SUCESSO && cd == CPM_SUCESSO && !sim.caminhosAntes.overflow && !sim.caminhosDepois.overflow &&
             (long) sim.caminhosAntes.quantidade == ta.n && (long) sim.caminhosDepois.quantidade == td.n, d);
    qsort(ta.t, (size_t) ta.n, sizeof(char *), comparaTexto);
    qsort(td.t, (size_t) td.n, sizeof(char *), comparaTexto);
    snprintf(d, sizeof d, "%s: comparacao estrutural == comparacao dos conjuntos enumerados", nome);
    VERIFICA(sim.caminhosMudaram == !textosIguais(&ta, &td), d);
    if (antesEsperado != NULL){
        snprintf(d, sizeof d, "%s: caminhos antes = {%s}", nome, antesEsperado);
        VERIFICA(strcmp(juntarTextos(&ta), antesEsperado) == 0, d);
    }
    if (depoisEsperado != NULL){
        snprintf(d, sizeof d, "%s: caminhos depois = {%s}", nome, depoisEsperado);
        VERIFICA(strcmp(juntarTextos(&td), depoisEsperado) == 0, d);
    }

    /* classificacao das tarefas */
    {
        int i, ant = 0, dep2 = 0, torn = 0, deix = 0;
        for (i = 0; i < V; i++){
            int a = cpm.tempos[i].folga == 0, b = sim.cpmSimulado.tempos[i].folga == 0;
            ant += a; dep2 += b; torn += !a && b; deix += a && !b;
        }
        snprintf(d, sizeof d, "%s: criticas antes/depois/tornaram/deixaram (contagem direta)", nome);
        VERIFICA(sim.criticas.antes == ant && sim.criticas.depois == dep2 && sim.criticas.tornaram == torn &&
                 sim.criticas.deixaram == deix && sim.criticas.mantidas == ant - deix, d);
    }

    /* referencia por forca bruta */
    if (V <= 12){
        RefResultado ref;
        referenciaSimulacao(p, v, k, &ref);
        snprintf(d, sizeof d, "%s: referencia (forca bruta): prazos, conjuntos, mudanca e criticas", nome);
        VERIFICA(ref.maiorAntes == sim.prazoAnterior && ref.maiorDepois == sim.prazoSimulado &&
                 textosIguais(&ref.conjAntes, &ta) && textosIguais(&ref.conjDepois, &td) &&
                 ref.mudou == sim.caminhosMudaram &&
                 contarBits(ref.critAntes) == sim.criticas.antes && contarBits(ref.critDepois) == sim.criticas.depois &&
                 contarBits(ref.critDepois & ~ref.critAntes) == sim.criticas.tornaram &&
                 contarBits(ref.critAntes & ~ref.critDepois) == sim.criticas.deixaram, d);
        casosReferencia++;
        caminhosReferencia += ref.conjAntes.n + ref.conjDepois.n;
        liberarReferencia(&ref);
    }
    liberarTextos(&ta); liberarTextos(&td);

    /* o planejamento continua utilizavel: CPM original ainda compativel */
    {
        ContagemCaminhos c;
        snprintf(d, sizeof d, "%s: planejamento original reutilizavel apos a simulacao", nome);
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpm, &c) == CPM_SUCESSO &&
                 c.quantidade == sim.caminhosAntes.quantidade, d);
    }

    liberarResultadoSimulacao(&sim);
    VERIFICA(simulacaoVazia(&sim), "resultado vazio apos liberar");
    liberarTudo(p, &ord, &cpm);
    ok = verifTotalFalhas == falhasAntes;
    return ok;
}

/* ================================================================== */
/* execucao do app                                                     */
/* ================================================================== */
int executarApp(const char *argumentos, const char *saida){
    char cmd[512];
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
    char cmd[512];
    FILE *f = fopen("build/saida_somente_leitura.txt", "wb");
    if (f != NULL){ fputs("x\n", f); fclose(f); }
#ifdef _WIN32
    snprintf(cmd, sizeof cmd, "build\\ProjetoApp.exe %s 1<build\\saida_somente_leitura.txt 2>%s", argumentos, erros);
    return system(cmd);
#else
    snprintf(cmd, sizeof cmd, "./build/ProjetoApp %s 1<build/saida_somente_leitura.txt 2>%s", argumentos, erros);
    int s = system(cmd);
    return (s >> 8) & 0xFF;
#endif
}
/* le o arquivo inteiro, sem '\r' (stdout em modo texto no Windows) */
char *lerArquivo(const char *caminho){
    FILE *f = fopen(caminho, "rb");
    long n, i, j = 0;
    char *buf;
    if (f == NULL) return NULL;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    buf = malloc((size_t) n + 1);
    n = (long) fread(buf, 1, (size_t) n, f);
    fclose(f);
    for (i = 0; i < n; i++) if (buf[i] != '\r') buf[j++] = buf[i];
    buf[j] = '\0';
    return buf;
}
int arquivoIgual(const char *caminho, const char *esperado){
    char *t = lerArquivo(caminho);
    int r = t != NULL && strcmp(t, esperado) == 0;
    if (t != NULL && !r) printf("      --- obtido em %s ---\n%s      ---\n", caminho, t);
    free(t);
    return r;
}
int arquivoContem(const char *caminho, const char *trecho){
    char *t = lerArquivo(caminho);
    int r = t != NULL && strstr(t, trecho) != NULL;
    free(t);
    return r;
}
long tamanhoArquivo(const char *caminho){
    FILE *f = fopen(caminho, "rb");
    long n;
    if (f == NULL) return -1;
    fseek(f, 0, SEEK_END); n = ftell(f); fclose(f);
    return n;
}
/* bytes do arquivo (sem tirar \r), para conferir que a entrada nao muda */
unsigned long long assinaturaArquivo(const char *caminho){
    unsigned long long h = 1469598103934665603ULL;
    FILE *f = fopen(caminho, "rb");
    int c;
    if (f == NULL) return 0;
    while ((c = getc(f)) != EOF) MISTURA(c);
    fclose(f);
    return h;
}

/* ================================================================== */
/* saidas esperadas                                                    */
/* ================================================================== */
#define LINHA "========================================\n"
const char *BLOCO_D3 =
    LINHA "          SIMULACAO DE ATRASO\n" LINHA "\n"
    "Tarefa: D - Instalacao da rede\n\n"
    "Duracao anterior: 2\nAtraso aplicado:  3\nNova duracao:     5\n\n"
    "Folga anterior:   2\nFolga simulada:   0\n\n"
    "IMPACTO NO PROJETO\n\n"
    "Prazo anterior: 11\nNovo prazo:     12\nAumento:        1\n\n"
    "Prazo final mudou: SIM\nCaminhos criticos mudaram: SIM\n\n"
    "TEMPOS ALTERADOS (antes -> depois): 5 de 6 tarefa(s)\n\n"
    "Tarefa   ES         EF         Folga\n"
    "B         0 -> 0     2 -> 2     3 -> 1\n"
    "C         3 -> 3     7 -> 7     0 -> 1\n"
    "D         3 -> 3     5 -> 8     2 -> 0\n"
    "E         7 -> 8    10 -> 11    0 -> 0\n"
    "F        10 -> 11   11 -> 12    0 -> 0\n\n"
    "CAMINHOS CRITICOS ANTES\n\nCaminho 1: A -> C -> E -> F\nDuracao: 11\n\nTotal: 1\n\n"
    "CAMINHOS CRITICOS DEPOIS\n\nCaminho 1: A -> D -> E -> F\nDuracao: 12\n\nTotal: 1\n\n"
    "MUDANCAS NAS TAREFAS CRITICAS\n\n"
    "Tarefas criticas antes:   4\nTarefas criticas depois:  4\n"
    "Tornaram-se criticas (1): D\nDeixaram de ser criticas (1): C\n\n"
    "Planejamento anterior preservado (duracao de D restaurada para 2).\n" LINHA;

const char *BLOCO_D2_RESUMO =
    LINHA "          SIMULACAO DE ATRASO\n" LINHA "\n"
    "Tarefa: D - Instalacao da rede\n\n"
    "Duracao anterior: 2\nAtraso aplicado:  2\nNova duracao:     4\n\n"
    "Folga anterior:   2\nFolga simulada:   0\n\n"
    "IMPACTO NO PROJETO\n\n"
    "Prazo anterior: 11\nNovo prazo:     11\nAumento:        0\n\n"
    "Prazo final mudou: NAO\nCaminhos criticos mudaram: SIM\n\n"
    "Tarefas com tempos alterados: 2 de 6\n\n"
    "CAMINHOS CRITICOS (contados, nao listados)\n\nAntes:  1\nDepois: 2\n\n"
    "MUDANCAS NAS TAREFAS CRITICAS\n\n"
    "Tarefas criticas antes:   4\nTarefas criticas depois:  5\n"
    "Tornaram-se criticas:     1\nDeixaram de ser criticas: 0\n\n"
    "Planejamento anterior preservado (duracao de D restaurada para 2).\n" LINHA;

const char *CABECALHO_EXEMPLO =
    "Projeto carregado com sucesso!\n\nTarefas: 6\nDependencias: 6\n\n"
    "Ordenacao topologica:\nA -> B -> C -> D -> E -> F\n\n"
    "Projeto viavel: nenhuma dependencia circular.\n\n";

#define CAM_RASTREIO   "A>B>E>H>L>M>N>P>Q>R"
#define CAM_RASTREIO_F "A>B>F>H>L>M>N>P>Q>R"

/* ================================================================== */
/* falhas de alocacao em cada posicao                                  */
/* ================================================================== */
/* simularAtraso: cada alocacao falha uma vez; devolve quantas existem */
long falhasSimulacao(pDProjeto p, const char *id, int k, const char *nome){
    ResultadoOrdenacao ord; ResultadoCPM cpm; ResultadoSimulacao sim;
    long n, pos, vivos;
    int ok = 1, comDuracaoAlterada = 0;
    char d[200];
    preparar(p, &ord, &cpm);
    pTarefa t = tarefaDe(p, id);
    int anterior = t->duracao;
    unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord), ac = assinaturaCPM(&cpm);
    vivos = memVivos;
    memIniciarCenario(0);
    simularAtraso(p, &ord, &cpm, id, k, &sim);
    n = memContador;
    liberarResultadoSimulacao(&sim);
    for (pos = 1; pos <= n; pos++){
        memIniciarCenario(pos);
        int cod = simularAtraso(p, &ord, &cpm, id, k, &sim);
        memIniciarCenario(0);
        if (cod != SIMULACAO_ERRO_MEMORIA || !simulacaoVazia(&sim) || t->duracao != anterior ||
            assinaturaProjeto(p) != ap || assinaturaOrdenacao(&ord) != ao || assinaturaCPM(&cpm) != ac ||
            memVivos != vivos){
            ok = 0;
            printf("      falha na posicao %ld: codigo %d, duracao %d, vivos %ld\n", pos, cod, t->duracao, memVivos - vivos);
        }
        if (pos >= 4) comDuracaoAlterada++;      /* posicoes 4..7: calcularCPM e contagem simulada */
        liberarResultadoSimulacao(&sim);
    }
    snprintf(d, sizeof d, "%s: %ld alocacoes; cada falha -> ERRO_MEMORIA, resultado vazio, duracao restaurada, nada restante", nome, n);
    VERIFICA(ok && n == 7, d);
    snprintf(d, sizeof d, "%s: %d falhas ocorreram com a duracao SIMULADA ativa (restauradas)", nome, comDuracaoAlterada);
    VERIFICA(comDuracaoAlterada == 4, d);
    liberarTudo(p, &ord, &cpm);
    return n;
}
/* mostrarSimulacao (modo completo): cada alocacao das duas listagens falha */
long falhasApresentacao(pDProjeto p, const char *id, int k, const char *nome){
    ResultadoOrdenacao ord; ResultadoCPM cpm; ResultadoSimulacao sim;
    long n, pos, vivos;
    int ok = 1;
    char d[200];
    FILE *f;
    preparar(p, &ord, &cpm);
    pTarefa t = tarefaDe(p, id);
    int anterior = t->duracao;
    simularAtraso(p, &ord, &cpm, id, k, &sim);
    unsigned long long ap = assinaturaProjeto(p), ac = assinaturaCPM(&cpm), as = assinaturaCPM(&sim.cpmSimulado);
    vivos = memVivos;
    f = fopen("build/teste_sim_falhas.txt", "wb");
    memIniciarCenario(0);
    mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
    n = memContador;
    for (pos = 1; pos <= n; pos++){
        memIniciarCenario(pos);
        int cod = mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
        memIniciarCenario(0);
        if (cod != SIMULACAO_ERRO_MEMORIA || t->duracao != anterior || assinaturaProjeto(p) != ap ||
            assinaturaCPM(&cpm) != ac || assinaturaCPM(&sim.cpmSimulado) != as || memVivos != vivos){
            ok = 0;
            printf("      falha na posicao %ld: codigo %d, duracao %d\n", pos, cod, t->duracao);
        }
    }
    /* modo resumo: nenhuma alocacao (nao enumera) */
    memIniciarCenario(0);
    int codR = mostrarSimulacao(p, &ord, &cpm, &sim, 0, f);
    long alocResumo = memContador;
    fclose(f);
    snprintf(d, sizeof d, "%s: apresentacao completa com %ld alocacoes (3 por listagem); cada falha -> ERRO_MEMORIA, duracao restaurada", nome, n);
    VERIFICA(ok && n == 6, d);
    snprintf(d, sizeof d, "%s: modo resumo sem nenhuma alocacao (sem enumeracao)", nome);
    VERIFICA(codR == SIMULACAO_SUCESSO && alocResumo == 0, d);
    liberarResultadoSimulacao(&sim);
    liberarTudo(p, &ord, &cpm);
    return n;
}

/* ================================================================== */
/* projetos grandes: cenarios sobre um projeto ja carregado            */
/* ================================================================== */
/* simula e confere propriedade, restauracao, recalculo e (se pedido) a
   mudanca esperada; sem referencia exponencial. Devolve o tempo. */
double simularGrande(pDProjeto p, pResultadoOrdenacao ord, pResultadoCPM cpm, pVertice v, int k,
                     int mudouEsperado, const char *nome){
    ResultadoSimulacao sim;
    ResultadoCPM rec;
    char d[240];
    pTarefa t = (pTarefa) v->id;
    int anterior = t->duracao;
    long long folga = cpm->tempos[v->indice].folga;
    unsigned long long ap = assinaturaProjeto(p), ac = assinaturaCPM(cpm);
    double t0 = agoraSegundos();
    int cod = simularAtraso(p, ord, cpm, t->id, k, &sim);
    double t1 = agoraSegundos();
    t->duracao = anterior + k;
    int codR = calcularCPM(p, ord, &rec);
    t->duracao = anterior;
    snprintf(d, sizeof d, "%s: sucesso; aumento %lld == max(0, %d - %lld); CPM == recalculo; restaurado",
             nome, cod == SIMULACAO_SUCESSO ? sim.aumentoPrazo : -1, k, folga);
    VERIFICA(cod == SIMULACAO_SUCESSO && codR == CPM_SUCESSO && sim.aumentoPrazo == maxLL(0, (long long) k - folga) &&
             temposIguais(&rec, &sim.cpmSimulado) && t->duracao == anterior &&
             assinaturaProjeto(p) == ap && assinaturaCPM(cpm) == ac, d);
    if (mudouEsperado >= 0){
        snprintf(d, sizeof d, "%s: caminhos mudaram = %d", nome, mudouEsperado);
        VERIFICA(sim.caminhosMudaram == mudouEsperado, d);
    }
    liberarResultadoCPM(&rec);
    liberarResultadoSimulacao(&sim);
    return t1 - t0;
}

/* ================================================================== */
/* programa principal                                                  */
/* ================================================================== */
/* Erro de escrita injetado SO durante a listagem dos caminhos "depois"
   (duracao simulada ativa), pelo observador de alocacoes (topo do arquivo).
   Confere: o observador disparou uma vez, com a duracao simulada ativa;
   retorno SIMULACAO_ERRO_ESCRITA; duracao anterior restaurada; nada
   restante; o arquivo tem a parte "antes" e NAO tem "depois" nem a linha
   final; o resultado continua valido (nova apresentacao num arquivo bom ==
   referencia sem falha). */
void falhaEscritaDepois(pDProjeto p, const char *id, int k, const char *nome){
    ResultadoOrdenacao ord;
    ResultadoCPM cpm;
    ResultadoSimulacao sim;
    pTarefa t;
    FILE *f;
    char d[300], *ref;
    int cod, codRef, codNovo;
    long vivos;

    iniciarResultadoSimulacao(&sim);
    if (!preparar(p, &ord, &cpm) || simularAtraso(p, &ord, &cpm, id, k, &sim) != SIMULACAO_SUCESSO || k <= 0){
        snprintf(d, sizeof d, "%s: preparo", nome);
        VERIFICA(0, d);
        liberarResultadoSimulacao(&sim);
        liberarTudo(p, &ord, &cpm);
        return;
    }
    t = tarefaDe(p, id);

    /* referencia: apresentacao completa sem falha */
    f = fopen("build/teste_sim_ref.txt", "wb");
    codRef = mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
    fclose(f);
    ref = lerArquivo("build/teste_sim_ref.txt");

    /* arquivo somente leitura usado na troca do descritor */
    f = fopen("build/teste_sim_ro_depois.txt", "wb"); fputs("x\n", f); fclose(f);

    f = fopen("build/teste_sim_depois.txt", "wb");
    obsDuracao = &t->duracao; obsSimulada = sim.duracaoSimulada;
    obsSomenteLeitura = "build/teste_sim_ro_depois.txt";
    obsDisparos = 0; obsTrocou = 0;
    vivos = memVivos;
    obsSaida = f;                                         /* arma */
    cod = mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
    obsSaida = NULL; obsDuracao = NULL;                   /* desarma */
    fclose(f);                                            /* falha esperada no descarregamento: ignorada */

    snprintf(d, sizeof d, "%s: falha injetada uma unica vez, com a duracao simulada (%d) ativa", nome, sim.duracaoSimulada);
    VERIFICA(obsDisparos == 1 && obsTrocou == 1, d);
    snprintf(d, sizeof d, "%s: erro de escrita na listagem 'depois' -> SIMULACAO_ERRO_ESCRITA (referencia sem falha: sucesso)", nome);
    VERIFICA(cod == SIMULACAO_ERRO_ESCRITA && codRef == SIMULACAO_SUCESSO, d);
    snprintf(d, sizeof d, "%s: duracao anterior (%d) restaurada e nada restante", nome, sim.duracaoAnterior);
    VERIFICA(t->duracao == sim.duracaoAnterior && memVivos == vivos, d);
    snprintf(d, sizeof d, "%s: arquivo com a parte 'antes' (prefixo da referencia), sem 'depois' e sem a linha final", nome);
    {
        char *obt = lerArquivo("build/teste_sim_depois.txt");
        VERIFICA(obt != NULL && ref != NULL && strstr(obt, "CAMINHOS CRITICOS ANTES") != NULL &&
                 strstr(obt, "CAMINHOS CRITICOS DEPOIS") == NULL &&
                 strstr(obt, "Planejamento anterior preservado") == NULL &&
                 strncmp(obt, ref, strlen(obt)) == 0, d);
        free(obt);
    }

    /* o resultado continua utilizavel: nova apresentacao num arquivo bom */
    f = fopen("build/teste_sim_depois2.txt", "wb");
    codNovo = mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
    fclose(f);
    snprintf(d, sizeof d, "%s: apos a falha, nova apresentacao identica a referencia", nome);
    VERIFICA(codNovo == SIMULACAO_SUCESSO && ref != NULL && arquivoIgual("build/teste_sim_depois2.txt", ref), d);

    free(ref);
    liberarResultadoSimulacao(&sim);
    liberarTudo(p, &ord, &cpm);
}

int main(void){
    ResultadoOrdenacao ord;
    ResultadoCPM cpm;
    ResultadoSimulacao sim, sim2;
    pDProjeto p;
    int cod, s;
    long vivosInicio = memVivos;
    char d[240];

    printf("== testeSimulacao (Fase 8, RF6) ==\n");

    /* ================================================================ */
    secao("converterAtrasoSimulacao (validacao do texto do atraso)");
    {
        struct { const char *t; int cod; int valor; } casos[] = {
            {"0", SIMULACAO_SUCESSO, 0}, {"3", SIMULACAO_SUCESSO, 3}, {"+3", SIMULACAO_SUCESSO, 3},
            {"007", SIMULACAO_SUCESSO, 7}, {"-0", SIMULACAO_SUCESSO, 0},
            {"2147483647", SIMULACAO_SUCESSO, INT_MAX},
            {"", SIMULACAO_ERRO_ATRASO_INVALIDO, 0}, {"3.5", SIMULACAO_ERRO_ATRASO_INVALIDO, 0},
            {"3abc", SIMULACAO_ERRO_ATRASO_INVALIDO, 0}, {"abc", SIMULACAO_ERRO_ATRASO_INVALIDO, 0},
            {" 3", SIMULACAO_ERRO_ATRASO_INVALIDO, 0}, {"3 ", SIMULACAO_ERRO_ATRASO_INVALIDO, 0},
            {"-", SIMULACAO_ERRO_ATRASO_INVALIDO, 0}, {"+", SIMULACAO_ERRO_ATRASO_INVALIDO, 0},
            {"1e3", SIMULACAO_ERRO_ATRASO_INVALIDO, 0}, {"0x10", SIMULACAO_ERRO_ATRASO_INVALIDO, 0},
            {"-1", SIMULACAO_ERRO_ATRASO_NEGATIVO, 0}, {"-99999999999", SIMULACAO_ERRO_ATRASO_NEGATIVO, 0},
            {"2147483648", SIMULACAO_ERRO_ATRASO_EXCEDIDO, 0},
            {"99999999999999999999999", SIMULACAO_ERRO_ATRASO_EXCEDIDO, 0}};
        int i, n = (int) (sizeof casos / sizeof casos[0]), okConv = 1;
        for (i = 0; i < n; i++){
            int v = -12345;
            int c = converterAtrasoSimulacao(casos[i].t, &v);
            if (c != casos[i].cod || (c == SIMULACAO_SUCESSO && v != casos[i].valor) ||
                (c != SIMULACAO_SUCESSO && v != -12345)){
                okConv = 0;
                printf("      [%s] -> %d (valor %d)\n", casos[i].t, c, v);
            }
        }
        snprintf(d, sizeof d, "%d textos: aceitos 0, 3, +3, 007, -0, INT_MAX; recusados vazio, decimal, 3abc, espacos, negativos, > INT_MAX", n);
        VERIFICA(okConv, d);
        int v;
        VERIFICA(converterAtrasoSimulacao(NULL, &v) == SIMULACAO_ERRO_PARAMETRO &&
                 converterAtrasoSimulacao("3", NULL) == SIMULACAO_ERRO_PARAMETRO, "NULL -> ERRO_PARAMETRO");
    }

    /* ================================================================ */
    secao("exemplo do PDF: os 10 cenarios obrigatorios (conjuntos exatos)");
    {
        struct { const char *id; int k; long long prazo; int mudou; const char *depois; } c[] = {
            {"D", 0, 11, 0, "A>C>E>F"},
            {"D", 1, 11, 0, "A>C>E>F"},
            {"D", 2, 11, 1, "A>C>E>F|A>D>E>F"},
            {"D", 3, 12, 1, "A>D>E>F"},
            {"D", 5, 14, 1, "A>D>E>F"},
            {"B", 2, 11, 0, "A>C>E>F"},
            {"B", 3, 11, 1, "A>C>E>F|B>D>E>F"},
            {"B", 4, 12, 1, "B>D>E>F"},
            {"C", 2, 13, 0, "A>C>E>F"},
            {"F", 3, 14, 0, "A>C>E>F"}};
        int i;
        for (i = 0; i < 10; i++){
            char nome[64];
            snprintf(nome, sizeof nome, "%s +%d", c[i].id, c[i].k);
            conferirSimulacao(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), c[i].id, c[i].k, c[i].prazo,
                              c[i].mudou, "A>C>E>F", c[i].depois, nome);
        }
        /* detalhes: folgas e classificacao */
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        preparar(p, &ord, &cpm);
        cod = simularAtraso(p, &ord, &cpm, "D", 3, &sim);
        VERIFICA(cod == SIMULACAO_SUCESSO && cpm.tempos[sim.vertice->indice].folga == 2 &&
                 sim.cpmSimulado.tempos[sim.vertice->indice].folga == 0, "D +3: folga 2 -> 0");
        VERIFICA(sim.criticas.antes == 4 && sim.criticas.depois == 4 && sim.criticas.tornaram == 1 &&
                 sim.criticas.deixaram == 1 && sim.caminhosAntes.quantidade == 1 && sim.caminhosDepois.quantidade == 1,
                 "D +3: mesma quantidade de caminhos (1) e de criticas (4), conjuntos diferentes: D entra, C sai");
        VERIFICA(sim.criticas.temposAlterados == 5, "D +3: 5 tarefas com tempos alterados (B, C, D, E, F)");
        liberarResultadoSimulacao(&sim);
        cod = simularAtraso(p, &ord, &cpm, "B", 3, &sim);
        VERIFICA(cod == SIMULACAO_SUCESSO && sim.aumentoPrazo == 0 &&
                 sim.cpmSimulado.tempos[sim.vertice->indice].folga == 0 && sim.criticas.tornaram == 2,
                 "B +3 (criterio do PLANEJAMENTO): prazo inalterado, B passa a folga 0 (B e D tornam-se criticas)");
        liberarResultadoSimulacao(&sim);
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("projeto de rastreamento veicular (18 tarefas)");
    {
        ResultadoLeitura rl;
        unsigned long long arq = assinaturaArquivo("Testes/Entradas/projeto_rastreamento.txt");
        struct { const char *id; int k; long long prazo; int mudou; const char *depois; int criticas; } c[] = {
            {"F", 0, 34, 0, CAM_RASTREIO, 10},
            {"F", 1, 34, 1, CAM_RASTREIO "|" CAM_RASTREIO_F, 11},
            {"F", 2, 35, 1, CAM_RASTREIO_F, 10},
            {"H", 3, 37, 0, CAM_RASTREIO, 10}};
        int i;
        for (i = 0; i < 4; i++){
            char nome[64];
            snprintf(nome, sizeof nome, "rastreamento %s +%d", c[i].id, c[i].k);
            p = lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL);
            VERIFICA(p != NULL && quantidadeTarefas(p) == 18 && quantidadeDependencias(p) == 24, "18 tarefas, 24 dependencias");
            conferirSimulacao(p, c[i].id, c[i].k, c[i].prazo, c[i].mudou, CAM_RASTREIO, c[i].depois, nome);
        }
        p = lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL);
        preparar(p, &ord, &cpm);
        VERIFICA(cpm.duracaoTotal == 34 && contarTarefasCriticas(&cpm) == 10 &&
                 buscarTemposTarefa(p, &cpm, "F")->folga == 1 && tarefaDe(p, "F")->duracao == 2,
                 "planejamento original: T = 34, 10 criticas, F duracao 2 folga 1");
        simularAtraso(p, &ord, &cpm, "F", 1, &sim);
        VERIFICA(sim.criticas.tornaram == 1 && sim.criticas.deixaram == 0 && sim.criticas.depois == 11 &&
                 sim.caminhosDepois.quantidade == 2, "F +1: F torna-se critica, 2 caminhos, prazo igual");
        liberarResultadoSimulacao(&sim);
        simularAtraso(p, &ord, &cpm, "F", 2, &sim);
        VERIFICA(sim.criticas.tornaram == 1 && sim.criticas.deixaram == 1 &&
                 buscarTemposVertice(&sim.cpmSimulado, buscarVerticeTarefa(p, "E"))->folga == 1 &&
                 buscarTemposVertice(&sim.cpmSimulado, buscarVerticeTarefa(p, "F"))->folga == 0,
                 "F +2: F torna-se critica e E deixa de ser (folga 1)");
        liberarResultadoSimulacao(&sim);
        liberarTudo(p, &ord, &cpm);
        VERIFICA(assinaturaArquivo("Testes/Entradas/projeto_rastreamento.txt") == arq, "arquivo de entrada intacto");
    }

    /* ================================================================ */
    secao("impacto no prazo: casos limite");
    {
        /* tarefa critica: aumento integral */
        conferirSimulacao(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), "A", 4, 15, 0, "A>C>E>F", "A>C>E>F", "critica A +4");
        /* aumento muito grande dentro do limite: D + (INT_MAX - 2) -> duracao INT_MAX */
        conferirSimulacao(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), "D", INT_MAX - 2,
                          3LL + INT_MAX + 3 + 1, 1, "A>C>E>F", "A>D>E>F", "D + (INT_MAX - 2): duracao INT_MAX, prazo > INT_MAX");
        /* duracao inicial zero no caminho: A(2) -> Z(0) -> B(2) e A -> B */
        conferirSimulacao(montarProjeto("A:2,Z:0,B:2", "A>Z,Z>B,A>B"), "Z", 1, 5, 1, "A>B|A>Z>B", "A>Z>B", "duracao zero Z +1");
        conferirSimulacao(montarProjeto("A:2,Z:0,B:2", "A>Z,Z>B,A>B"), "Z", 0, 4, 0, "A>B|A>Z>B", "A>B|A>Z>B", "duracao zero Z +0");
        /* inicio de duracao zero */
        conferirSimulacao(montarProjeto("S:0,A:3,B:2", "S>A,S>B"), "S", 2, 5, 0, "S>A", "S>A", "inicio de duracao zero S +2");
        /* projeto de duracao total zero */
        conferirSimulacao(montarProjeto("A:0,B:0,C:0", "A>B,A>C"), "C", 0, 0, 0, "A>B|A>C", "A>B|A>C", "T = 0, atraso 0");
        conferirSimulacao(montarProjeto("A:0,B:0,C:0", "A>B,A>C"), "B", 3, 3, 1, "A>B|A>C", "A>B", "T = 0, B +3");
        conferirSimulacao(montarProjeto("A:0", ""), "A", 0, 0, 0, "A", "A", "tarefa unica de duracao 0, atraso 0");
    }

    /* ================================================================ */
    secao("mudancas nos caminhos: casos estruturais");
    {
        /* mesmas tarefas criticas, arestas criticas diferentes */
        p = montarProjeto("A:1,B:0,C:1", "A>B,B>C,A>C");
        conferirSimulacao(p, "B", 1, 3, 1, "A>B>C|A>C", "A>B>C", "mesmas criticas {A,B,C}, aresta A->C deixa de ser critica");
        p = montarProjeto("A:1,B:0,C:1", "A>B,B>C,A>C");
        preparar(p, &ord, &cpm);
        simularAtraso(p, &ord, &cpm, "B", 1, &sim);
        VERIFICA(sim.criticas.antes == 3 && sim.criticas.depois == 3 && sim.criticas.tornaram == 0 &&
                 sim.criticas.deixaram == 0 && sim.caminhosMudaram == 1,
                 "nenhuma tarefa muda de classificacao e mesmo assim os caminhos mudam (so a comparacao das arestas detecta)");
        liberarResultadoSimulacao(&sim);
        liberarTudo(p, &ord, &cpm);
        /* multiplos caminhos anteriores -> um */
        conferirSimulacao(montarProjeto("A:2,B:3,C:3,D:1", "A>B,A>C,B>D,C>D"), "B", 1, 7, 1, "A>B>D|A>C>D", "A>B>D", "multiplos antes, um depois");
        /* um -> multiplos (compartilham A, E, F) */
        conferirSimulacao(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), "D", 2, 11, 1, "A>C>E>F", "A>C>E>F|A>D>E>F", "caminhos que compartilham tarefas");
        /* componentes desconectados */
        conferirSimulacao(montarProjeto("A:3,B:2,X:3,Y:2", "A>B,X>Y"), "Y", 1, 6, 1, "A>B|X>Y", "X>Y", "dois componentes de mesmo prazo, um atrasa");
        conferirSimulacao(montarProjeto("A:5,X:2,Y:2", "X>Y"), "X", 1, 5, 1, "A", "A|X>Y", "componente mais curto passa a critico");
        conferirSimulacao(montarProjeto("A:5,X:2,Y:2", "X>Y"), "A", 2, 7, 0, "A", "A", "componente critico atrasa, conjunto igual");
        /* tarefas isoladas */
        conferirSimulacao(montarProjeto("A:3,B:2,I:3", "A>B"), "I", 2, 5, 1, "A>B", "A>B|I", "tarefa isolada torna-se critica");
        conferirSimulacao(montarProjeto("A:5,B:5", ""), "B", 1, 6, 1, "A|B", "B", "duas isoladas criticas, uma atrasa: a outra deixa");
        conferirSimulacao(montarProjeto("A:5,B:5", ""), "A", 0, 5, 0, "A|B", "A|B", "isoladas, atraso 0");
        /* arquivo com dois caminhos */
        ResultadoLeitura rl;
        conferirSimulacao(lerProjeto("Testes/Entradas/multiplos_caminhos.txt", &rl, NULL), "C", 2, 8, 1,
                          "A>B>D|A>C>D", "A>C>D", "multiplos_caminhos.txt C +2");
    }

    /* ================================================================ */
    secao("referencia independente: 800 DAGs aleatorios pequenos");
    {
        unsigned long long sem = 88172645463325252ULL;
        int g, falhas = 0;
        long antesCasos = casosReferencia, antesCaminhos = caminhosReferencia;
        #define SORTEIA() (sem ^= sem << 13, sem ^= sem >> 7, sem ^= sem << 17, sem)
        for (g = 0; g < 800; g++){
            char tarefas[512], deps[2048], item[32], id[16];
            int V, i, j, k;
            V = 1 + (int) (SORTEIA() % 10);
            tarefas[0] = '\0'; deps[0] = '\0';
            for (i = 0; i < V; i++){
                /* duracoes 0..3; g % 5 == 0: todas zero (T = 0 antes do atraso) */
                snprintf(item, sizeof item, "%sV%d:%d", i ? "," : "", i, g % 5 == 0 ? 0 : (int) (SORTEIA() % 4));
                strcat(tarefas, item);
            }
            for (i = 0; i < V; i++)
                for (j = i + 1; j < V; j++)
                    if (SORTEIA() % 100 < 30){
                        snprintf(item, sizeof item, "%sV%d>V%d", deps[0] ? "," : "", i, j);
                        strcat(deps, item);
                    }
            snprintf(id, sizeof id, "V%d", (int) (SORTEIA() % (unsigned) V));
            k = (int) (SORTEIA() % 6);                       /* 0..5 */
            if (!conferirSimulacao(montarProjeto(tarefas, deps), id, k, -1, -1, NULL, NULL, "DAG aleatorio")){
                falhas++;
                printf("      tarefas %s | dependencias %s | %s +%d\n", tarefas, deps, id, k);
            }
        }
        #undef SORTEIA
        printf("      800 DAGs (1 a 10 tarefas, semente fixa): %ld casos e %ld caminhos conferidos contra a forca bruta\n",
               casosReferencia - antesCasos, caminhosReferencia - antesCaminhos);
        VERIFICA(falhas == 0, "comparacao estrutural O(V+E) == comparacao dos conjuntos da referencia em todos os DAGs");
    }

    /* ================================================================ */
    secao("validacao dos argumentos");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        preparar(p, &ord, &cpm);
        pVertice v;
        unsigned long long ap = assinaturaProjeto(p);
        long vivos = memVivos;
        memset(&sim, 0x5A, sizeof sim);
        VERIFICA(simularAtraso(p, &ord, &cpm, "Z", 1, &sim) == SIMULACAO_ERRO_TAREFA_INEXISTENTE && simulacaoVazia(&sim),
                 "id inexistente -> TAREFA_INEXISTENTE, resultado vazio");
        VERIFICA(simularAtraso(p, &ord, &cpm, "d", 1, &sim) == SIMULACAO_ERRO_TAREFA_INEXISTENTE &&
                 simularAtraso(p, &ord, &cpm, "", 1, &sim) == SIMULACAO_ERRO_TAREFA_INEXISTENTE,
                 "ids diferenciam maiusculas; id vazio inexistente");
        VERIFICA(simularAtraso(p, &ord, &cpm, "D", -1, &sim) == SIMULACAO_ERRO_ATRASO_NEGATIVO &&
                 simularAtraso(p, &ord, &cpm, "D", INT_MIN, &sim) == SIMULACAO_ERRO_ATRASO_NEGATIVO, "atraso negativo");
        VERIFICA(simularAtraso(NULL, &ord, &cpm, "D", 1, &sim) == SIMULACAO_ERRO_PARAMETRO &&
                 simularAtraso(p, NULL, &cpm, "D", 1, &sim) == SIMULACAO_ERRO_PARAMETRO &&
                 simularAtraso(p, &ord, NULL, "D", 1, &sim) == SIMULACAO_ERRO_PARAMETRO &&
                 simularAtraso(p, &ord, &cpm, NULL, 1, &sim) == SIMULACAO_ERRO_PARAMETRO &&
                 simularAtraso(p, &ord, &cpm, "D", 1, NULL) == SIMULACAO_ERRO_PARAMETRO && simulacaoVazia(&sim),
                 "argumentos NULL -> ERRO_PARAMETRO");
        VERIFICA(validarSimulacao(p, &ord, &cpm, "D", 1, NULL) == SIMULACAO_ERRO_PARAMETRO, "validarSimulacao sem saida");
        /* limite da duracao: D tem 2 */
        VERIFICA(simularAtraso(p, &ord, &cpm, "D", INT_MAX - 1, &sim) == SIMULACAO_ERRO_DURACAO_EXCEDIDA &&
                 simularAtraso(p, &ord, &cpm, "D", INT_MAX, &sim) == SIMULACAO_ERRO_DURACAO_EXCEDIDA,
                 "duracao + atraso > INT_MAX -> DURACAO_EXCEDIDA (sem calcular a soma)");
        VERIFICA(validarSimulacao(p, &ord, &cpm, "D", INT_MAX - 2, &v) == SIMULACAO_SUCESSO && v == buscarVerticeTarefa(p, "D"),
                 "atraso exatamente no limite (INT_MAX - 2) aceito");
        VERIFICA(memVivos == vivos && assinaturaProjeto(p) == ap && tarefaDe(p, "D")->duracao == 2,
                 "nada alocado nem alterado nos erros");

        /* CPM desatualizado: duracao mudada depois do calculo */
        tarefaDe(p, "B")->duracao = 7;
        VERIFICA(simularAtraso(p, &ord, &cpm, "D", 1, &sim) == SIMULACAO_ERRO_CPM_INCOMPATIVEL,
                 "CPM original desatualizado (duracao de B mudou) -> CPM_INCOMPATIVEL");
        VERIFICA(tarefaDe(p, "B")->duracao == 7 && tarefaDe(p, "D")->duracao == 2, "nenhuma duracao alterada pela simulacao recusada");
        tarefaDe(p, "B")->duracao = 2;
        /* CPM vazio e de outro tamanho */
        ResultadoCPM vazio, outro;
        iniciarResultadoCPM(&vazio);
        VERIFICA(simularAtraso(p, &ord, &vazio, "D", 1, &sim) == SIMULACAO_ERRO_CPM_INCOMPATIVEL, "CPM vazio -> CPM_INCOMPATIVEL");
        pDProjeto p2 = montarProjeto("A:1,B:1", "A>B");
        ResultadoOrdenacao ord2;
        preparar(p2, &ord2, &outro);
        VERIFICA(simularAtraso(p, &ord, &outro, "D", 1, &sim) == SIMULACAO_ERRO_CPM_INCOMPATIVEL,
                 "CPM de outro tamanho -> CPM_INCOMPATIVEL");
        /* ordenacao incompleta e de outro projeto */
        VERIFICA(simularAtraso(p, &ord2, &cpm, "D", 1, &sim) == SIMULACAO_ERRO_ORDENACAO_INCOMPLETA,
                 "ordenacao de outro tamanho -> ORDENACAO_INCOMPLETA");
        liberarTudo(p2, &ord2, &outro);
        ord.quantidadeOrdenada--;
        VERIFICA(simularAtraso(p, &ord, &cpm, "D", 1, &sim) == SIMULACAO_ERRO_ORDENACAO_INCOMPLETA,
                 "ordenacao parcial -> ORDENACAO_INCOMPLETA");
        ord.quantidadeOrdenada++;
        pDProjeto gemeo = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        ResultadoOrdenacao ordGemeo; ResultadoCPM cpmGemeo;
        preparar(gemeo, &ordGemeo, &cpmGemeo);
        VERIFICA(simularAtraso(p, &ordGemeo, &cpm, "D", 1, &sim) == SIMULACAO_ERRO_ORDENACAO_INVALIDA,
                 "ordenacao de outro projeto (identico) -> ORDENACAO_INVALIDA");
        liberarTudo(gemeo, &ordGemeo, &cpmGemeo);
        pVertice troca = ord.ordem[0]; ord.ordem[0] = ord.ordem[2]; ord.ordem[2] = troca;   /* C antes de A */
        VERIFICA(simularAtraso(p, &ord, &cpm, "D", 1, &sim) == SIMULACAO_ERRO_ORDENACAO_INVALIDA,
                 "ordenacao que desrespeita A -> C -> ORDENACAO_INVALIDA");
        troca = ord.ordem[0]; ord.ordem[0] = ord.ordem[2]; ord.ordem[2] = troca;
        VERIFICA(memVivos == vivos && assinaturaProjeto(p) == ap, "nada restante; projeto intacto");
        liberarTudo(p, &ord, &cpm);

        /* projeto ciclico: a ordenacao do Kahn tem ciclo registrado */
        ResultadoLeitura rl;
        p = lerProjeto("Testes/Entradas/ciclo.txt", &rl, NULL);
        cod = ordenacaoTopologica(p->grafo, &ord);
        iniciarResultadoCPM(&cpm);
        VERIFICA(cod == GRAFO_CICLO && simularAtraso(p, &ord, &cpm, "C", 1, &sim) == SIMULACAO_ERRO_ORDENACAO_INCOMPLETA,
                 "projeto ciclico -> ORDENACAO_INCOMPLETA (rejeitado antes de qualquer alteracao)");
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("integridade: restauracao, sucessivas, coexistencia, reutilizacao");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        /* duracao atual diferente da original: D original 2, atual 4 */
        tarefaDe(p, "D")->duracao = 4;
        preparar(p, &ord, &cpm);
        unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord), ac = assinaturaCPM(&cpm);
        cod = simularAtraso(p, &ord, &cpm, "D", 1, &sim);
        VERIFICA(cod == SIMULACAO_SUCESSO && sim.duracaoAnterior == 4 && sim.duracaoSimulada == 5 && sim.prazoAnterior == 11 &&
                 sim.prazoSimulado == 12, "base do atraso = duracao ATUAL (4), nao a original (2)");
        VERIFICA(tarefaDe(p, "D")->duracao == 4 && tarefaDe(p, "D")->duracaoOriginal == 2,
                 "restaurada para 4 (valor anterior, diferente da original); original intacta");
        liberarResultadoSimulacao(&sim);
        liberarTudo(p, &ord, &cpm);
        (void) ap; (void) ao; (void) ac;

        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        preparar(p, &ord, &cpm);
        ap = assinaturaProjeto(p); ao = assinaturaOrdenacao(&ord); ac = assinaturaCPM(&cpm);
        int i, okSuc = 1;
        for (i = 0; i < 20; i++){
            cod = simularAtraso(p, &ord, &cpm, "D", 3, &sim);
            if (cod != SIMULACAO_SUCESSO || sim.prazoSimulado != 12 || sim.duracaoAnterior != 2) okSuc = 0;
            liberarResultadoSimulacao(&sim);
        }
        VERIFICA(okSuc, "20 simulacoes sucessivas de D +3: sempre prazo 12, base 2 (sem acumulacao)");
        cod = simularAtraso(p, &ord, &cpm, "D", 1, &sim);
        VERIFICA(cod == SIMULACAO_SUCESSO && sim.prazoSimulado == 11 && sim.duracaoSimulada == 3,
                 "depois delas, D +1 da prazo 11 (nao 21)");
        liberarResultadoSimulacao(&sim);

        /* coexistencia */
        simularAtraso(p, &ord, &cpm, "D", 3, &sim);
        simularAtraso(p, &ord, &cpm, "B", 4, &sim2);
        VERIFICA(sim.cpmSimulado.tempos != sim2.cpmSimulado.tempos && sim.cpmSimulado.tempos != cpm.tempos &&
                 sim.prazoSimulado == 12 && sim2.prazoSimulado == 12 &&
                 sim.cpmSimulado.tempos[sim.vertice->indice].EF == 8 && sim2.cpmSimulado.tempos[sim2.vertice->indice].EF == 6 &&
                 compararCaminhosCriticos(p, &sim.cpmSimulado, &sim2.cpmSimulado) == 1,
                 "dois resultados independentes coexistem (D +3 e B +4, caminhos diferentes entre si)");
        VERIFICA(compararCaminhosCriticos(p, &cpm, &cpm) == 0 && compararCaminhosCriticos(p, &sim.cpmSimulado, &sim.cpmSimulado) == 0,
                 "um resultado comparado com ele mesmo: iguais");
        unsigned long long a2 = assinaturaCPM(&sim2.cpmSimulado);
        liberarResultadoSimulacao(&sim);
        VERIFICA(assinaturaCPM(&sim2.cpmSimulado) == a2 && assinaturaCPM(&cpm) == ac, "liberar um nao afeta o outro nem o original");
        liberarResultadoSimulacao(&sim2);
        liberarResultadoSimulacao(&sim2);
        liberarResultadoSimulacao(NULL);
        VERIFICA(simulacaoVazia(&sim2), "liberacao repetida e com NULL e segura");
        VERIFICA(assinaturaProjeto(p) == ap && assinaturaOrdenacao(&ord) == ao && assinaturaCPM(&cpm) == ac,
                 "grafo, duracoes, ordenacao e CPM original identicos apos 25 simulacoes");
        /* reutilizacao */
        ResultadoCPM de_novo;
        VERIFICA(calcularCPM(p, &ord, &de_novo) == CPM_SUCESSO && temposIguais(&de_novo, &cpm),
                 "planejamento reutilizado: novo calcularCPM identico ao original");
        liberarResultadoCPM(&de_novo);

        /* contrato D63 (Fase 6): contagem e enumeracao so aceitam o CPM
           compativel com a duracao ATIVA - original <-> anterior, simulado
           <-> simulada. Por isso a simulacao alterna a duracao ativa. */
        {
            ContagemCaminhos cAO, cSS, cAS, cSA, eAO, eSS, eAS, eSA;
            Textos tx;
            pTarefa td = tarefaDe(p, "D");
            int r1, r2, r3, r4, e1, e2, e3, e4;
            simularAtraso(p, &ord, &cpm, "D", 3, &sim);
            iniciarTextos(&tx, 16);
            r1 = contarCaminhosCriticos(p, &ord, &cpm, &cAO);                       /* anterior ativa */
            e1 = enumerarCaminhosCriticos(p, &ord, &cpm, coletarTexto, &tx, &eAO);
            r2 = contarCaminhosCriticos(p, &ord, &sim.cpmSimulado, &cSA);
            e2 = enumerarCaminhosCriticos(p, &ord, &sim.cpmSimulado, coletarTexto, &tx, &eSA);
            td->duracao = sim.duracaoSimulada;                                       /* simulada ativa */
            r3 = contarCaminhosCriticos(p, &ord, &sim.cpmSimulado, &cSS);
            e3 = enumerarCaminhosCriticos(p, &ord, &sim.cpmSimulado, coletarTexto, &tx, &eSS);
            r4 = contarCaminhosCriticos(p, &ord, &cpm, &cAS);
            e4 = enumerarCaminhosCriticos(p, &ord, &cpm, coletarTexto, &tx, &eAS);
            td->duracao = sim.duracaoAnterior;
            VERIFICA(r1 == CPM_SUCESSO && e1 == CPM_SUCESSO && r3 == CPM_SUCESSO && e3 == CPM_SUCESSO &&
                     cAO.quantidade == 1 && cSS.quantidade == 1 && eAO.quantidade == 1 && eSS.quantidade == 1,
                     "D63: CPM original com a duracao anterior e CPM simulado com a simulada -> aceitos");
            VERIFICA(r2 == CPM_ERRO_RESULTADO_INCOMPATIVEL && e2 == CPM_ERRO_RESULTADO_INCOMPATIVEL &&
                     r4 == CPM_ERRO_RESULTADO_INCOMPATIVEL && e4 == CPM_ERRO_RESULTADO_INCOMPATIVEL && tx.n == 2,
                     "D63: pares trocados (CPM x duracao ativa) -> RESULTADO_INCOMPATIVEL, nada enumerado");
            VERIFICA(assinaturaCPM(&cpm) == ac && td->duracao == 2, "D63: original intacto e duracao anterior ativa");
            liberarTextos(&tx);
            liberarResultadoSimulacao(&sim);
        }

        /* compararTarefasCriticas e compararCaminhosCriticos: parametros */
        ComparacaoCriticas cc;
        ResultadoCPM vazio;
        iniciarResultadoCPM(&vazio);
        VERIFICA(compararCaminhosCriticos(NULL, &cpm, &cpm) == SIMULACAO_ERRO_PARAMETRO &&
                 compararCaminhosCriticos(p, &vazio, &cpm) == SIMULACAO_ERRO_PARAMETRO &&
                 compararTarefasCriticas(&cpm, &vazio, &cc) == SIMULACAO_ERRO_PARAMETRO && cc.antes == 0 &&
                 compararTarefasCriticas(&cpm, &cpm, NULL) == SIMULACAO_ERRO_PARAMETRO,
                 "comparacoes recusam NULL e resultados vazios");
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("apresentacao: texto exato, pre-condicao e erros de escrita");
    {
        FILE *f;
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        /* a descricao do exemplo */
        pDProjeto px;
        ResultadoLeitura rl;
        px = lerProjeto("Testes/exemplo_enunciado.txt", &rl, NULL);
        destruirProjeto(p);
        p = px;
        preparar(p, &ord, &cpm);
        simularAtraso(p, &ord, &cpm, "D", 3, &sim);
        f = fopen("build/teste_sim_D3.txt", "wb");
        cod = mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
        fclose(f);
        VERIFICA(cod == SIMULACAO_SUCESSO && arquivoIgual("build/teste_sim_D3.txt", BLOCO_D3),
                 "D +3 completo: texto identico ao esperado (caminhos antes/depois, tempos, mudancas)");
        VERIFICA(tarefaDe(p, "D")->duracao == 2, "duracao anterior ativa apos a apresentacao");
        liberarResultadoSimulacao(&sim);
        simularAtraso(p, &ord, &cpm, "D", 2, &sim);
        f = fopen("build/teste_sim_D2r.txt", "wb");
        cod = mostrarSimulacao(p, &ord, &cpm, &sim, 0, f);
        fclose(f);
        VERIFICA(cod == SIMULACAO_SUCESSO && arquivoIgual("build/teste_sim_D2r.txt", BLOCO_D2_RESUMO),
                 "D +2 resumo: texto identico ao esperado (so contagens)");

        /* pre-condicao: o planejamento anterior deve estar ativo */
        tarefaDe(p, "D")->duracao = 4;
        f = fopen("build/teste_sim_pre.txt", "wb");
        cod = mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
        fclose(f);
        tarefaDe(p, "D")->duracao = 2;
        VERIFICA(cod == SIMULACAO_ERRO_PARAMETRO && tamanhoArquivo("build/teste_sim_pre.txt") == 0,
                 "duracao simulada esquecida ativa -> ERRO_PARAMETRO, nada escrito");
        VERIFICA(mostrarSimulacao(p, &ord, &cpm, NULL, 1, stdout) == SIMULACAO_ERRO_PARAMETRO &&
                 mostrarSimulacao(p, &ord, &cpm, &sim, 1, NULL) == SIMULACAO_ERRO_PARAMETRO, "NULL -> ERRO_PARAMETRO");

        /* erro de escrita: FILE aberto so para leitura */
        f = fopen("build/teste_sim_ro.txt", "wb"); fputs("conteudo\n", f); fclose(f);
        f = fopen("build/teste_sim_ro.txt", "rb");
        long vivos = memVivos;
        cod = mostrarSimulacao(p, &ord, &cpm, &sim, 1, f);
        int codR = mostrarSimulacao(p, &ord, &cpm, &sim, 0, f);
        fclose(f);
        VERIFICA(cod == SIMULACAO_ERRO_ESCRITA && codR == SIMULACAO_ERRO_ESCRITA,
                 "escrita impossivel: completo e resumo -> ERRO_ESCRITA (nunca SUCESSO)");
        VERIFICA(tarefaDe(p, "D")->duracao == 2 && memVivos == vivos && arquivoIgual("build/teste_sim_ro.txt", "conteudo\n"),
                 "erro de escrita: duracao restaurada, nada restante, arquivo intacto");
        liberarResultadoSimulacao(&sim);
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("erro de escrita SO na listagem 'depois' (duracao simulada ativa)");
    {
        ResultadoLeitura rl;
        falhaEscritaDepois(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), "D", 3, "exemplo D +3");
        falhaEscritaDepois(lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL), "F", 1, "rastreamento F +1");
        falhaEscritaDepois(projetoEscada(12), "XA0", 1, "escada 2^12 XA0 +1 (2048 caminhos depois)");
    }

    /* ================================================================ */
    secao("memoria: falha forcada em cada alocacao");
    {
        ResultadoLeitura rl;
        falhasSimulacao(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), "D", 3, "exemplo D +3");
        falhasSimulacao(lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL), "F", 2, "rastreamento F +2");
        falhasSimulacao(projetoEscada(10), "XA0", 1, "escada 2^10 XA0 +1");
        falhasApresentacao(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), "D", 3, "exemplo D +3");
        falhasApresentacao(lerProjeto("Testes/Entradas/projeto_rastreamento.txt", &rl, NULL), "F", 1, "rastreamento F +1");
    }

    /* ================================================================ */
    secao("contagens exponenciais e overflow (sem enumerar)");
    {
        int B = bitsULL();
        double t0, t1;
        FILE *f;
        /* escada de B ramificacoes: 2^B caminhos (> ULLONG_MAX) */
        p = projetoEscada(B);
        preparar(p, &ord, &cpm);
        char xk[32], a0[8] = "XA0";
        snprintf(xk, sizeof xk, "X%d", B);
        t0 = agoraSegundos();
        cod = simularAtraso(p, &ord, &cpm, xk, 5, &sim);
        t1 = agoraSegundos();
        VERIFICA(cod == SIMULACAO_SUCESSO && sim.caminhosAntes.overflow && sim.caminhosDepois.overflow &&
                 sim.aumentoPrazo == 5 && sim.caminhosMudaram == 0,
                 "2^B caminhos, fim atrasa 5: ambas saturadas, prazo +5, conjunto IGUAL");
        printf("      escada %d: simulacao em %.4f s (-O0), sem enumeracao\n", B, t1 - t0);
        f = fopen("build/teste_sim_overflow.txt", "wb");
        long vivos = memVivos;
        memIniciarCenario(0);
        int codM = mostrarSimulacao(p, &ord, &cpm, &sim, 0, f);
        long aloc = memContador;
        fclose(f);
        char esperado[200];
        snprintf(esperado, sizeof esperado, "Antes:  mais de %llu (excede o limite representavel)\n"
                 "Depois: mais de %llu (excede o limite representavel)\n", ULLONG_MAX, ULLONG_MAX);
        VERIFICA(codM == SIMULACAO_SUCESSO && aloc == 0 && memVivos == vivos &&
                 arquivoContem("build/teste_sim_overflow.txt", esperado) &&
                 !arquivoContem("build/teste_sim_overflow.txt", "Caminho 1"),
                 "resumo: \"mais de ULLONG_MAX\" nos dois cenarios, nenhuma enumeracao (0 alocacoes)");
        liberarResultadoSimulacao(&sim);
        cod = simularAtraso(p, &ord, &cpm, a0, 1, &sim);
        VERIFICA(cod == SIMULACAO_SUCESSO && sim.caminhosAntes.overflow && !sim.caminhosDepois.overflow &&
                 sim.caminhosDepois.quantidade == (1ULL << (B - 1)) && sim.caminhosMudaram == 1 && sim.aumentoPrazo == 1,
                 "XA0 +1: de mais de ULLONG_MAX para exatamente 2^(B-1) (so o ramo A0 no 1o nivel)");
        liberarResultadoSimulacao(&sim);
        liberarTudo(p, &ord, &cpm);

        /* duas escadas paralelas: P (critica) e Q (1 unidade mais curta) */
        int ks[2] = {40, 0};
        ks[1] = B;
        int i;
        for (i = 0; i < 2; i++){
            int k = ks[i];
            p = projetoDuasEscadas(k);
            preparar(p, &ord, &cpm);
            VERIFICA(cpm.duracaoTotal == 2LL * k + 1, "duas escadas: T = 2k + 1 (escada P)");
            cod = simularAtraso(p, &ord, &cpm, "Q0", 2, &sim);
            if (k < B - 1){
                snprintf(d, sizeof d, "k = %d: Q0 +2 -> 2^%d caminhos antes e depois (contagens IGUAIS), conjuntos disjuntos: mudou", k, k);
                VERIFICA(cod == SIMULACAO_SUCESSO && !sim.caminhosAntes.overflow && !sim.caminhosDepois.overflow &&
                         sim.caminhosAntes.quantidade == (1ULL << k) && sim.caminhosDepois.quantidade == (1ULL << k) &&
                         sim.caminhosMudaram == 1 && sim.aumentoPrazo == 1, d);
            } else {
                snprintf(d, sizeof d, "k = %d: Q0 +2 -> ambas as contagens saturadas e os conjuntos DIFERENTES: mudou", k);
                VERIFICA(cod == SIMULACAO_SUCESSO && sim.caminhosAntes.overflow && sim.caminhosDepois.overflow &&
                         sim.caminhosMudaram == 1 && sim.aumentoPrazo == 1, d);
            }
            VERIFICA(sim.criticas.tornaram == 3 * k + 1 && sim.criticas.deixaram == 3 * k + 1,
                     "as 3k+1 tarefas de Q tornam-se criticas e as 3k+1 de P deixam de ser");
            liberarResultadoSimulacao(&sim);
            cod = simularAtraso(p, &ord, &cpm, "Q0", 1, &sim);
            if (k < B - 1){
                snprintf(d, sizeof d, "k = %d: Q0 +1 -> 2^%d caminhos (P e Q), prazo igual", k, k + 1);
                VERIFICA(cod == SIMULACAO_SUCESSO && sim.caminhosDepois.quantidade == (1ULL << (k + 1)) &&
                         sim.caminhosMudaram == 1 && sim.aumentoPrazo == 0, d);
            } else {
                VERIFICA(cod == SIMULACAO_SUCESSO && sim.caminhosDepois.overflow && sim.caminhosMudaram == 1 &&
                         sim.aumentoPrazo == 0, "k = B: Q0 +1 -> saturada, mudou, prazo igual");
            }
            liberarResultadoSimulacao(&sim);
            liberarTudo(p, &ord, &cpm);
        }

        /* conferencia com enumeracao viavel: escada 12 (4096 caminhos) */
        conferirSimulacao(projetoEscada(12), "XA3", 1, 26, 1, NULL, NULL, "escada 2^12, XA3 +1 (2048 caminhos depois)");
    }

    /* ================================================================ */
    secao("projetos grandes: gerados 1k, 10k, 50k e 100k (E ~ 3V)");
    {
        const char *arquivos[] = {"build/projeto_1000.txt", "build/projeto_10000.txt",
                                  "build/projeto_50000.txt", "build/projeto_100000.txt"};
        int i;
        for (i = 0; i < 4; i++){
            ResultadoLeitura rl;
            pNoh nv;
            pVertice critica = NULL, folgada = NULL;
            p = lerProjeto(arquivos[i], &rl, NULL);
            snprintf(d, sizeof d, "%s carregado, Kahn e CPM", arquivos[i]);
            VERIFICA(p != NULL && preparar(p, &ord, &cpm), d);
            if (p == NULL) continue;
            for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
                pVertice v = (pVertice) nv->info;
                long long f = cpm.tempos[v->indice].folga;
                if (critica == NULL && f == 0) critica = v;
                if (folgada == NULL && f >= 2 && f < 1000000) folgada = v;
            }
            int folga = (int) cpm.tempos[folgada->indice].folga;
            double t = 0;
            char nome[96];
            snprintf(nome, sizeof nome, "%d tarefas, critica +5", quantidadeTarefas(p));
            t += simularGrande(p, &ord, &cpm, critica, 5, -1, nome);
            snprintf(nome, sizeof nome, "%d tarefas, folga %d, atraso %d (< folga)", quantidadeTarefas(p), folga, folga - 1);
            t += simularGrande(p, &ord, &cpm, folgada, folga - 1, 0, nome);
            snprintf(nome, sizeof nome, "%d tarefas, atraso = folga %d", quantidadeTarefas(p), folga);
            t += simularGrande(p, &ord, &cpm, folgada, folga, 1, nome);
            snprintf(nome, sizeof nome, "%d tarefas, atraso folga + 1", quantidadeTarefas(p));
            t += simularGrande(p, &ord, &cpm, folgada, folga + 1, 1, nome);
            printf("      %s: %d tarefas, %d dependencias; 4 simulacoes em %.4f s (-O0, verificador)\n",
                   arquivos[i], quantidadeTarefas(p), quantidadeDependencias(p), t);
            liberarTudo(p, &ord, &cpm);
        }
    }

    secao("projetos grandes: cadeia de 100.000 tarefas (todas criticas)");
    {
        int n = 100000, i, posicoes[3] = {0, 54321, 99999};
        p = projetoCadeia(n, 3);
        VERIFICA(p != NULL && preparar(p, &ord, &cpm) && contarTarefasCriticas(&cpm) == n, "cadeia: 100.000 criticas, T = 300.000");
        for (i = 0; i < 3; i++){
            char id[32];
            snprintf(id, sizeof id, "T%d", posicoes[i]);
            double t0 = agoraSegundos();
            cod = simularAtraso(p, &ord, &cpm, id, 7, &sim);
            double t1 = agoraSegundos();
            snprintf(d, sizeof d, "%s +7: prazo +7, unico caminho igual (1 -> 1), %d criticas (%.3f s)", id, n, t1 - t0);
            VERIFICA(cod == SIMULACAO_SUCESSO && sim.aumentoPrazo == 7 && sim.caminhosMudaram == 0 &&
                     sim.caminhosAntes.quantidade == 1 && sim.caminhosDepois.quantidade == 1 &&
                     sim.criticas.depois == n && tarefaDe(p, id)->duracao == 3, d);
            liberarResultadoSimulacao(&sim);
        }
        liberarTudo(p, &ord, &cpm);

        /* duracoes INT_MAX - 10: T > INT_MAX */
        p = projetoCadeia(n, INT_MAX - 10);
        VERIFICA(p != NULL && preparar(p, &ord, &cpm) && cpm.duracaoTotal == (long long) n * (INT_MAX - 10),
                 "cadeia com duracoes INT_MAX - 10: T = 214.748.363.700.000 (> INT_MAX)");
        cod = simularAtraso(p, &ord, &cpm, "T500", 10, &sim);
        VERIFICA(cod == SIMULACAO_SUCESSO && sim.duracaoSimulada == INT_MAX && sim.aumentoPrazo == 10 &&
                 sim.prazoSimulado == (long long) n * (INT_MAX - 10) + 10 && sim.caminhosMudaram == 0,
                 "T500 +10: duracao exatamente INT_MAX, prazo +10");
        liberarResultadoSimulacao(&sim);
        VERIFICA(simularAtraso(p, &ord, &cpm, "T500", 11, &sim) == SIMULACAO_ERRO_DURACAO_EXCEDIDA &&
                 tarefaDe(p, "T500")->duracao == INT_MAX - 10, "T500 +11: DURACAO_EXCEDIDA, nada alterado");
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("integracao: ProjetoApp --atraso");
    {
        unsigned long long arqEx = assinaturaArquivo("Testes/exemplo_enunciado.txt");
        unsigned long long arqRa = assinaturaArquivo("Testes/Entradas/projeto_rastreamento.txt");
        char esperado[8192];
        s = executarApp("Testes/exemplo_enunciado.txt --atraso D 3", "build/app_sim_D3.txt");
        snprintf(esperado, sizeof esperado, "%s%s", CABECALHO_EXEMPLO, BLOCO_D3);
        VERIFICA(s == 0 && arquivoIgual("build/app_sim_D3.txt", esperado), "exemplo --atraso D 3: saida completa exata, codigo 0");
        s = executarApp("Testes/exemplo_enunciado.txt --atraso D 2 --resumo", "build/app_sim_D2r.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_D2r.txt", BLOCO_D2_RESUMO) &&
                 arquivoContem("build/app_sim_D2r.txt", "Tempo da simulacao") &&
                 !arquivoContem("build/app_sim_D2r.txt", "Caminho 1"),
                 "exemplo --atraso D 2 --resumo: bloco exato, tempos, sem enumeracao");
        s = executarApp("Testes/Entradas/projeto_rastreamento.txt --atraso F 1", "build/app_sim_F1.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_F1.txt", "Novo prazo:     34\n") &&
                 arquivoContem("build/app_sim_F1.txt", "CAMINHOS CRITICOS DEPOIS\n\n"
                               "Caminho 1: A -> B -> E -> H -> L -> M -> N -> P -> Q -> R\n"
                               "Caminho 2: A -> B -> F -> H -> L -> M -> N -> P -> Q -> R\nDuracao: 34\n\nTotal: 2\n") &&
                 arquivoContem("build/app_sim_F1.txt", "Prazo final mudou: NAO\nCaminhos criticos mudaram: SIM\n") &&
                 arquivoContem("build/app_sim_F1.txt", "Tornaram-se criticas (1): F\nDeixaram de ser criticas (0): nenhuma\n"),
                 "rastreamento --atraso F 1: prazo 34, dois caminhos, F torna-se critica");
        s = executarApp("Testes/Entradas/projeto_rastreamento.txt --atraso F 2", "build/app_sim_F2.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_F2.txt", "Novo prazo:     35\nAumento:        1\n") &&
                 arquivoContem("build/app_sim_F2.txt", "CAMINHOS CRITICOS DEPOIS\n\n"
                               "Caminho 1: A -> B -> F -> H -> L -> M -> N -> P -> Q -> R\nDuracao: 35\n\nTotal: 1\n") &&
                 arquivoContem("build/app_sim_F2.txt", "Tornaram-se criticas (1): F\nDeixaram de ser criticas (1): E\n"),
                 "rastreamento --atraso F 2: prazo 35, caminho substituido, F entra e E sai");
        s = executarApp("Testes/Entradas/projeto_rastreamento.txt --atraso F 0 --resumo", "build/app_sim_F0.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_F0.txt", "Prazo final mudou: NAO\nCaminhos criticos mudaram: NAO\n"),
                 "rastreamento F 0 --resumo: nada muda");
        s = executarApp("Testes/Entradas/projeto_rastreamento.txt --atraso H 3 --resumo", "build/app_sim_H3.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_H3.txt", "Novo prazo:     37\n") &&
                 arquivoContem("build/app_sim_H3.txt", "Prazo final mudou: SIM\nCaminhos criticos mudaram: NAO\n"),
                 "rastreamento H 3 --resumo: prazo 37, caminho igual");

        /* argumentos invalidos -> 2 */
        struct { const char *args; const char *mensagem; } inv[] = {
            {"Testes/exemplo_enunciado.txt --atraso Z 3", "a tarefa \"Z\" nao existe"},
            {"Testes/exemplo_enunciado.txt --atraso d 3", "a tarefa \"d\" nao existe"},
            {"Testes/exemplo_enunciado.txt --atraso D -1", "atraso negativo"},
            {"Testes/exemplo_enunciado.txt --atraso D 3abc", "atraso invalido"},
            {"Testes/exemplo_enunciado.txt --atraso D 3.5", "atraso invalido"},
            {"Testes/exemplo_enunciado.txt --atraso D \"\"", "atraso invalido"},
            {"Testes/exemplo_enunciado.txt --atraso D 2147483648", "acima do limite"},
            {"Testes/exemplo_enunciado.txt --atraso D 2147483646", "ultrapassar o limite de 2147483647"},
            {"Testes/exemplo_enunciado.txt --atraso \"\" 3", "informe o identificador"},
            {"Testes/exemplo_enunciado.txt --atraso --resumo 3", "informe o identificador"},
            {"Testes/exemplo_enunciado.txt --atraso", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --atraso D", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --atraso D 3 4", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --atraso D 3 --resumo x", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --atraso D 3 --resumo --resumo", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --atraso D 3 --gantt", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --atraso D 3 --html x.html", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --gantt --atraso D 3", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --resumo --atraso D 3", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --atraso D 3 --atraso B 1", "Uso: ProjetoApp"},
            {"Testes/exemplo_enunciado.txt --ATRASO D 3", "Uso: ProjetoApp"},
            {"--atraso D 3", "Uso: ProjetoApp"}};
        int i, n = (int) (sizeof inv / sizeof inv[0]), okInv = 1;
        for (i = 0; i < n; i++){
            s = executarApp(inv[i].args, "build/app_sim_uso.txt");
            if (s != 2 || !arquivoContem("build/app_sim_uso.txt", inv[i].mensagem) ||
                arquivoContem("build/app_sim_uso.txt", "SIMULACAO DE ATRASO")){
                okInv = 0;
                printf("      falhou: [%s] -> %d\n", inv[i].args, s);
            }
        }
        snprintf(d, sizeof d, "%d chamadas invalidas (id inexistente, atraso negativo/invalido/excedido, soma > INT_MAX, incompletas, excedentes, combinacoes): 2", n);
        VERIFICA(okInv, d);
        s = executarApp("Testes/exemplo_enunciado.txt --atraso D 2147483645 --resumo", "build/app_sim_lim.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_lim.txt", "Nova duracao:     2147483647\n") &&
                 arquivoContem("build/app_sim_lim.txt", "Novo prazo:     2147483654\n"),
                 "atraso no limite: duracao INT_MAX, prazo 2.147.483.654 (> INT_MAX)");
        s = executarApp("Testes/exemplo_enunciado.txt --atraso D +3", "build/app_sim_mais.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_mais.txt", "Atraso aplicado:  3\n"), "\"+3\" aceito (mesma regra das duracoes)");

        /* ciclo: 4, sem simulacao */
        s = executarApp("Testes/Entradas/ciclo.txt --atraso C 1", "build/app_sim_ciclo.txt");
        VERIFICA(s == 4 && arquivoContem("build/app_sim_ciclo.txt", "Ciclo: C -> E -> C") &&
                 !arquivoContem("build/app_sim_ciclo.txt", "SIMULACAO"), "projeto ciclico: codigo 4, nenhuma simulacao");
        s = executarApp("Testes/Entradas/ciclo.txt --atraso Z 1", "build/app_sim_ciclo2.txt");
        VERIFICA(s == 4, "ciclo tem prioridade sobre id inexistente: 4");
        s = executarApp("Testes/Entradas/invalido_dependencia.txt --atraso A 1", "build/app_sim_inv.txt");
        VERIFICA(s == 1, "arquivo invalido: 1");

        /* erros de escrita: stdout num arquivo somente leitura */
        s = executarAppSaidaSomenteLeitura("Testes/exemplo_enunciado.txt --atraso D 3", "build/app_sim_esc.txt");
        VERIFICA(s == 6 && arquivoContem("build/app_sim_esc.txt", "INCOMPLETA"),
                 "modo completo com saida ilegivel: 6, simulacao INCOMPLETA");
        s = executarAppSaidaSomenteLeitura("Testes/exemplo_enunciado.txt --atraso D 3 --resumo", "build/app_sim_esc2.txt");
        VERIFICA(s == 6 && arquivoContem("build/app_sim_esc2.txt", "INCOMPLETA"),
                 "resumo: erro detectado no fflush -> 6 (nao conclui com sucesso)");
        s = executarAppSaidaSomenteLeitura("Testes/Entradas/ciclo.txt --atraso C 1", "build/app_sim_esc3.txt");
        VERIFICA(s == 4, "ciclo com saida ilegivel: 4 preservado");
        s = executarAppSaidaSomenteLeitura("Testes/exemplo_enunciado.txt --atraso Z 1", "build/app_sim_esc4.txt");
        VERIFICA(s == 2, "id inexistente com saida ilegivel: 2 preservado");

        /* modos anteriores inalterados */
        s = executarApp("Testes/exemplo_enunciado.txt --resumo", "build/app_sim_resumo_antigo.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_resumo_antigo.txt", "Caminhos criticos (contados, nao listados): 1\n") &&
                 !arquivoContem("build/app_sim_resumo_antigo.txt", "SIMULACAO"), "--resumo sem --atraso inalterado");
        s = executarApp("Testes/exemplo_enunciado.txt", "build/app_sim_padrao_antigo.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_sim_padrao_antigo.txt", "RELATORIO DO PROJETO (CPM)") &&
                 !arquivoContem("build/app_sim_padrao_antigo.txt", "SIMULACAO"), "modo padrao sem --atraso inalterado");

        /* simulacao grande pelo app (resumo) */
        double t0 = agoraSegundos();
        s = executarApp("build/projeto_100000.txt --atraso T50000 1000 --resumo", "build/app_sim_100k.txt");
        double t1 = agoraSegundos();
        VERIFICA(s == 0 && arquivoContem("build/app_sim_100k.txt", "Planejamento anterior preservado (duracao de T50000"),
                 "projeto de 100.000 tarefas --atraso T50000 1000 --resumo: codigo 0");
        printf("      app 100k --atraso --resumo: %.2f s (processo inteiro, -O2)\n", t1 - t0);

        VERIFICA(assinaturaArquivo("Testes/exemplo_enunciado.txt") == arqEx &&
                 assinaturaArquivo("Testes/Entradas/projeto_rastreamento.txt") == arqRa,
                 "arquivos de entrada intactos apos todas as simulacoes");
    }

    /* ---------------------------------------------------------------- */
    secao("verificador de memoria");
    VERIFICA(memVivos == vivosInicio, "nenhum bloco restante");
    VERIFICA(memErros == 0, "nenhuma liberacao invalida ou dupla");
    printf("    casos com referencia: %ld (%ld caminhos)\n", casosReferencia, caminhosReferencia);
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld, ainda vivos: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas, memVivos);

    memLiberarTabela();
    return resumoTestes("testeSimulacao");
}
