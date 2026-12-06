/* Testes dos caminhos criticos - Fase 6, RF3 (parte 2). Modulo: CPM/
   (arestaCritica, inicio/fimCaminhoCritico, validarEntradasCaminhosCPM,
   contarCaminhosCriticos, enumerarCaminhosCriticos, imprimirCaminhoCritico,
   mostrarCaminhosCriticos, escreverContagemCaminhos) e ProjetoApp.

   Tres tipos de verificacao:
   - caminhos ESPERADOS conhecidos (calculados a mao), na ordem de saida;
   - validacao matematica generica de cada caminho enumerado
     (caminhoValido): >= 1 vertice; comeca numa tarefa critica sem
     predecessores com ES 0; termina numa tarefa critica sem sucessores com
     EF = total; so tarefas com folga 0; so arestas EXISTENTES (procuradas
     na lista de sucessores); EF(u) == ES(v) em cada transicao; sem vertice
     repetido; soma das duracoes == duracao total; e, no conjunto, nenhum
     caminho repetido. Ela NAO usa arestaCritica (confere as condicoes
     direto nos tempos);
   - REFERENCIA independente (so grafos pequenos): forca bruta sobre TODOS
     os caminhos completos fonte -> sumidouro do grafo, somando as duracoes
     e ficando com os de soma maxima. Nao usa folgas, ES/EF nem a regra das
     arestas criticas; compara o CONJUNTO de caminhos, nao so a quantidade.

   Executar a partir de Projeto_CPM/ (usa Testes/... e build/...). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../CPM/CPM.h"              /* traz o Projeto e o grafo */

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

pVertice vert(pDProjeto p, const char *id){ return buscarVerticeTarefa(p, id); }

int tarefa(pDProjeto p, const char *id, int d){ return incluirTarefa(p, id, "t", d) == PROJETO_SUCESSO; }
int dep(pDProjeto p, const char *a, const char *b){ return incluirDependencia(p, a, b) == PROJETO_SUCESSO; }

/* "Escada" de k ramificacoes binarias sucessivas:
     X0 -> A0 -> X1, X0 -> B0 -> X1, ..., X(k-1) -> {A,B}(k-1) -> Xk
   todas as tarefas com duracao d (ramos iguais: todos criticos).
   sumidouros = 1: tambem X_i -> S_i (i = 0..k), duracao obrigatoriamente 0
   (todos os caminhos fonte -> sumidouro tem soma 0 e sao criticos).
   Caminhos: sem sumidouros 2^k; com sumidouros sum_{i=0..k} 2^i = 2^(k+1) - 1. */
pDProjeto projetoEscada(int k, int d, int sumidouros){
    char a[32], b[32];
    int i, ok = 1;
    pDProjeto p = criarProjeto();
    if (p == NULL) return NULL;
    for (i = 0; i <= k && ok; i++){
        snprintf(a, sizeof a, "X%d", i);
        ok = tarefa(p, a, d);
        if (i < k){
            snprintf(a, sizeof a, "A%d", i); ok = ok && tarefa(p, a, d);
            snprintf(a, sizeof a, "B%d", i); ok = ok && tarefa(p, a, d);
        }
        if (sumidouros){ snprintf(a, sizeof a, "S%d", i); ok = ok && tarefa(p, a, d); }
    }
    for (i = 0; i < k && ok; i++){
        char x[32], y[32];
        snprintf(x, sizeof x, "X%d", i); snprintf(y, sizeof y, "X%d", i + 1);
        snprintf(a, sizeof a, "A%d", i); snprintf(b, sizeof b, "B%d", i);
        ok = dep(p, x, a) && dep(p, a, y) && dep(p, x, b) && dep(p, b, y);
    }
    for (i = 0; i <= k && sumidouros && ok; i++){
        snprintf(a, sizeof a, "X%d", i); snprintf(b, sizeof b, "S%d", i);
        ok = dep(p, a, b);
    }
    if (!ok){ destruirProjeto(p); return NULL; }
    return p;
}

pDProjeto projetoCadeia(int n, int d){
    pDProjeto p = criarProjeto();
    char id[32], ant[32];
    int i;
    for (i = 0; i < n; i++){
        snprintf(id, sizeof id, "T%d", i);
        if (!tarefa(p, id, d >= 0 ? d : (int) ((unsigned) i * 7u % 11u))){ destruirProjeto(p); return NULL; }
    }
    for (i = 1; i < n; i++){
        snprintf(ant, sizeof ant, "T%d", i - 1);
        snprintf(id, sizeof id, "T%d", i);
        if (!dep(p, ant, id)){ destruirProjeto(p); return NULL; }
    }
    return p;
}

/* numero de bits de ULLONG_MAX, sem presumir 64 */
int bitsULL(void){
    int b = 0;
    unsigned long long x;
    for (x = ULLONG_MAX; x != 0; x >>= 1) b++;
    return b;
}

/* ordena (Kahn) e calcula o CPM; 1 se tudo deu certo */
int preparar(pDProjeto p, pResultadoOrdenacao ord, pResultadoCPM cpm){
    iniciarResultadoCPM(cpm);
    if (ordenacaoTopologica(p->grafo, ord) != GRAFO_SUCESSO) return 0;
    return calcularCPM(p, ord, cpm) == CPM_SUCESSO;
}
void liberarTudo(pDProjeto p, pResultadoOrdenacao ord, pResultadoCPM cpm){
    liberarResultadoCPM(cpm);
    liberarResultadoOrdenacao(ord);
    destruirProjeto(p);
}

/* ================================================================== */
/* assinaturas (preservacao de projeto, ordenacao e CPM)               */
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
        MISTURA((uintptr_t) t->id); MISTURA(t->duracao); MISTURA(t->duracaoOriginal);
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

/* ================================================================== */
/* coletor: funcao de processamento dos testes                         */
/* ================================================================== */
typedef struct {
    pDProjeto            p;
    const ResultadoCPM  *cpm;
    char                *marca;          /* V posicoes (vertices repetidos) */
    long                 recebidos;
    long                 invalidos;
    long                 maiorComprimento;
    /* textos "A>C>E>F" (capacidade fixa; NULL = nao guarda) */
    char               **textos;
    long                 capTextos, nTextos;
    /* hashes dos caminhos (distincao em casos grandes; NULL = nao guarda) */
    unsigned long long  *hashes;
    long                 capHashes, nHashes;
    /* controle do retorno */
    long                 interromperEm;  /* 0 = nunca */
    long                 errarEm;        /* 0 = nunca */
    int                  retornoErro;
} Coletor;

void iniciarColetor(Coletor *c, pDProjeto p, const ResultadoCPM *cpm, long capTextos, long capHashes){
    int V = quantidadeTarefas(p);
    memset(c, 0, sizeof *c);
    c->p = p; c->cpm = cpm;
    c->marca = malloc((size_t) (V > 0 ? V : 1));
    memset(c->marca, 0, (size_t) (V > 0 ? V : 1));
    if (capTextos > 0){ c->textos = malloc(sizeof(char *) * (size_t) capTextos); c->capTextos = capTextos; }
    if (capHashes > 0){ c->hashes = malloc(sizeof(unsigned long long) * (size_t) capHashes); c->capHashes = capHashes; }
    c->retornoErro = CPM_CAMINHO_ERRO;
}
void liberarColetor(Coletor *c){
    long i;
    for (i = 0; i < c->nTextos; i++) free(c->textos[i]);
    free(c->textos); free(c->hashes); free(c->marca);
    c->textos = NULL; c->hashes = NULL; c->marca = NULL; c->nTextos = c->nHashes = 0;
}

/* validacao matematica de UM caminho (itens 1 a 8; o 9 e conferido no conjunto) */
int caminhoValido(Coletor *c, pVertice const *cam, int n){
    const ResultadoCPM *cpm = c->cpm;
    long long soma = 0;
    int i, ok = 1;
    if (n < 1 || cam == NULL) return 0;                                         /* 1 */
    const TemposTarefa *ti = buscarTemposVertice(cpm, cam[0]);
    const TemposTarefa *tf = buscarTemposVertice(cpm, cam[n - 1]);
    if (ti == NULL || tf == NULL) return 0;
    if (cam[0]->grauEntrada != 0 || ti->folga != 0 || ti->ES != 0) ok = 0;      /* 2 */
    if (cam[n - 1]->grau != 0 || tf->folga != 0 || tf->EF != cpm->duracaoTotal) ok = 0; /* 3 */
    for (i = 0; i < n; i++){
        const TemposTarefa *t = buscarTemposVertice(cpm, cam[i]);
        if (t == NULL) return 0;
        if (t->folga != 0) ok = 0;                                              /* 4 */
        if (c->marca[cam[i]->indice]) ok = 0;                                   /* 7 */
        c->marca[cam[i]->indice] = 1;
        soma += ((pTarefa) cam[i]->id)->duracao;
        if (i > 0){
            pNoh na;
            int existe = 0;
            for (na = cam[i - 1]->listaAdjacencias->primeiro; na != NULL && !existe; na = na->prox)
                if ((pVertice) na->info == cam[i]) existe = 1;
            if (!existe) ok = 0;                                                /* 5 */
            if (buscarTemposVertice(cpm, cam[i - 1])->EF != t->ES) ok = 0;      /* 6 */
        }
    }
    for (i = 0; i < n; i++) c->marca[cam[i]->indice] = 0;
    if (soma != cpm->duracaoTotal) ok = 0;                                      /* 8 */
    return ok;
}

unsigned long long hashCaminho(pVertice const *cam, int n){
    unsigned long long h = 1469598103934665603ULL;
    int i;
    for (i = 0; i < n; i++) MISTURA((uintptr_t) cam[i]);
    MISTURA(n);
    return h;
}

int coletar(pVertice const *cam, int n, void *contexto){
    Coletor *c = (Coletor *) contexto;
    c->recebidos++;
    if (!caminhoValido(c, cam, n)) c->invalidos++;
    if (n > c->maiorComprimento) c->maiorComprimento = n;
    if (c->textos != NULL && c->nTextos < c->capTextos){
        size_t tam = 1;
        int i;
        for (i = 0; i < n; i++) tam += strlen(((pTarefa) cam[i]->id)->id) + 1;
        char *s = malloc(tam);
        s[0] = '\0';
        for (i = 0; i < n; i++){
            if (i > 0) strcat(s, ">");
            strcat(s, ((pTarefa) cam[i]->id)->id);
        }
        c->textos[c->nTextos++] = s;
    }
    if (c->hashes != NULL && c->nHashes < c->capHashes)
        c->hashes[c->nHashes++] = hashCaminho(cam, n);
    if (c->errarEm > 0 && c->recebidos == c->errarEm) return c->retornoErro;
    if (c->interromperEm > 0 && c->recebidos == c->interromperEm) return CPM_CAMINHO_INTERROMPER;
    return CPM_CAMINHO_CONTINUAR;
}

/* so conta (para os casos grandes e para as falhas de alocacao: nao aloca) */
typedef struct { long long recebidos; long long maiorComprimento; long long somaComprimentos; } Contador;
int contarApenas(pVertice const *cam, int n, void *contexto){
    Contador *c = (Contador *) contexto;
    (void) cam;
    c->recebidos++;
    c->somaComprimentos += n;
    if (n > c->maiorComprimento) c->maiorComprimento = n;
    return CPM_CAMINHO_CONTINUAR;
}

int comparaTexto(const void *a, const void *b){ return strcmp(*(char *const *) a, *(char *const *) b); }
int comparaULL(const void *a, const void *b){
    unsigned long long x = *(const unsigned long long *) a, y = *(const unsigned long long *) b;
    return (x > y) - (x < y);
}
/* 1 se nao ha caminhos repetidos (ordena uma copia dos ponteiros) */
int textosDistintos(char **t, long n){
    long i;
    int ok = 1;
    char **copia = malloc(sizeof(char *) * (size_t) (n > 0 ? n : 1));
    memcpy(copia, t, sizeof(char *) * (size_t) n);
    qsort(copia, (size_t) n, sizeof(char *), comparaTexto);
    for (i = 1; i < n; i++) if (strcmp(copia[i - 1], copia[i]) == 0) ok = 0;
    free(copia);
    return ok;
}
int hashesDistintos(unsigned long long *h, long n){
    long i;
    qsort(h, (size_t) n, sizeof *h, comparaULL);
    for (i = 1; i < n; i++) if (h[i - 1] == h[i]) return 0;
    return 1;
}

/* ================================================================== */
/* referencia independente: forca bruta (so grafos pequenos)           */
/* ================================================================== */
typedef struct {
    char    **textos;   long n, cap;
    long long *somas;
    long long  maior;
    pVertice   pilha[64];
} Referencia;

/* todos os caminhos de v ate um sumidouro (recursao: so testes pequenos) */
void referenciaVisitar(Referencia *r, pVertice v, int prof, long long soma){
    pNoh na;
    r->pilha[prof] = v;
    soma += ((pTarefa) v->id)->duracao;
    if (v->listaAdjacencias->primeiro == NULL){
        size_t tam = 1;
        int i;
        for (i = 0; i <= prof; i++) tam += strlen(((pTarefa) r->pilha[i]->id)->id) + 1;
        char *s = malloc(tam);
        s[0] = '\0';
        for (i = 0; i <= prof; i++){
            if (i > 0) strcat(s, ">");
            strcat(s, ((pTarefa) r->pilha[i]->id)->id);
        }
        if (r->n < r->cap){ r->textos[r->n] = s; r->somas[r->n] = soma; r->n++; }
        else free(s);
        if (soma > r->maior) r->maior = soma;
        return;
    }
    for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox)
        referenciaVisitar(r, (pVertice) na->info, prof + 1, soma);
}

/* devolve em *saida os caminhos fonte->sumidouro de soma maxima (ordenados)
   e em *maior essa soma; quantidade em *n */
void referenciaCaminhosCriticos(pDProjeto p, long cap, char ***saida, long *n, long long *maior){
    Referencia r;
    pNoh nv;
    long i, k = 0;
    r.textos = malloc(sizeof(char *) * (size_t) cap);
    r.somas  = malloc(sizeof(long long) * (size_t) cap);
    r.n = 0; r.cap = cap; r.maior = 0;
    for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        if (v->listaPredecessores->primeiro == NULL)
            referenciaVisitar(&r, v, 0, 0);
    }
    for (i = 0; i < r.n; i++){
        if (r.somas[i] == r.maior) r.textos[k++] = r.textos[i];
        else free(r.textos[i]);
    }
    free(r.somas);
    qsort(r.textos, (size_t) k, sizeof(char *), comparaTexto);
    *saida = r.textos; *n = k; *maior = r.maior;
}

/* compara o conjunto enumerado (textos do coletor) com a referencia */
int conjuntosIguais(Coletor *c, char **ref, long nRef){
    long i;
    int ok = 1;
    if (c->nTextos != nRef) return 0;
    char **copia = malloc(sizeof(char *) * (size_t) (nRef > 0 ? nRef : 1));
    memcpy(copia, c->textos, sizeof(char *) * (size_t) nRef);
    qsort(copia, (size_t) nRef, sizeof(char *), comparaTexto);
    for (i = 0; i < nRef; i++) if (strcmp(copia[i], ref[i]) != 0) ok = 0;
    free(copia);
    return ok;
}
void liberarTextos(char **t, long n){ long i; for (i = 0; i < n; i++) free(t[i]); free(t); }

/* ================================================================== */
/* caso completo: conta, enumera, valida e compara com o esperado e com */
/* a referencia; confere que nada foi alterado                          */
/* ================================================================== */
long casosConferidos = 0, caminhosConferidos = 0;

/* esperado: caminhos na ORDEM de saida, separados por '|' ("" = nenhum);
   NULL = nao compara com um texto fixo (so com a referencia) */
int conferirCaminhos(pDProjeto p, const char *esperado, const char *nome){
    ResultadoOrdenacao ord;
    ResultadoCPM cpm;
    ContagemCaminhos cont, proc;
    Coletor col;
    char descricao[200];
    int ok = 1, codC, codE;

    if (p == NULL || !preparar(p, &ord, &cpm)){
        snprintf(descricao, sizeof descricao, "%s: projeto montado, Kahn e CPM", nome);
        VERIFICA(0, descricao);
        return 0;
    }
    unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord), ac = assinaturaCPM(&cpm);

    codC = contarCaminhosCriticos(p, &ord, &cpm, &cont);
    iniciarColetor(&col, p, &cpm, 5000, 0);
    codE = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);

    if (codC != CPM_SUCESSO || codE != CPM_SUCESSO) ok = 0;
    if (cont.overflow || proc.overflow || cont.quantidade != proc.quantidade ||
        (long) proc.quantidade != col.recebidos) ok = 0;                  /* contagem == enumeracao */
    if (col.invalidos != 0) ok = 0;                    /* itens 1 a 8 */
    if (!textosDistintos(col.textos, col.nTextos)) ok = 0;                 /* item 9 */

    if (esperado != NULL){
        char junto[4096];
        long i;
        junto[0] = '\0';
        for (i = 0; i < col.nTextos; i++){
            if (i > 0) strcat(junto, "|");
            strcat(junto, col.textos[i]);
        }
        if (strcmp(junto, esperado) != 0){
            printf("      %s: obtido \"%s\", esperado \"%s\"\n", nome, junto, esperado);
            ok = 0;
        }
    }

    /* referencia independente (forca bruta), so se o projeto tem tarefas */
    if (quantidadeTarefas(p) > 0){
        char **ref; long nRef; long long maior;
        referenciaCaminhosCriticos(p, 5000, &ref, &nRef, &maior);
        if (maior != cpm.duracaoTotal || !conjuntosIguais(&col, ref, nRef)) ok = 0;
        liberarTextos(ref, nRef);
    } else if (col.recebidos != 0) ok = 0;

    if (assinaturaProjeto(p) != ap || assinaturaOrdenacao(&ord) != ao || assinaturaCPM(&cpm) != ac) ok = 0;

    snprintf(descricao, sizeof descricao, "%s: %ld caminho(s) validos, contagem == enumeracao == referencia%s",
             nome, col.recebidos, esperado != NULL ? " == esperado" : "");
    VERIFICA(ok, descricao);
    casosConferidos++;
    caminhosConferidos += col.recebidos;
    liberarColetor(&col);
    liberarTudo(p, &ord, &cpm);
    return ok;
}

/* contagem (sem enumerar) de um projeto */
ContagemCaminhos contar(pDProjeto p, int *codigo){
    ResultadoOrdenacao ord; ResultadoCPM cpm; ContagemCaminhos c;
    iniciarContagemCaminhos(&c);
    *codigo = preparar(p, &ord, &cpm) ? contarCaminhosCriticos(p, &ord, &cpm, &c) : -99;
    liberarResultadoCPM(&cpm);
    liberarResultadoOrdenacao(&ord);
    return c;
}

/* ================================================================== */
/* programa principal                                                  */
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
/* executa o app com o stdout num arquivo aberto SO PARA LEITURA ("1<"): as
   escritas ficam no buffer e a falha so aparece ao descarrega-lo (fflush).
   stderr vai para "erros". Devolve o codigo de saida. */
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
const char *lerArquivoSemCR(const char *caminho){
    static char buf[1 << 16];
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) return "";
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    size_t i, j = 0;
    for (i = 0; i < n; i++)
        if (buf[i] != '\r') buf[j++] = buf[i];
    buf[j] = '\0';
    return buf;
}
int arquivoContem(const char *caminho, const char *trecho){
    return strstr(lerArquivoSemCR(caminho), trecho) != NULL;
}
/* grava a escada como arquivo de entrada (ids X, A, B) */
void gravarEscada(const char *caminho, int k, int d){
    FILE *f = fopen(caminho, "wb");
    int i;
    for (i = 0; i <= k; i++){
        if (i == 0) fprintf(f, "X0 ; x ; %d ;\n", d);
        else        fprintf(f, "X%d ; x ; %d ; A%d,B%d\n", i, d, i - 1, i - 1);
        if (i < k)  fprintf(f, "A%d ; a ; %d ; X%d\nB%d ; b ; %d ; X%d\n", i, d, i, i, d, i);
    }
    fclose(f);
}

/* falha forcada em cada alocacao de contar / enumerar / mostrar */
void falhasEmCadaPosicao(pDProjeto p, const char *nome){
    ResultadoOrdenacao ord; ResultadoCPM cpm; ContagemCaminhos c, ref, proc;
    Contador cont;
    int k, cod, ok = 1;
    long alocC, alocE, alocM, vivos;
    char descricao[160];
    preparar(p, &ord, &cpm);
    vivos = memVivos;

    memIniciarCenario(0); cod = contarCaminhosCriticos(p, &ord, &cpm, &ref); alocC = memContador;
    if (cod != CPM_SUCESSO) ok = 0;
    for (k = 1; k <= alocC; k++){
        c.quantidade = 77; c.overflow = 1;
        memIniciarCenario(k);
        cod = contarCaminhosCriticos(p, &ord, &cpm, &c);
        memIniciarCenario(0);
        if (cod != CPM_ERRO_MEMORIA || c.quantidade != 0 || c.overflow != 0 || memVivos != vivos) ok = 0;
    }

    memset(&cont, 0, sizeof cont);
    memIniciarCenario(0); cod = enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &cont, &proc); alocE = memContador;
    if (cod != CPM_SUCESSO || proc.quantidade != ref.quantidade) ok = 0;
    for (k = 1; k <= alocE; k++){
        memset(&cont, 0, sizeof cont);
        proc.quantidade = 77;
        memIniciarCenario(k);
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &cont, &proc);
        memIniciarCenario(0);
        /* a falta de memoria acontece ANTES do primeiro caminho */
        if (cod != CPM_ERRO_MEMORIA || cont.recebidos != 0 || proc.quantidade != 0 || memVivos != vivos) ok = 0;
    }

    FILE *f = fopen("build/teste_caminhos_falha.txt", "wb");
    memIniciarCenario(0); cod = mostrarCaminhosCriticos(p, &ord, &cpm, f, &proc); alocM = memContador;
    if (cod != CPM_SUCESSO) ok = 0;
    for (k = 1; k <= alocM; k++){
        memIniciarCenario(k);
        cod = mostrarCaminhosCriticos(p, &ord, &cpm, f, &proc);
        memIniciarCenario(0);
        if (cod != CPM_ERRO_MEMORIA || proc.quantidade != 0 || memVivos != vivos) ok = 0;
    }
    fclose(f);

    printf("      %s: alocacoes contar %ld, enumerar %ld, mostrar %ld; cada uma forcada a falhar\n",
           nome, alocC, alocE, alocM);
    snprintf(descricao, sizeof descricao, "%s: CPM_ERRO_MEMORIA, nada entregue, nada restante", nome);
    VERIFICA(ok && alocC == 2 && alocE == 3 && alocM == 3, descricao);
    liberarResultadoCPM(&cpm);
    liberarResultadoOrdenacao(&ord);
}

int main(void){

    printf("== testeCaminhosCriticos (contagem e enumeracao dos caminhos criticos - Fase 6) ==\n");
    long vivosInicio = memVivos;
    pDProjeto p;
    ResultadoOrdenacao ord;
    ResultadoCPM cpm;
    ContagemCaminhos cont, proc;
    Coletor col;
    int cod;
    const int B = bitsULL();

    /* ================================================================ */
    secao("exemplo do professor: exatamente A -> C -> E -> F");
    {
        conferirCaminhos(montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS), "A>C>E>F", "exemplo montado");
        ResultadoLeitura rl;
        conferirCaminhos(lerProjeto("Testes/exemplo_enunciado.txt", &rl, NULL), "A>C>E>F", "exemplo do arquivo");
        conferirCaminhos(lerProjeto("Testes/Entradas/fora_de_ordem.txt", &rl, NULL), "A>C>E>F", "exemplo fora de ordem");

        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        preparar(p, &ord, &cpm);
        VERIFICA(arestaCritica(&cpm, vert(p, "A"), vert(p, "C")) == 1 &&
                 arestaCritica(&cpm, vert(p, "C"), vert(p, "E")) == 1 &&
                 arestaCritica(&cpm, vert(p, "E"), vert(p, "F")) == 1, "A->C, C->E, E->F criticas");
        VERIFICA(arestaCritica(&cpm, vert(p, "A"), vert(p, "D")) == 0 &&
                 arestaCritica(&cpm, vert(p, "B"), vert(p, "D")) == 0 &&
                 arestaCritica(&cpm, vert(p, "D"), vert(p, "E")) == 0, "A->D, B->D, D->E nao criticas");
        VERIFICA(inicioCaminhoCritico(&cpm, vert(p, "A")) == 1 && inicioCaminhoCritico(&cpm, vert(p, "B")) == 0 &&
                 inicioCaminhoCritico(&cpm, vert(p, "C")) == 0, "inicio: so A (B tem folga, C tem predecessor)");
        VERIFICA(fimCaminhoCritico(&cpm, vert(p, "F")) == 1 && fimCaminhoCritico(&cpm, vert(p, "E")) == 0,
                 "fim: so F");
        contarCaminhosCriticos(p, &ord, &cpm, &cont);
        VERIFICA(cont.quantidade == 1 && cont.overflow == 0, "contagem 1");
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("casos conhecidos");
    conferirCaminhos(montarProjeto("X:5", ""), "X", "uma tarefa critica");
    conferirCaminhos(montarProjeto("X:0", ""), "X", "uma tarefa de duracao zero");
    conferirCaminhos(montarProjeto("A:3,B:4,C:5", "A>B,B>C"), "A>B>C", "cadeia");
    conferirCaminhos(montarProjeto("A:2,B:3,C:3,D:1", "A>B,A>C,B>D,C>D"), "A>B>D|A>C>D", "duas ramificacoes iguais");
    conferirCaminhos(montarProjeto("A:2,B:3,C:1,D:1", "A>B,A>C,B>D,C>D"), "A>B>D", "ramificacao com alternativa nao critica");
    conferirCaminhos(montarProjeto("A:1,B:2,C:2,D:1,E:3,F:3,G:1", "A>B,A>C,B>D,C>D,D>E,D>F,E>G,F>G"),
                     "A>B>D>E>G|A>B>D>F>G|A>C>D>E>G|A>C>D>F>G", "ramificacoes e convergencias (vertices compartilhados)");
    conferirCaminhos(montarProjeto("S:1,P:2,Q:2,R:1,M:2,T:1,U:2", "S>P,S>Q,S>R,P>M,Q>M,R>M,M>T,M>U"),
                     "S>P>M>U|S>Q>M>U", "varios caminhos compartilhando S e M; ramos nao criticos");
    conferirCaminhos(montarProjeto("A:2,B:2,C:3,D:1", "A>C,B>C,D>C"), "A>C|B>C", "varias tarefas iniciais");
    conferirCaminhos(montarProjeto("A:2,B:3,C:3,D:1", "A>B,A>C,A>D"), "A>B|A>C", "varias tarefas finais");
    conferirCaminhos(montarProjeto("A:2,B:3,C:4,D:1", "A>B,C>D"), "A>B|C>D", "componentes desconectados, mesma duracao");
    conferirCaminhos(montarProjeto("A:2,B:3,C:1,D:1", "A>B,C>D"), "A>B", "componentes desconectados, duracoes diferentes");
    conferirCaminhos(montarProjeto("A:4,B:4,C:2", ""), "A|B", "tarefas independentes de mesma duracao");
    conferirCaminhos(montarProjeto("A:4,B:3", ""), "A", "tarefas independentes de duracoes diferentes");
    {
        /* A e C criticas, mas A -> C nao e critica (EF(A) = 1, ES(C) = 6) */
        conferirCaminhos(montarProjeto("A:1,B:5,C:1", "A>B,B>C,A>C"), "A>B>C", "criticas ligadas por aresta nao critica");
        p = montarProjeto("A:1,B:5,C:1", "A>B,B>C,A>C");
        preparar(p, &ord, &cpm);
        VERIFICA(verticeCritico(&cpm, vert(p, "A")) == 1 && verticeCritico(&cpm, vert(p, "C")) == 1 &&
                 arestaCritica(&cpm, vert(p, "A"), vert(p, "C")) == 0,
                 "A e C criticas, aresta A->C nao critica (continuidade temporal)");
        liberarTudo(p, &ord, &cpm);
    }
    conferirCaminhos(criarProjeto(), "", "projeto sem tarefas: 0 caminhos");

    /* ================================================================ */
    secao("duracao zero");
    {
        conferirCaminhos(montarProjeto("A:0,B:3", "A>B"), "A>B", "tarefa inicial de duracao zero");
        p = montarProjeto("A:0,B:3", "A>B");
        preparar(p, &ord, &cpm);
        VERIFICA(buscarTemposTarefa(p, &cpm, "B")->ES == 0 && inicioCaminhoCritico(&cpm, vert(p, "B")) == 0,
                 "B tem ES 0 mas nao e inicio (tem predecessor): sem caminho incompleto \"B\"");
        liberarTudo(p, &ord, &cpm);

        conferirCaminhos(montarProjeto("A:2,Z:0,B:3", "A>Z,Z>B"), "A>Z>B", "tarefa intermediaria de duracao zero");

        conferirCaminhos(montarProjeto("A:2,Z:0", "A>Z"), "A>Z", "tarefa final de duracao zero");
        p = montarProjeto("A:2,Z:0", "A>Z");
        preparar(p, &ord, &cpm);
        VERIFICA(buscarTemposTarefa(p, &cpm, "A")->EF == cpm.duracaoTotal && fimCaminhoCritico(&cpm, vert(p, "A")) == 0,
                 "A tem EF = total mas nao e fim (tem sucessor): sem caminho incompleto \"A\"");
        liberarTudo(p, &ord, &cpm);

        conferirCaminhos(montarProjeto("A:0,B:0,C:0", "A>B,B>C"), "A>B>C", "cadeia inteira de duracao zero");
        conferirCaminhos(montarProjeto("A:1,B:0,C:0,D:1", "A>B,A>C,B>D,C>D"), "A>B>D|A>C>D", "ramificacoes com duracao zero");
        conferirCaminhos(montarProjeto("A:0,B:0,C:0,D:0,E:0", "A>C,B>C,B>D"), "A>C|B>C|B>D|E",
                         "duracao total zero: todos os caminhos fonte -> sumidouro");
        conferirCaminhos(montarProjeto("A:2,Z:0,B:3", "A>Z,Z>B,A>B"), "A>Z>B|A>B", "aresta redundante: caminhos distintos");
        conferirCaminhos(montarProjeto("A:0,B:0", "A>B"), "A>B", "duas tarefas zero ligadas");
        conferirCaminhos(montarProjeto("A:3,Z:0,W:0,B:1", "A>Z,Z>W,W>B,A>B,Z>B"), "A>Z>W>B|A>Z>B|A>B",
                         "zeros em sequencia com atalhos");
        conferirCaminhos(montarProjeto("A:2,Z:0,C:1", "A>C,Z>C"), "A>C", "inicio zero nao critico (Z tem folga)");
        conferirCaminhos(montarProjeto("A:0,B:0,Z:0", "A>Z,B>Z"), "A>Z|B>Z", "duas fontes zero convergindo");
        p = montarProjeto("A:0,B:0,Z:0", "");
        cont = contar(p, &cod);
        VERIFICA(cod == CPM_SUCESSO && cont.quantidade == 3, "tres tarefas isoladas de duracao zero: 3 caminhos");
        destruirProjeto(p);
    }

    /* ================================================================ */
    secao("referencia independente: 600 DAGs aleatorios pequenos");
    {
        unsigned long long s = 88172645463325252ULL;
        int g, falhas = 0;
        long antes = caminhosConferidos;
        for (g = 0; g < 600; g++){
            char tarefas[512], deps[2048], item[32];
            int V, i, j;
            #define SORTEIA() (s ^= s << 13, s ^= s >> 7, s ^= s << 17, s)
            V = 1 + (int) (SORTEIA() % 9);
            tarefas[0] = '\0'; deps[0] = '\0';
            for (i = 0; i < V; i++){
                /* duracoes 0..3 (muitos empates e zeros); g % 5 == 0: todas zero */
                snprintf(item, sizeof item, "%sV%d:%d", i ? "," : "", i, g % 5 == 0 ? 0 : (int) (SORTEIA() % 4));
                strcat(tarefas, item);
            }
            for (i = 0; i < V; i++)
                for (j = i + 1; j < V; j++)
                    if (SORTEIA() % 100 < 35){
                        snprintf(item, sizeof item, "%sV%d>V%d", deps[0] ? "," : "", i, j);
                        strcat(deps, item);
                    }
            #undef SORTEIA
            long falhasAntes = verifTotalFalhas;
            conferirCaminhos(montarProjeto(tarefas, deps), NULL, "DAG aleatorio");
            if (verifTotalFalhas != falhasAntes){
                falhas++;
                printf("      tarefas %s | dependencias %s\n", tarefas, deps);
            }
        }
        printf("      600 DAGs (1 a 9 tarefas), %ld caminhos conferidos contra a forca bruta\n",
               caminhosConferidos - antes);
        VERIFICA(falhas == 0, "todos os conjuntos iguais aos da referencia");
    }

    /* ================================================================ */
    secao("aritmetica saturada da contagem");
    {
        ContagemCaminhos a, b;
        iniciarContagemCaminhos(&a);
        VERIFICA(a.quantidade == 0 && a.overflow == 0, "iniciar: 0, sem overflow");
        a.quantidade = ULLONG_MAX - 1; b.quantidade = 1; b.overflow = 0;
        somarContagemCaminhos(&a, &b);
        VERIFICA(a.quantidade == ULLONG_MAX && a.overflow == 0, "(ULLONG_MAX - 1) + 1 = ULLONG_MAX EXATO");
        somarContagemCaminhos(&a, &b);
        VERIFICA(a.quantidade == ULLONG_MAX && a.overflow == 1, "ULLONG_MAX + 1: overflow, saturado");
        somarContagemCaminhos(&a, &b);
        VERIFICA(a.quantidade == ULLONG_MAX && a.overflow == 1, "overflow permanece");
        iniciarContagemCaminhos(&a);
        b.quantidade = ULLONG_MAX; b.overflow = 1;
        somarContagemCaminhos(&a, &b);
        VERIFICA(a.overflow == 1 && a.quantidade == ULLONG_MAX, "0 + parcela em overflow: overflow");
        a.quantidade = 1ULL << (B - 1); a.overflow = 0; b.quantidade = 1ULL << (B - 1); b.overflow = 0;
        somarContagemCaminhos(&a, &b);
        VERIFICA(a.overflow == 1, "2^(B-1) + 2^(B-1) = 2^B: overflow");
        a.quantidade = 5; a.overflow = 0; b.quantidade = 0; b.overflow = 0;
        somarContagemCaminhos(&a, &b);
        incrementarContagemCaminhos(&a);
        VERIFICA(a.quantidade == 6 && a.overflow == 0, "5 + 0 + 1 = 6");
        a.quantidade = ULLONG_MAX; a.overflow = 0;
        incrementarContagemCaminhos(&a);
        VERIFICA(a.overflow == 1, "incrementar ULLONG_MAX: overflow (numeracao nunca volta a zero)");
        somarContagemCaminhos(NULL, &b); somarContagemCaminhos(&a, NULL); iniciarContagemCaminhos(NULL);
        VERIFICA(1, "NULL aceito sem efeito");
    }

    /* ================================================================ */
    secao("contagens conhecidas, inclusive potencias de dois");
    {
        static const int ks[] = { 0, 1, 2, 5, 10, 20, 30 };
        int i;
        for (i = 0; i < (int) (sizeof ks / sizeof ks[0]); i++){
            char d[80];
            p = projetoEscada(ks[i], 1, 0);
            double t0 = agoraSegundos();
            cont = contar(p, &cod);
            double t1 = agoraSegundos();
            snprintf(d, sizeof d, "escada %d: 2^%d = %llu caminhos (so contagem, %.6f s)", ks[i], ks[i],
                     1ULL << ks[i], t1 - t0);
            VERIFICA(cod == CPM_SUCESSO && cont.overflow == 0 && cont.quantidade == (1ULL << ks[i]), d);
            destruirProjeto(p);
        }
        p = projetoEscada(4, 0, 1);      /* 2^5 - 1 = 31 */
        conferirCaminhos(p, NULL, "escada 4 com sumidouros (duracao 0): 31 caminhos");
        conferirCaminhos(projetoEscada(10, 1, 0), NULL, "escada 10: 1024 caminhos enumerados e comparados");
        conferirCaminhos(projetoEscada(6, 0, 1), NULL, "escada 6 com sumidouros: 127 caminhos");
    }

    /* ================================================================ */
    secao("contagens no limite de unsigned long long");
    {
        char d[160];
        printf("      ULLONG_MAX = %llu (%d bits, obtido de <limits.h>)\n", ULLONG_MAX, B);

        p = projetoEscada(B - 1, 1, 0);
        cont = contar(p, &cod);
        snprintf(d, sizeof d, "2^%d = %llu exato, sem overflow", B - 1, 1ULL << (B - 1));
        VERIFICA(cod == CPM_SUCESSO && cont.overflow == 0 && cont.quantidade == (1ULL << (B - 1)), d);
        destruirProjeto(p);

        /* 2^0 + 2^1 + ... + 2^(B-1) = ULLONG_MAX: sumidouro em cada X_i */
        p = projetoEscada(B - 1, 0, 1);
        cont = contar(p, &cod);
        VERIFICA(cod == CPM_SUCESSO && cont.overflow == 0 && cont.quantidade == ULLONG_MAX,
                 "quantidade EXATAMENTE ULLONG_MAX: valor exato, overflow 0");
        /* + 1 caminho (sumidouro extra em X0): ULLONG_MAX + 1, so na soma final */
        VERIFICA(tarefa(p, "EXTRA", 0) && dep(p, "X0", "EXTRA"), "sumidouro extra incluido");
        cont = contar(p, &cod);
        VERIFICA(cod == CPM_SUCESSO && cont.overflow == 1 && cont.quantidade == ULLONG_MAX,
                 "ULLONG_MAX + 1: overflow (na soma das tarefas finais; parciais <= 2^(B-1))");
        destruirProjeto(p);

        /* overflow so na soma final: dois fins com 2^(B-1) cada */
        p = projetoEscada(B - 1, 1, 0);
        snprintf(d, sizeof d, "X%d", B - 1);
        VERIFICA(tarefa(p, "Y", 1) && tarefa(p, "Z", 1) && dep(p, d, "Y") && dep(p, d, "Z"), "dois fins montados");
        cont = contar(p, &cod);
        VERIFICA(cod == CPM_SUCESSO && cont.overflow == 1, "2^(B-1) + 2^(B-1): overflow na soma final");
        destruirProjeto(p);

        /* overflow numa contagem intermediaria (X_B), propagado ate o fim */
        p = projetoEscada(B, 1, 0);
        cont = contar(p, &cod);
        snprintf(d, sizeof d, "2^%d: overflow (intermediario em X%d)", B, B);
        VERIFICA(cod == CPM_SUCESSO && cont.overflow == 1 && cont.quantidade == ULLONG_MAX, d);
        destruirProjeto(p);
        p = projetoEscada(B + 3, 1, 0);
        cont = contar(p, &cod);
        snprintf(d, sizeof d, "2^%d: overflow intermediario propagado por 3 ramificacoes", B + 3);
        VERIFICA(cod == CPM_SUCESSO && cont.overflow == 1, d);
        destruirProjeto(p);

        /* o overflow nao impede a enumeracao: interrompida pelo chamador */
        p = projetoEscada(B, 1, 0);
        preparar(p, &ord, &cpm);
        iniciarColetor(&col, p, &cpm, 0, 1000);
        col.interromperEm = 1000;
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);
        VERIFICA(cod == CPM_ENUMERACAO_INTERROMPIDA && proc.quantidade == 1000 && proc.overflow == 0 &&
                 col.invalidos == 0 && hashesDistintos(col.hashes, col.nHashes),
                 "2^B caminhos: enumeracao possivel, 1000 validos e distintos, depois interrompida");
        liberarColetor(&col);
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("enumeracao: interrupcao, erro do processamento, repeticoes");
    {
        p = montarProjeto("A:1,B:2,C:2,D:1,E:3,F:3,G:1", "A>B,A>C,B>D,C>D,D>E,D>F,E>G,F>G");
        preparar(p, &ord, &cpm);
        unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord), ac = assinaturaCPM(&cpm);
        long vivos = memVivos;

        iniciarColetor(&col, p, &cpm, 10, 0);
        col.interromperEm = 2;
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);
        VERIFICA(cod == CPM_ENUMERACAO_INTERROMPIDA && cod != CPM_SUCESSO && proc.quantidade == 2 &&
                 col.recebidos == 2, "interrupcao no 2o de 4: INTERROMPIDA (nao sucesso), 2 entregues");
        liberarColetor(&col);

        iniciarColetor(&col, p, &cpm, 10, 0);
        col.interromperEm = 4;
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, NULL);
        VERIFICA(cod == CPM_ENUMERACAO_INTERROMPIDA, "interrupcao no ultimo: ainda INTERROMPIDA; processados NULL aceito");
        liberarColetor(&col);

        iniciarColetor(&col, p, &cpm, 10, 0);
        col.errarEm = 1;
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);
        VERIFICA(cod == CPM_ERRO_PROCESSAMENTO && proc.quantidade == 1 && col.recebidos == 1,
                 "erro no 1o caminho: CPM_ERRO_PROCESSAMENTO, para imediatamente");
        liberarColetor(&col);

        iniciarColetor(&col, p, &cpm, 10, 0);
        col.errarEm = 3; col.retornoErro = 7;
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);
        VERIFICA(cod == CPM_ERRO_PROCESSAMENTO && proc.quantidade == 3, "retorno desconhecido (7) tratado como erro");
        liberarColetor(&col);
        VERIFICA(memVivos == vivos, "nenhum bloco restante apos interrupcoes e erros");

        int rep, ok = 1;
        for (rep = 0; rep < 50; rep++){
            iniciarColetor(&col, p, &cpm, 10, 0);
            cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);
            if (cod != CPM_SUCESSO || col.nTextos != 4 || strcmp(col.textos[0], "A>B>D>E>G") != 0 ||
                strcmp(col.textos[3], "A>C>D>F>G") != 0) ok = 0;
            liberarColetor(&col);
            if (contarCaminhosCriticos(p, &ord, &cpm, &cont) != CPM_SUCESSO || cont.quantidade != 4) ok = 0;
        }
        VERIFICA(ok, "50 execucoes repetidas: mesmos 4 caminhos, mesma ordem, mesma contagem");
        VERIFICA(assinaturaProjeto(p) == ap && assinaturaOrdenacao(&ord) == ao && assinaturaCPM(&cpm) == ac,
                 "projeto, grafo, duracoes, ordenacao e CPM preservados");
        VERIFICA(memVivos == vivos, "nenhum bloco restante apos as repeticoes");
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("apresentacao: imprimirCaminhoCritico, mostrar, escrever contagem");
    {
        p = montarProjeto("A:1,B:2,C:2,D:1,E:3,F:3,G:1", "A>B,A>C,B>D,C>D,D>E,D>F,E>G,F>G");
        preparar(p, &ord, &cpm);
        FILE *f = fopen("build/teste_caminhos_mostrar.txt", "wb");
        cod = mostrarCaminhosCriticos(p, &ord, &cpm, f, &proc);
        fclose(f);
        VERIFICA(cod == CPM_SUCESSO && proc.quantidade == 4, "mostrar: sucesso, 4 impressos");
        VERIFICA(strcmp(lerArquivoSemCR("build/teste_caminhos_mostrar.txt"),
                 "Caminho 1: A -> B -> D -> E -> G\n"
                 "Caminho 2: A -> B -> D -> F -> G\n"
                 "Caminho 3: A -> C -> D -> E -> G\n"
                 "Caminho 4: A -> C -> D -> F -> G\n") == 0, "texto exato, numerado na ordem de exploracao");
        VERIFICA(mostrarCaminhosCriticos(p, &ord, &cpm, NULL, &proc) == CPM_ERRO_PARAMETRO && proc.quantidade == 0,
                 "saida NULL recusada");

        /* erro de escrita: arquivo aberto so para leitura */
        f = fopen("build/teste_caminhos_mostrar.txt", "rb");
        cod = mostrarCaminhosCriticos(p, &ord, &cpm, f, &proc);
        fclose(f);
        VERIFICA(cod == CPM_ERRO_PROCESSAMENTO && proc.quantidade == 1,
                 "erro de escrita: CPM_ERRO_PROCESSAMENTO no 1o caminho (nunca 'todos listados')");

        /* numeracao no limite */
        ImpressaoCaminhos imp;
        pVertice um[1];
        um[0] = vert(p, "A");
        f = fopen("build/teste_caminhos_numero.txt", "wb");
        imp.saida = f; imp.numero.quantidade = ULLONG_MAX - 1; imp.numero.overflow = 0;
        int r1 = imprimirCaminhoCritico((pVertice const *) um, 1, &imp);
        int r2 = imprimirCaminhoCritico((pVertice const *) um, 1, &imp);
        fclose(f);
        char esperado[256];
        snprintf(esperado, sizeof esperado, "Caminho %llu: A\nCaminho >%llu: A\n", ULLONG_MAX, ULLONG_MAX);
        VERIFICA(r1 == CPM_CAMINHO_CONTINUAR && r2 == CPM_CAMINHO_CONTINUAR &&
                 strcmp(lerArquivoSemCR("build/teste_caminhos_numero.txt"), esperado) == 0,
                 "numeracao: ULLONG_MAX exato e depois \">ULLONG_MAX\" (sem voltar a zero)");
        VERIFICA(imprimirCaminhoCritico((pVertice const *) um, 1, NULL) == CPM_CAMINHO_ERRO &&
                 imprimirCaminhoCritico(NULL, 1, &imp) == CPM_CAMINHO_ERRO &&
                 imprimirCaminhoCritico((pVertice const *) um, 0, &imp) == CPM_CAMINHO_ERRO,
                 "imprimirCaminhoCritico: argumentos invalidos -> erro");

        ContagemCaminhos c1, c2;
        c1.quantidade = ULLONG_MAX; c1.overflow = 0;
        c2.quantidade = ULLONG_MAX; c2.overflow = 1;
        f = fopen("build/teste_caminhos_contagem.txt", "wb");
        escreverContagemCaminhos(f, &c1); fputc('\n', f);
        escreverContagemCaminhos(f, &c2); fputc('\n', f);
        fclose(f);
        snprintf(esperado, sizeof esperado, "%llu\nmais de %llu (excede o limite representavel)\n",
                 ULLONG_MAX, ULLONG_MAX);
        VERIFICA(strcmp(lerArquivoSemCR("build/teste_caminhos_contagem.txt"), esperado) == 0,
                 "escreverContagemCaminhos: exato x \"mais de\"");
        VERIFICA(escreverContagemCaminhos(NULL, &c1) == CPM_ERRO_PARAMETRO &&
                 escreverContagemCaminhos(stdout, NULL) == CPM_ERRO_PARAMETRO, "argumentos NULL recusados");
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("argumentos invalidos e entradas incompativeis");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        preparar(p, &ord, &cpm);
        long vivos = memVivos;
        pVertice a = vert(p, "A"), c = vert(p, "C");
        Contador ct;
        memset(&ct, 0, sizeof ct);

        VERIFICA(arestaCritica(NULL, a, c) == CPM_ERRO_PARAMETRO && arestaCritica(&cpm, NULL, c) == CPM_ERRO_PARAMETRO &&
                 arestaCritica(&cpm, a, NULL) == CPM_ERRO_PARAMETRO && inicioCaminhoCritico(NULL, a) == CPM_ERRO_PARAMETRO &&
                 inicioCaminhoCritico(&cpm, NULL) == CPM_ERRO_PARAMETRO && fimCaminhoCritico(&cpm, NULL) == CPM_ERRO_PARAMETRO,
                 "predicados: NULL -> CPM_ERRO_PARAMETRO");
        struct vertice fora = *a;
        fora.indice = 6;
        VERIFICA(arestaCritica(&cpm, &fora, c) == CPM_ERRO_PARAMETRO && fimCaminhoCritico(&cpm, &fora) == CPM_ERRO_PARAMETRO,
                 "predicados: indice fora do resultado -> CPM_ERRO_PARAMETRO");

        cont.quantidade = 9; cont.overflow = 1;
        VERIFICA(contarCaminhosCriticos(NULL, &ord, &cpm, &cont) == CPM_ERRO_PARAMETRO && cont.quantidade == 0 &&
                 cont.overflow == 0, "contar: projeto NULL (contagem zerada)");
        VERIFICA(contarCaminhosCriticos(p, NULL, &cpm, &cont) == CPM_ERRO_PARAMETRO &&
                 contarCaminhosCriticos(p, &ord, NULL, &cont) == CPM_ERRO_PARAMETRO &&
                 contarCaminhosCriticos(p, &ord, &cpm, NULL) == CPM_ERRO_PARAMETRO, "contar: demais NULL");
        VERIFICA(enumerarCaminhosCriticos(p, &ord, &cpm, NULL, NULL, &proc) == CPM_ERRO_PARAMETRO &&
                 enumerarCaminhosCriticos(NULL, &ord, &cpm, contarApenas, &ct, &proc) == CPM_ERRO_PARAMETRO &&
                 enumerarCaminhosCriticos(p, NULL, &cpm, contarApenas, &ct, &proc) == CPM_ERRO_PARAMETRO &&
                 enumerarCaminhosCriticos(p, &ord, NULL, contarApenas, &ct, &proc) == CPM_ERRO_PARAMETRO &&
                 ct.recebidos == 0, "enumerar: NULL recusados, nada entregue");

        /* ordenacoes incompletas / invalidas (validacao da Fase 5 reaproveitada) */
        ResultadoOrdenacao parcial = ord;
        parcial.quantidadeOrdenada = 5;
        VERIFICA(contarCaminhosCriticos(p, &parcial, &cpm, &cont) == CPM_ERRO_ORDENACAO_INCOMPLETA &&
                 enumerarCaminhosCriticos(p, &parcial, &cpm, contarApenas, &ct, &proc) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "ordenacao parcial: INCOMPLETA");
        pVertice trocada[6];
        memcpy(trocada, ord.ordem, sizeof trocada);
        pVertice tmp = trocada[0]; trocada[0] = trocada[5]; trocada[5] = tmp;   /* F antes de A */
        ResultadoOrdenacao invertida = ord;
        invertida.ordem = trocada;
        VERIFICA(contarCaminhosCriticos(p, &invertida, &cpm, &cont) == CPM_ERRO_ORDENACAO_INVALIDA &&
                 enumerarCaminhosCriticos(p, &invertida, &cpm, contarApenas, &ct, &proc) == CPM_ERRO_ORDENACAO_INVALIDA,
                 "ordenacao que desrespeita dependencias: INVALIDA");
        pDProjeto outro = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        ResultadoOrdenacao ordOutro;
        ordenacaoTopologica(outro->grafo, &ordOutro);
        VERIFICA(contarCaminhosCriticos(p, &ordOutro, &cpm, &cont) == CPM_ERRO_ORDENACAO_INVALIDA,
                 "ordenacao de outro projeto (mesmo tamanho): INVALIDA");
        pDProjeto ciclico = montarProjeto("A:1,B:1", "A>B,B>A");
        ResultadoOrdenacao ordCiclo;
        VERIFICA(ordenacaoTopologica(ciclico->grafo, &ordCiclo) == GRAFO_CICLO &&
                 contarCaminhosCriticos(ciclico, &ordCiclo, &cpm, &cont) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "ordenacao com ciclo: INCOMPLETA");
        liberarResultadoOrdenacao(&ordCiclo);
        destruirProjeto(ciclico);

        /* ResultadoCPM incompativel */
        ResultadoCPM vazio;
        iniciarResultadoCPM(&vazio);
        VERIFICA(contarCaminhosCriticos(p, &ord, &vazio, &cont) == CPM_ERRO_RESULTADO_INCOMPATIVEL,
                 "CPM vazio: RESULTADO_INCOMPATIVEL");
        ResultadoCPM menor = cpm;
        menor.quantidadeTarefas = 5;
        VERIFICA(contarCaminhosCriticos(p, &ord, &menor, &cont) == CPM_ERRO_RESULTADO_INCOMPATIVEL,
                 "CPM de outro tamanho: RESULTADO_INCOMPATIVEL");
        ResultadoCPM cpmOutro;
        calcularCPM(outro, &ordOutro, &cpmOutro);
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpmOutro, &cont) == CPM_SUCESSO && cont.quantidade == 1,
                 "LIMITE documentado: CPM de outro projeto identico (mesmo V e duracoes) nao e detectavel");
        liberarResultadoCPM(&cpmOutro);
        liberarResultadoOrdenacao(&ordOutro);
        destruirProjeto(outro);

        /* desatualizado: duracao alterada depois do calculo */
        pTarefa tb = buscarTarefa(p, "B");
        tb->duracao = 6;
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpm, &cont) == CPM_ERRO_RESULTADO_INCOMPATIVEL &&
                 enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &ct, &proc) == CPM_ERRO_RESULTADO_INCOMPATIVEL &&
                 ct.recebidos == 0, "duracao alterada depois do CPM: resultado desatualizado recusado");
        ResultadoCPM novo;
        calcularCPM(p, &ord, &novo);
        iniciarColetor(&col, p, &novo, 10, 0);
        cod = enumerarCaminhosCriticos(p, &ord, &novo, coletar, &col, &proc);
        VERIFICA(cod == CPM_SUCESSO && novo.duracaoTotal == 12 && col.nTextos == 1 &&
                 strcmp(col.textos[0], "B>D>E>F") == 0 && col.invalidos == 0,
                 "recalculado (B = 6, mesma ordenacao): total 12, caminho B -> D -> E -> F");
        liberarColetor(&col);
        liberarResultadoCPM(&novo);
        tb->duracao = tb->duracaoOriginal;
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpm, &cont) == CPM_SUCESSO && cont.quantidade == 1,
                 "duracao restaurada: o resultado original volta a ser aceito");

        /* tempos adulterados (incoerentes, mas dentro dos intervalos conferidos) */
        TemposTarefa salvo = cpm.tempos[vert(p, "C")->indice];
        cpm.tempos[vert(p, "C")->indice].ES = 4;  cpm.tempos[vert(p, "C")->indice].EF = 8;
        cpm.tempos[vert(p, "C")->indice].LS = 4;  cpm.tempos[vert(p, "C")->indice].LF = 8;
        memset(&ct, 0, sizeof ct);
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &ct, &proc);
        VERIFICA(cod == CPM_ERRO_RESULTADO_INCOMPATIVEL && ct.recebidos == 0,
                 "incoerente: A critica sem aresta critica de saida -> RESULTADO_INCOMPATIVEL, nada entregue");
        cpm.tempos[vert(p, "C")->indice] = salvo;
        long long totalSalvo = cpm.duracaoTotal;
        cpm.duracaoTotal = 12;                    /* F (fim) deixa de ter EF = total */
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, contarApenas, &ct, &proc);
        VERIFICA(cod == CPM_ERRO_RESULTADO_INCOMPATIVEL && ct.recebidos == 0,
                 "incoerente: ramo critico termina fora de um fim critico -> RESULTADO_INCOMPATIVEL");
        cpm.duracaoTotal = totalSalvo;
        cpm.tempos[vert(p, "A")->indice].folga = -1;
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpm, &cont) == CPM_ERRO_RESULTADO_INCOMPATIVEL,
                 "folga != LS - ES: RESULTADO_INCOMPATIVEL");
        cpm.tempos[vert(p, "A")->indice].folga = 0;
        cpm.tempos[vert(p, "A")->indice].ES = -3;
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpm, &cont) == CPM_ERRO_RESULTADO_INCOMPATIVEL,
                 "ES negativo: RESULTADO_INCOMPATIVEL");
        cpm.tempos[vert(p, "A")->indice].ES = 0;
        cpm.tempos[vert(p, "A")->indice].LF = LLONG_MAX;
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpm, &cont) == CPM_ERRO_RESULTADO_INCOMPATIVEL,
                 "LF > total (valor extremo, sem estouro na verificacao): RESULTADO_INCOMPATIVEL");
        cpm.tempos[vert(p, "A")->indice].LF = 3;
        VERIFICA(contarCaminhosCriticos(p, &ord, &cpm, &cont) == CPM_SUCESSO && cont.quantidade == 1,
                 "tempos restaurados: aceito");
        VERIFICA(memVivos == vivos, "nenhum bloco restante nos retornos de erro");
        liberarTudo(p, &ord, &cpm);
    }

    /* ================================================================ */
    secao("falha de alocacao em cada posicao possivel");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        falhasEmCadaPosicao(p, "exemplo");
        destruirProjeto(p);
        p = montarProjeto("X:0", "");
        falhasEmCadaPosicao(p, "uma tarefa");
        destruirProjeto(p);
        p = criarProjeto();
        falhasEmCadaPosicao(p, "projeto vazio");
        destruirProjeto(p);
        p = projetoEscada(5, 1, 0);
        falhasEmCadaPosicao(p, "escada 5 (32 caminhos)");
        destruirProjeto(p);
    }

    /* ================================================================ */
    secao("integracao com o ProjetoApp");
    {
        int s = executarApp("Testes/exemplo_enunciado.txt", "build/app_caminhos_exemplo.txt");
        VERIFICA(s == 0, "exemplo: saida 0");
        VERIFICA(strcmp(lerArquivoSemCR("build/app_caminhos_exemplo.txt"),
                 "Projeto carregado com sucesso!\n\n"
                 "Tarefas: 6\n"
                 "Dependencias: 6\n\n"
                 "Ordenacao topologica:\n"
                 "A -> B -> C -> D -> E -> F\n\n"
                 "Projeto viavel: nenhuma dependencia circular.\n\n"
                 /* Fase 7: relatorio definitivo (RF4) no lugar da tabela preliminar:
                    cabecalho, tabela ordenada por ES com Duracao e Descricao */
                 "RELATORIO DO PROJETO (CPM)\n\n"
                 "Tarefas: 6\n"
                 "Dependencias: 6\n"
                 "Ordem da tabela: inicio mais cedo (ES) crescente; empates pela ordem topologica.\n\n"
                 "Tarefa   ES   EF   LS   LF   Folga   Critica   Duracao   Descricao\n"
                 "A         0    3    0    3       0       Sim         3   Levantamento de requisitos\n"
                 "B         0    2    3    5       3       Nao         2   Compra de equipamentos\n"
                 "C         3    7    3    7       0       Sim         4   Projeto do sistema\n"
                 "D         3    5    5    7       2       Nao         2   Instalacao da rede\n"
                 "E         7   10    7   10       0       Sim         3   Implementacao\n"
                 "F        10   11   10   11       0       Sim         1   Testes e entrega\n\n"
                 "Duracao total: 11 unidades de tempo\n"
                 "Tarefas criticas: 4\n"
                 "Tarefas nao criticas: 2\n\n"
                 "CAMINHOS CRITICOS\n\n"
                 "Caminho 1: A -> C -> E -> F\n"
                 "Duracao: 11\n\n"
                 "Total de caminhos criticos: 1\n") == 0, "exemplo: saida completa identica a esperada");

        s = executarApp("Testes/Entradas/multiplos_caminhos.txt", "build/app_caminhos_multiplos.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_caminhos_multiplos.txt",
                 "CAMINHOS CRITICOS\n\n"
                 "Caminho 1: A -> B -> D\n"
                 "Caminho 2: A -> C -> D\n"
                 "Duracao: 6\n\n"
                 "Total de caminhos criticos: 2\n"), "multiplos caminhos: os dois listados");

        s = executarApp("Testes/exemplo_enunciado.txt --resumo", "build/app_caminhos_resumo.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_caminhos_resumo.txt", "Caminhos criticos (contados, nao listados): 1\n") &&
                 arquivoContem("build/app_caminhos_resumo.txt", "Tempo da contagem de caminhos criticos:") &&
                 !arquivoContem("build/app_caminhos_resumo.txt", "Caminho 1:") &&
                 !arquivoContem("build/app_caminhos_resumo.txt", "Tarefa   ES"), "--resumo: contagem sem listagem");

        s = executarApp("Testes/Entradas/ciclo.txt", "build/app_caminhos_ciclo.txt");
        VERIFICA(s == 4 && !arquivoContem("build/app_caminhos_ciclo.txt", "CAMINHOS"),
                 "ciclo: saida 4, sem caminhos");
        s = executarApp("Testes/Entradas/invalido_dependencia.txt", "build/app_caminhos_inv.txt");
        VERIFICA(s == 1, "arquivo invalido: saida 1 (inalterada)");
        s = executarApp("", "build/app_caminhos_uso.txt");
        VERIFICA(s == 2, "uso incorreto: saida 2 (inalterada)");

        /* erro de escrita detectado SO no descarregamento do buffer (D61) */
        s = executarAppSaidaSomenteLeitura("Testes/exemplo_enunciado.txt", "build/app_escrita_padrao.txt");
        VERIFICA(s == 6 && arquivoContem("build/app_escrita_padrao.txt", "ficou INCOMPLETA"),
                 "escrita falha so no fflush (modo padrao): saida 6, listagem informada como incompleta");
        s = executarAppSaidaSomenteLeitura("Testes/exemplo_enunciado.txt --resumo", "build/app_escrita_resumo.txt");
        VERIFICA(s == 6 && arquivoContem("build/app_escrita_resumo.txt", "Erro de escrita na saida padrao"),
                 "escrita falha so no fflush (--resumo): saida 6, nunca 0");
        s = executarAppSaidaSomenteLeitura("Testes/Entradas/ciclo.txt", "build/app_escrita_ciclo.txt");
        VERIFICA(s == 4, "ciclo com saida ilegivel: o codigo 4 e preservado");
        VERIFICA(strcmp(lerArquivoSemCR("build/saida_somente_leitura.txt"), "x\n") == 0,
                 "o arquivo somente leitura nao foi alterado");

        /* overflow no app (--resumo): escada de B ramificacoes, 2^B caminhos */
        gravarEscada("build/teste_escada_overflow.txt", B, 1);
        s = executarApp("build/teste_escada_overflow.txt --resumo", "build/app_caminhos_overflow.txt");
        char esperadoApp[200];
        snprintf(esperadoApp, sizeof esperadoApp,
                 "Caminhos criticos (contados, nao listados): mais de %llu (excede o limite representavel)\n", ULLONG_MAX);
        VERIFICA(s == 0 && arquivoContem("build/app_caminhos_overflow.txt", esperadoApp) &&
                 !arquivoContem("build/app_caminhos_overflow.txt", "Caminho 1:"),
                 "--resumo com 2^B caminhos: \"mais de ULLONG_MAX\", sem enumerar");
        gravarEscada("build/teste_escada_30.txt", 30, 1);
        s = executarApp("build/teste_escada_30.txt --resumo", "build/app_caminhos_escada30.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_caminhos_escada30.txt",
                 "Caminhos criticos (contados, nao listados): 1073741824\n"), "--resumo com 2^30 caminhos: 1073741824");

        /* modo padrao com muitos caminhos: aviso previo e TODOS listados */
        gravarEscada("build/teste_escada_17.txt", 17, 1);
        double t0 = agoraSegundos();
        s = executarApp("build/teste_escada_17.txt", "build/app_caminhos_escada17.txt");
        double t1 = agoraSegundos();
        FILE *f = fopen("build/app_caminhos_escada17.txt", "rb");
        char linha[1024], ultima[1024] = "";
        long linhasCaminho = 0, numeracaoOk = 1;
        int aviso = 0, total = 0;
        while (f != NULL && fgets(linha, sizeof linha, f) != NULL){
            if (strncmp(linha, "Caminho ", 8) == 0){
                linhasCaminho++;
                if (strtol(linha + 8, NULL, 10) != linhasCaminho) numeracaoOk = 0;
                strcpy(ultima, linha);
            }
            if (strstr(linha, "Aviso: 131072 caminhos criticos serao listados") == linha && linhasCaminho == 0) aviso = 1;
            if (strncmp(linha, "Total de caminhos criticos: 131072", 34) == 0) total = 1;
        }
        if (f != NULL) fclose(f);
        printf("      escada 17: %ld linhas de caminho em %.2f s (app -O2, saida em arquivo)\n", linhasCaminho, t1 - t0);
        VERIFICA(s == 0 && aviso && total && linhasCaminho == 131072 && numeracaoOk &&
                 strncmp(ultima, "Caminho 131072: X0 -> B0 -> X1", 30) == 0,
                 "131.072 caminhos: aviso ANTES da listagem, todos listados e numerados, total no fim");
    }

    /* ================================================================ */
    secao("grande: cadeia de 100.000 tarefas");
    {
        int n = 100000;
        p = projetoCadeia(n, -1);
        VERIFICA(p != NULL && preparar(p, &ord, &cpm), "cadeia montada, Kahn e CPM");
        unsigned long long ap = assinaturaProjeto(p), ac = assinaturaCPM(&cpm);
        double t0 = agoraSegundos();
        cod = contarCaminhosCriticos(p, &ord, &cpm, &cont);
        double t1 = agoraSegundos();
        iniciarColetor(&col, p, &cpm, 0, 1);
        cod = cod == CPM_SUCESSO ? enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc) : cod;
        double t2 = agoraSegundos();
        VERIFICA(cod == CPM_SUCESSO && cont.quantidade == 1 && proc.quantidade == 1 && col.recebidos == 1,
                 "exatamente 1 caminho (contagem e enumeracao)");
        VERIFICA(col.maiorComprimento == n && col.invalidos == 0,
                 "caminho com 100.000 vertices, validado (sem imprimir), sem recursao");
        VERIFICA(assinaturaProjeto(p) == ap && assinaturaCPM(&cpm) == ac, "projeto e CPM preservados");
        printf("      contagem %.4f s, enumeracao + validacao %.4f s (-O0, verificador)\n", t1 - t0, t2 - t1);
        liberarColetor(&col);
        liberarTudo(p, &ord, &cpm);

        /* cadeia de duracao zero: tambem 1 caminho completo */
        p = projetoCadeia(n, 0);
        cont = contar(p, &cod);
        VERIFICA(cod == CPM_SUCESSO && cont.quantidade == 1, "cadeia de 100.000 tarefas de duracao zero: 1 caminho");
        destruirProjeto(p);
    }

    secao("grande: projeto gerado 100.000 tarefas / ~300.000 dependencias");
    {
        ResultadoLeitura rl;
        p = lerProjeto("build/projeto_100000.txt", &rl, NULL);
        VERIFICA(p != NULL && preparar(p, &ord, &cpm), "build/projeto_100000.txt carregado, Kahn e CPM");
        if (p != NULL){
            double t0 = agoraSegundos();
            cod = contarCaminhosCriticos(p, &ord, &cpm, &cont);
            double t1 = agoraSegundos();
            VERIFICA(cod == CPM_SUCESSO, "contagem: sucesso");
            printf("      %d tarefas, %d dependencias; %d criticas; caminhos criticos %llu%s; contagem %.4f s (-O0)\n",
                   quantidadeTarefas(p), quantidadeDependencias(p), contarTarefasCriticas(&cpm),
                   cont.quantidade, cont.overflow ? " (overflow)" : "", t1 - t0);
            if (!cont.overflow && cont.quantidade <= 2000000ULL){
                iniciarColetor(&col, p, &cpm, 0, (long) cont.quantidade + 1);
                t0 = agoraSegundos();
                cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);
                t1 = agoraSegundos();
                VERIFICA(cod == CPM_SUCESSO && proc.quantidade == cont.quantidade && col.invalidos == 0 &&
                         hashesDistintos(col.hashes, col.nHashes),
                         "enumeracao == contagem; todos validos e distintos");
                printf("      enumerados %ld (maior com %ld tarefas) em %.4f s (-O0, com validacao)\n",
                       col.recebidos, col.maiorComprimento, t1 - t0);
                liberarColetor(&col);
            } else
                printf("      enumeracao nao executada: quantidade impraticavel\n");
            liberarTudo(p, &ord, &cpm);
        }
    }

    secao("grande: escada de 2^16 = 65.536 caminhos enumerados");
    {
        p = projetoEscada(16, 1, 0);
        preparar(p, &ord, &cpm);
        iniciarColetor(&col, p, &cpm, 0, 65536);
        double t0 = agoraSegundos();
        cod = enumerarCaminhosCriticos(p, &ord, &cpm, coletar, &col, &proc);
        double t1 = agoraSegundos();
        contarCaminhosCriticos(p, &ord, &cpm, &cont);
        VERIFICA(cod == CPM_SUCESSO && proc.quantidade == 65536 && cont.quantidade == 65536 &&
                 col.invalidos == 0 && col.maiorComprimento == 33 && hashesDistintos(col.hashes, col.nHashes),
                 "65.536 caminhos de 33 tarefas: validos, distintos, contagem == enumeracao");
        printf("      enumeracao + validacao %.4f s (-O0, verificador)\n", t1 - t0);
        liberarColetor(&col);
        liberarTudo(p, &ord, &cpm);
    }

    /* ---------------------------------------------------------------- */
    secao("verificador de memoria");
    VERIFICA(memVivos == vivosInicio, "nenhum bloco restante");
    VERIFICA(memErros == 0, "nenhuma liberacao invalida ou dupla");
    printf("    casos com referencia: %ld (%ld caminhos)\n", casosConferidos, caminhosConferidos);
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld, ainda vivos: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas, memVivos);

    memLiberarTabela();
    return resumoTestes("testeCaminhosCriticos");
}
