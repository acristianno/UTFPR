/* Testes do calculo do CPM - Fase 5, RF3 (parte 1). Modulo: CPM/
   (calcularCPM, validarOrdenacaoCPM, passadas de ida e de volta, folgas,
   consultas, liberarResultadoCPM, mostrarTabelaCPM).

   Dois tipos de verificacao:
   - valores ESPERADOS conhecidos (calculados a mao), tarefa por tarefa;
   - propriedades genericas que todo resultado valido respeita
     (conferirPropriedades): EF - ES == d, LF - LS == d, folga == LS - ES ==
     LF - EF, limites, duracaoTotal == maior EF, EF(u) <= ES(v) e
     LF(u) <= LS(v) em toda aresta, e as formulas completas de ES e LF
     recalculadas pelas listas de predecessores e sucessores.
   As propriedades complementam, e nao substituem, os valores esperados.

   Executar a partir de Projeto_CPM/ (usa Testes/... e build/...). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../CPM/CPM.h"              /* traz o Projeto e o grafo */

/* ================================================================== */
/* montagem de projetos pequenos                                       */
/* ================================================================== */
/* tarefas "A:3,B:2"; dependencias "A>C,A>D" (aresta A -> C: C depende de A) */
pDProjeto montarProjeto(const char *tarefas, const char *dependencias){
    char tmp[4096];
    char *p;
    pDProjeto projeto = criarProjeto();
    if (projeto == NULL) return NULL;
    strcpy(tmp, tarefas);
    for (p = strtok(tmp, ","); p != NULL; p = strtok(NULL, ",")){
        char *dois = strchr(p, ':');
        *dois = '\0';
        if (incluirTarefa(projeto, p, "descricao", (int) strtol(dois + 1, NULL, 10)) != PROJETO_SUCESSO){
            destruirProjeto(projeto);
            return NULL;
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

/* monta uma ordem a partir de ids "B,A,D,C,E,F" num vetor do chamador */
void ordemPorIds(pDProjeto p, const char *ids, pVertice *vet, int *n){
    char tmp[1024];
    char *s;
    *n = 0;
    strcpy(tmp, ids);
    for (s = strtok(tmp, ","); s != NULL; s = strtok(NULL, ","))
        vet[(*n)++] = vert(p, s);
}

/* ResultadoOrdenacao "manual" (vetor do chamador; nao liberar) */
ResultadoOrdenacao ordenacaoManual(pVertice *vet, int n, int quantidadeVertices){
    ResultadoOrdenacao r;
    r.ordem = vet;
    r.quantidadeOrdenada = n;
    r.quantidadeVertices = quantidadeVertices;
    r.ciclo = NULL;
    r.quantidadeCiclo = 0;
    return r;
}

/* ================================================================== */
/* verificadores                                                       */
/* ================================================================== */
int resultadoCPMVazio(const ResultadoCPM *r){
    return r->tempos == NULL && r->quantidadeTarefas == 0 && r->duracaoTotal == 0;
}

/* confere os 5 valores de uma tarefa e a classificacao critica */
void conferirTarefa(pDProjeto p, const ResultadoCPM *r, const char *id,
                    long long ES, long long EF, long long LS, long long LF, long long folga){
    char descricao[160];
    const TemposTarefa *t = buscarTemposTarefa(p, r, id);
    snprintf(descricao, sizeof descricao, "%s: ES=%lld EF=%lld LS=%lld LF=%lld folga=%lld critica=%s",
             id, ES, EF, LS, LF, folga, folga == 0 ? "sim" : "nao");
    VERIFICA(t != NULL && t->ES == ES && t->EF == EF && t->LS == LS && t->LF == LF &&
             t->folga == folga && tarefaCritica(p, r, id) == (folga == 0), descricao);
}

/* propriedades genericas (secao 16 do pedido). O(V + E). */
int conferirPropriedades(pDProjeto p, const ResultadoCPM *r){
    pNoh nv, na;
    long long maiorEF = 0;
    int ok = 1;
    if (r->tempos == NULL || r->quantidadeTarefas != quantidadeTarefas(p)) return 0;
    for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        const TemposTarefa *t = buscarTemposVertice(r, v);
        long long d = ((pTarefa) v->id)->duracao;
        long long ESesperado = 0, LFesperado = r->duracaoTotal;
        if (t == NULL) return 0;
        if (t->EF - t->ES != d || t->LF - t->LS != d) ok = 0;
        if (t->LS - t->ES != t->folga || t->LF - t->EF != t->folga) ok = 0;
        if (t->ES < 0 || t->EF < t->ES || t->LS < t->ES || t->LF < t->EF || t->folga < 0) ok = 0;
        if (t->LF > r->duracaoTotal) ok = 0;
        if (t->EF > maiorEF) maiorEF = t->EF;
        if (verticeCritico(r, v) != (t->folga == 0)) ok = 0;
        for (na = v->listaPredecessores->primeiro; na != NULL; na = na->prox){
            const TemposTarefa *u = buscarTemposVertice(r, (pVertice) na->info);
            if (u->EF > ESesperado) ESesperado = u->EF;
        }
        for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox){
            const TemposTarefa *w = buscarTemposVertice(r, (pVertice) na->info);
            if (w->LS < LFesperado) LFesperado = w->LS;
            if (t->EF > w->ES || t->LF > w->LS) ok = 0;       /* aresta v -> w */
        }
        if (t->ES != ESesperado || t->LF != LFesperado) ok = 0;
    }
    if (r->duracaoTotal != maiorEF) ok = 0;
    return ok;
}

int cpmIguais(const ResultadoCPM *a, const ResultadoCPM *b){
    int i;
    if (a->quantidadeTarefas != b->quantidadeTarefas || a->duracaoTotal != b->duracaoTotal) return 0;
    for (i = 0; i < a->quantidadeTarefas; i++){
        const TemposTarefa *x = &a->tempos[i], *y = &b->tempos[i];
        if (x->ES != y->ES || x->EF != y->EF || x->LS != y->LS || x->LF != y->LF || x->folga != y->folga)
            return 0;
    }
    return 1;
}

/* assinatura do projeto: grafo (indices, graus, nos e ordem das listas) e
   tarefas (ponteiros de id/descricao, texto, duracao atual e original) */
unsigned long long assinaturaProjeto(pDProjeto p){
    unsigned long long h = 1469598103934665603ULL;
    pNoh nv, na;
    const char *c;
#define MISTURA(x) do { h ^= (unsigned long long) (x); h *= 1099511628211ULL; } while (0)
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
        for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox){
            MISTURA((uintptr_t) na); MISTURA((uintptr_t) na->info);
        }
        for (na = v->listaPredecessores->primeiro; na != NULL; na = na->prox){
            MISTURA((uintptr_t) na); MISTURA((uintptr_t) na->info);
        }
    }
    return h;
}

/* assinatura da ordenacao: campos da struct e conteudo do vetor */
unsigned long long assinaturaOrdenacao(const ResultadoOrdenacao *o){
    unsigned long long h = 1469598103934665603ULL;
    int i;
    MISTURA((uintptr_t) o->ordem); MISTURA((uintptr_t) o->ciclo);
    MISTURA(o->quantidadeOrdenada); MISTURA(o->quantidadeVertices); MISTURA(o->quantidadeCiclo);
    for (i = 0; i < o->quantidadeOrdenada; i++) MISTURA((uintptr_t) o->ordem[i]);
#undef MISTURA
    return h;
}

/* ordena (Kahn) e calcula o CPM; confere sucesso, propriedades, projeto e
   ordenacao inalterados. A ordenacao e liberada; o resultado fica com quem chama. */
int calcularComKahn(pDProjeto p, pResultadoCPM cpm){
    ResultadoOrdenacao ord;
    int cod = ordenacaoTopologica(p->grafo, &ord);
    if (cod != GRAFO_SUCESSO){ iniciarResultadoCPM(cpm); return cod; }
    unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord);
    cod = calcularCPM(p, &ord, cpm);
    VERIFICA(cod == CPM_SUCESSO, "calcularCPM: CPM_SUCESSO");
    VERIFICA(cod == CPM_SUCESSO && conferirPropriedades(p, cpm), "propriedades matematicas");
    VERIFICA(assinaturaProjeto(p) == ap && assinaturaOrdenacao(&ord) == ao,
             "projeto, tarefas, grafo e ordenacao inalterados");
    liberarResultadoOrdenacao(&ord);
    return cod;
}

/* ordem topologica ALEATORIA (Kahn com escolha sorteada entre os prontos),
   so para os testes: gera ordenacoes validas diferentes da do Kahn FIFO */
unsigned long long sementeTeste = 2463534242ULL;
unsigned long long sortear(void){
    sementeTeste ^= sementeTeste << 13; sementeTeste ^= sementeTeste >> 7; sementeTeste ^= sementeTeste << 17;
    return sementeTeste;
}
pVertice *ordemAleatoria(pDProjeto p){
    int V = quantidadeTarefas(p), prontos = 0, n = 0;
    int *graus = malloc(sizeof(int) * (size_t) (V > 0 ? V : 1));
    pVertice *pronto = malloc(sizeof(pVertice) * (size_t) (V > 0 ? V : 1));
    pVertice *ordem  = malloc(sizeof(pVertice) * (size_t) (V > 0 ? V : 1));
    pNoh nv, na;
    for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        graus[v->indice] = v->grauEntrada;
        if (v->grauEntrada == 0) pronto[prontos++] = v;
    }
    while (prontos > 0){
        int k = (int) (sortear() % (unsigned long long) prontos);
        pVertice v = pronto[k];
        pronto[k] = pronto[--prontos];
        ordem[n++] = v;
        for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox){
            pVertice w = (pVertice) na->info;
            if (--graus[w->indice] == 0) pronto[prontos++] = w;
        }
    }
    free(graus);
    free(pronto);
    return ordem;
}

/* executa o programa principal e devolve o codigo de saida */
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
/* conteudo do arquivo sem '\r' (stdout em modo texto no Windows) */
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

/* falha forcada em cada alocacao do calcularCPM */
void falhasEmCadaPosicao(pDProjeto p, const char *nome){
    ResultadoOrdenacao ord;
    ResultadoCPM ref, r;
    int k, erros = 0, coerente = 1, cod;
    ordenacaoTopologica(p->grafo, &ord);
    unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord);
    long vivos = memVivos;

    memIniciarCenario(0);
    cod = calcularCPM(p, &ord, &ref);
    long alocacoes = memContador;
    VERIFICA(cod == CPM_SUCESSO, "referencia sem falha");

    for (k = 1; k <= alocacoes; k++){
        r.tempos = (pTemposTarefa) &r;            /* lixo: deve ser descartado */
        r.quantidadeTarefas = 99; r.duracaoTotal = 99;
        memIniciarCenario(k);
        cod = calcularCPM(p, &ord, &r);
        memIniciarCenario(0);
        if (cod == CPM_ERRO_MEMORIA){
            erros++;
            if (!resultadoCPMVazio(&r)) coerente = 0;
        } else {
            coerente = 0;
            liberarResultadoCPM(&r);
        }
        if (memVivos != vivos + 1) coerente = 0;  /* so o vetor da referencia */
    }
    VERIFICA(cpmIguais(&ref, &ref) && conferirPropriedades(p, &ref), "referencia valida");
    liberarResultadoCPM(&ref);
    printf("      %s: %ld alocacoes; cada uma forcada a falhar -> %d CPM_ERRO_MEMORIA\n",
           nome, alocacoes, erros);
    VERIFICA(erros == alocacoes && alocacoes == 2, "2 alocacoes; cada falha devolve CPM_ERRO_MEMORIA");
    VERIFICA(coerente, "em erro: resultado vazio e nenhum bloco restante");
    VERIFICA(memVivos == vivos && assinaturaProjeto(p) == ap && assinaturaOrdenacao(&ord) == ao,
             "projeto e ordenacao intactos, nada restante");
    liberarResultadoOrdenacao(&ord);
}

/* projeto em cadeia T0 -> T1 -> ... -> T(n-1); duracao(i) = funcao(i) */
pDProjeto projetoCadeia(int n, int duracaoFixa){
    pDProjeto p = criarProjeto();
    char id[32], ant[32];
    int i;
    for (i = 0; i < n; i++){
        snprintf(id, sizeof id, "T%d", i);
        int d = duracaoFixa >= 0 ? duracaoFixa : (int) ((unsigned) i * 7u % 11u);
        if (incluirTarefa(p, id, "cadeia", d) != PROJETO_SUCESSO){ destruirProjeto(p); return NULL; }
    }
    for (i = 1; i < n; i++){
        snprintf(ant, sizeof ant, "T%d", i - 1);
        snprintf(id, sizeof id, "T%d", i);
        if (incluirDependencia(p, ant, id) != PROJETO_SUCESSO){ destruirProjeto(p); return NULL; }
    }
    return p;
}

/* ================================================================== */
int main(void){

    printf("== testeCPM (ES, EF, LS, LF, folga, duracao total - Fase 5) ==\n");
    long vivosInicio = memVivos;
    pDProjeto p;
    ResultadoCPM cpm;
    ResultadoOrdenacao ord;
    int cod;

    /* ================================================================ */
    /* casos basicos                                                    */
    /* ================================================================ */
    secao("exemplo do professor (montado): tabela do PDF, valor a valor");
    p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "A",  0,  3,  0,  3, 0);
    conferirTarefa(p, &cpm, "B",  0,  2,  3,  5, 3);
    conferirTarefa(p, &cpm, "C",  3,  7,  3,  7, 0);
    conferirTarefa(p, &cpm, "D",  3,  5,  5,  7, 2);
    conferirTarefa(p, &cpm, "E",  7, 10,  7, 10, 0);
    conferirTarefa(p, &cpm, "F", 10, 11, 10, 11, 0);
    VERIFICA(cpm.duracaoTotal == 11, "duracao total 11");
    VERIFICA(cpm.quantidadeTarefas == 6, "6 tarefas no resultado");
    VERIFICA(contarTarefasCriticas(&cpm) == 4, "4 criticas (A, C, E, F), 2 nao criticas");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("exemplo lido do arquivo e declarado fora de ordem");
    {
        const char *arquivos[2] = { "Testes/exemplo_enunciado.txt", "Testes/Entradas/fora_de_ordem.txt" };
        int a;
        for (a = 0; a < 2; a++){
            ResultadoLeitura rl;
            p = lerProjeto(arquivos[a], &rl, NULL);
            VERIFICA(p != NULL, arquivos[a]);
            if (p == NULL) continue;
            calcularComKahn(p, &cpm);
            conferirTarefa(p, &cpm, "A",  0,  3,  0,  3, 0);
            conferirTarefa(p, &cpm, "B",  0,  2,  3,  5, 3);
            conferirTarefa(p, &cpm, "C",  3,  7,  3,  7, 0);
            conferirTarefa(p, &cpm, "D",  3,  5,  5,  7, 2);
            conferirTarefa(p, &cpm, "E",  7, 10,  7, 10, 0);
            conferirTarefa(p, &cpm, "F", 10, 11, 10, 11, 0);
            VERIFICA(cpm.duracaoTotal == 11, "duracao total 11");
            liberarResultadoCPM(&cpm);
            destruirProjeto(p);
        }
    }

    secao("uma unica tarefa");
    p = montarProjeto("X:5", "");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "X", 0, 5, 0, 5, 0);
    VERIFICA(cpm.duracaoTotal == 5 && contarTarefasCriticas(&cpm) == 1, "total 5, critica");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("uma tarefa de duracao zero");
    p = montarProjeto("Z:0", "");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "Z", 0, 0, 0, 0, 0);
    VERIFICA(cpm.duracaoTotal == 0 && contarTarefasCriticas(&cpm) == 1, "total 0, critica");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("projeto sem tarefas (V = 0)");
    p = criarProjeto();
    calcularComKahn(p, &cpm);
    VERIFICA(cpm.tempos != NULL && cpm.quantidadeTarefas == 0 && cpm.duracaoTotal == 0,
             "resultado valido e vazio, total 0");
    VERIFICA(contarTarefasCriticas(&cpm) == 0, "0 criticas");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("cadeia A(3) > B(4) > C(5): todas criticas");
    p = montarProjeto("A:3,B:4,C:5", "A>B,B>C");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "A", 0,  3, 0,  3, 0);
    conferirTarefa(p, &cpm, "B", 3,  7, 3,  7, 0);
    conferirTarefa(p, &cpm, "C", 7, 12, 7, 12, 0);
    VERIFICA(cpm.duracaoTotal == 12 && contarTarefasCriticas(&cpm) == 3, "total 12, 3 criticas");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("tarefas independentes 10 e 3 (sem vertices artificiais, D37)");
    p = montarProjeto("L:10,M:3", "");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "L", 0, 10, 0, 10, 0);
    conferirTarefa(p, &cpm, "M", 0,  3, 7, 10, 7);
    VERIFICA(cpm.duracaoTotal == 10, "total 10; a tarefa curta nao e critica");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("todas criticas: losango com ramos iguais");
    p = montarProjeto("A:1,B:2,C:2,D:1", "A>B,A>C,B>D,C>D");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "A", 0, 1, 0, 1, 0);
    conferirTarefa(p, &cpm, "B", 1, 3, 1, 3, 0);
    conferirTarefa(p, &cpm, "C", 1, 3, 1, 3, 0);
    conferirTarefa(p, &cpm, "D", 3, 4, 3, 4, 0);
    VERIFICA(cpm.duracaoTotal == 4 && contarTarefasCriticas(&cpm) == 4, "total 4, 4 criticas");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("tarefas nao criticas: ramo curto com folga");
    p = montarProjeto("I:2,L:6,C:1,F:3", "I>L,I>C,L>F,C>F");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "I", 0,  2, 0,  2, 0);
    conferirTarefa(p, &cpm, "L", 2,  8, 2,  8, 0);
    conferirTarefa(p, &cpm, "C", 2,  3, 7,  8, 5);
    conferirTarefa(p, &cpm, "F", 8, 11, 8, 11, 0);
    VERIFICA(cpm.duracaoTotal == 11 && contarTarefasCriticas(&cpm) == 3, "total 11, C com folga 5");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    /* ================================================================ */
    /* estruturas de grafos                                             */
    /* ================================================================ */
    secao("multiplos vertices iniciais e finais");
    p = montarProjeto("S1:2,S2:5,M:1,F1:3,F2:1", "S1>M,S2>M,M>F1,M>F2");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "S1", 0, 2, 3, 5, 3);
    conferirTarefa(p, &cpm, "S2", 0, 5, 0, 5, 0);
    conferirTarefa(p, &cpm, "M",  5, 6, 5, 6, 0);
    conferirTarefa(p, &cpm, "F1", 6, 9, 6, 9, 0);
    conferirTarefa(p, &cpm, "F2", 6, 7, 8, 9, 2);
    VERIFICA(cpm.duracaoTotal == 9, "total 9; F2 usa a duracao total global como LF");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("componentes desconectados e tarefa isolada");
    p = montarProjeto("A:5,B:5,C:2,D:3,E:0", "A>B,C>D");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "A", 0,  5,  0,  5,  0);
    conferirTarefa(p, &cpm, "B", 5, 10,  5, 10,  0);
    conferirTarefa(p, &cpm, "C", 0,  2,  5,  7,  5);
    conferirTarefa(p, &cpm, "D", 2,  5,  7, 10,  5);
    conferirTarefa(p, &cpm, "E", 0,  0, 10, 10, 10);
    VERIFICA(cpm.duracaoTotal == 10 && contarTarefasCriticas(&cpm) == 2,
             "total 10; o componente curto (C,D) nao e critico");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("multiplos caminhos criticos (so tempos e folgas)");
    /* A>B>D e A>C>D com o mesmo comprimento; X>Y paralelo e mais curto;
       G depende de D e de Y */
    p = montarProjeto("A:2,B:3,C:3,D:1,X:1,Y:2,G:4", "A>B,A>C,B>D,C>D,X>Y,D>G,Y>G");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "A", 0,  2, 0,  2, 0);
    conferirTarefa(p, &cpm, "B", 2,  5, 2,  5, 0);
    conferirTarefa(p, &cpm, "C", 2,  5, 2,  5, 0);
    conferirTarefa(p, &cpm, "D", 5,  6, 5,  6, 0);
    conferirTarefa(p, &cpm, "X", 0,  1, 3,  4, 3);
    conferirTarefa(p, &cpm, "Y", 1,  3, 4,  6, 3);
    conferirTarefa(p, &cpm, "G", 6, 10, 6, 10, 0);
    VERIFICA(cpm.duracaoTotal == 10 && contarTarefasCriticas(&cpm) == 5, "total 10, 5 criticas");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("ordenacoes topologicas validas diferentes: mesmo resultado");
    {
        ResultadoCPM ref, outro;
        pVertice vet[8];
        int n, i, iguais = 0;
        const char *ordens[4] = { "B,A,D,C,E,F", "A,C,B,D,E,F", "B,A,C,D,E,F", "A,B,D,C,E,F" };
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        calcularComKahn(p, &ref);
        for (i = 0; i < 4; i++){
            ordemPorIds(p, ordens[i], vet, &n);
            ResultadoOrdenacao manual = ordenacaoManual(vet, n, 6);
            cod = calcularCPM(p, &manual, &outro);
            if (cod == CPM_SUCESSO && cpmIguais(&ref, &outro)) iguais++;
            liberarResultadoCPM(&outro);
        }
        VERIFICA(iguais == 4, "exemplo: 4 ordens manuais validas = resultado do Kahn");
        liberarResultadoCPM(&ref);
        destruirProjeto(p);

        /* projeto gerado de 400 tarefas: 20 ordens aleatorias validas */
        p = criarProjeto();
        char id[16], id2[16];
        for (i = 0; i < 400; i++){
            snprintf(id, sizeof id, "Q%d", i);
            incluirTarefa(p, id, "x", (int) (sortear() % 20));
        }
        for (i = 0; i < 1200; i++){
            int a = (int) (sortear() % 400), b = (int) (sortear() % 400);
            if (a == b) continue;
            if (a > b){ int t = a; a = b; b = t; }
            snprintf(id, sizeof id, "Q%d", a);
            snprintf(id2, sizeof id2, "Q%d", b);
            incluirDependencia(p, id, id2);
        }
        calcularComKahn(p, &ref);
        iguais = 0;
        for (i = 0; i < 20; i++){
            pVertice *ordem = ordemAleatoria(p);
            ResultadoOrdenacao aleatoria = ordenacaoManual(ordem, 400, 400);
            cod = calcularCPM(p, &aleatoria, &outro);
            if (cod == CPM_SUCESSO && cpmIguais(&ref, &outro)) iguais++;
            liberarResultadoCPM(&outro);
            free(ordem);
        }
        printf("      400 tarefas, %d dependencias, duracao total %lld, %d criticas\n",
               quantidadeDependencias(p), ref.duracaoTotal, contarTarefasCriticas(&ref));
        VERIFICA(iguais == 20, "400 tarefas: 20 ordens aleatorias validas = resultado do Kahn");
        liberarResultadoCPM(&ref);
        destruirProjeto(p);
    }

    /* ================================================================ */
    /* limites numericos                                                */
    /* ================================================================ */
    secao("duracoes zero misturadas");
    p = montarProjeto("A:0,B:5,C:0,D:0", "A>B,B>C");
    calcularComKahn(p, &cpm);
    conferirTarefa(p, &cpm, "A", 0, 0, 0, 0, 0);
    conferirTarefa(p, &cpm, "B", 0, 5, 0, 5, 0);
    conferirTarefa(p, &cpm, "C", 5, 5, 5, 5, 0);
    conferirTarefa(p, &cpm, "D", 0, 0, 5, 5, 5);
    VERIFICA(cpm.duracaoTotal == 5, "total 5");
    liberarResultadoCPM(&cpm);
    destruirProjeto(p);

    secao("duracoes INT_MAX: total acima de 32 bits");
    {
        long long M = INT_MAX;
        char tarefas[128];
        snprintf(tarefas, sizeof tarefas, "A:%d,B:%d,C:%d,P:1", INT_MAX, INT_MAX, INT_MAX);
        p = montarProjeto(tarefas, "A>B,B>C");
        calcularComKahn(p, &cpm);
        conferirTarefa(p, &cpm, "A", 0,     M,     0,     M,     0);
        conferirTarefa(p, &cpm, "B", M,     2 * M, M,     2 * M, 0);
        conferirTarefa(p, &cpm, "C", 2 * M, 3 * M, 2 * M, 3 * M, 0);
        conferirTarefa(p, &cpm, "P", 0,     1,     3 * M - 1, 3 * M, 3 * M - 1);
        VERIFICA(cpm.duracaoTotal == 6442450941LL && cpm.duracaoTotal > (long long) UINT_MAX,
                 "total 6442450941 (> 2^32 - 1)");
        liberarResultadoCPM(&cpm);
        destruirProjeto(p);

        snprintf(tarefas, sizeof tarefas, "U:%d", INT_MAX);
        p = montarProjeto(tarefas, "");
        calcularComKahn(p, &cpm);
        conferirTarefa(p, &cpm, "U", 0, M, 0, M, 0);
        liberarResultadoCPM(&cpm);
        destruirProjeto(p);

        /* convergencia de dois ramos INT_MAX e um de duracao 0 */
        snprintf(tarefas, sizeof tarefas, "R1:%d,R2:%d,R3:0,J:%d", INT_MAX, INT_MAX, INT_MAX);
        p = montarProjeto(tarefas, "R1>J,R2>J,R3>J");
        calcularComKahn(p, &cpm);
        conferirTarefa(p, &cpm, "R3", 0, 0, M, M, M);
        conferirTarefa(p, &cpm, "J",  M, 2 * M, M, 2 * M, 0);
        liberarResultadoCPM(&cpm);
        destruirProjeto(p);
    }

    secao("usa a duracao ATUAL (duracao), nao a original");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        pTarefa b = buscarTarefa(p, "B");
        b->duracao = 7;                            /* original continua 2 */
        calcularComKahn(p, &cpm);
        conferirTarefa(p, &cpm, "B", 0,  7, 0,  7, 0);
        conferirTarefa(p, &cpm, "A", 0,  3, 2,  5, 2);
        conferirTarefa(p, &cpm, "C", 3,  7, 5,  9, 2);
        conferirTarefa(p, &cpm, "D", 7,  9, 7,  9, 0);
        conferirTarefa(p, &cpm, "E", 9, 12, 9, 12, 0);
        conferirTarefa(p, &cpm, "F", 12, 13, 12, 13, 0);
        VERIFICA(cpm.duracaoTotal == 13 && b->duracaoOriginal == 2, "total 13; duracaoOriginal intacta");
        liberarResultadoCPM(&cpm);

        b->duracao = b->duracaoOriginal;           /* restaurada pelo teste */
        calcularComKahn(p, &cpm);
        VERIFICA(cpm.duracaoTotal == 11, "restaurada: total 11 de novo");
        liberarResultadoCPM(&cpm);

        /* duracao atual negativa (a leitura nunca produz): erro, nada alocado */
        long vivos = memVivos;
        b->duracao = -1;
        ordenacaoTopologica(p->grafo, &ord);
        cpm.tempos = NULL;
        cod = calcularCPM(p, &ord, &cpm);
        VERIFICA(cod == CPM_ERRO_DURACAO_INVALIDA && resultadoCPMVazio(&cpm),
                 "duracao negativa: CPM_ERRO_DURACAO_INVALIDA, resultado vazio");
        liberarResultadoOrdenacao(&ord);
        VERIFICA(memVivos == vivos, "nada restante");
        b->duracao = 2;
        destruirProjeto(p);
    }

    /* ================================================================ */
    /* entradas invalidas                                               */
    /* ================================================================ */
    secao("argumentos invalidos");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        ordenacaoTopologica(p->grafo, &ord);
        long vivos = memVivos;
        cpm.tempos = (pTemposTarefa) &cpm; cpm.quantidadeTarefas = 5; cpm.duracaoTotal = 5;
        VERIFICA(calcularCPM(NULL, &ord, &cpm) == CPM_ERRO_PARAMETRO && resultadoCPMVazio(&cpm),
                 "projeto NULL: CPM_ERRO_PARAMETRO, resultado vazio");
        VERIFICA(calcularCPM(p, NULL, &cpm) == CPM_ERRO_PARAMETRO && resultadoCPMVazio(&cpm),
                 "ordenacao NULL: CPM_ERRO_PARAMETRO");
        VERIFICA(calcularCPM(p, &ord, NULL) == CPM_ERRO_PARAMETRO, "resultado NULL: CPM_ERRO_PARAMETRO");
        VERIFICA(validarOrdenacaoCPM(NULL, &ord) == CPM_ERRO_PARAMETRO &&
                 validarOrdenacaoCPM(p, NULL) == CPM_ERRO_PARAMETRO, "validarOrdenacaoCPM com NULL");
        VERIFICA(validarOrdenacaoCPM(p, &ord) == CPM_SUCESSO, "a ordenacao do Kahn e aceita");
        VERIFICA(memVivos == vivos, "nada alocado nos erros");
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);
    }

    secao("ordenacoes rejeitadas (incompletas ou invalidas)");
    {
        pVertice vet[8];
        int n;
        ResultadoOrdenacao falsa;
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        unsigned long long ap = assinaturaProjeto(p);
        long vivos = memVivos;
        ordenacaoTopologica(p->grafo, &ord);

        /* parcial */
        falsa = ord; falsa.quantidadeOrdenada = 5;
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA && resultadoCPMVazio(&cpm),
                 "parcial (5 de 6): INCOMPLETA");
        falsa = ord; falsa.quantidadeVertices = 7; falsa.quantidadeOrdenada = 7;
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "tamanho diferente do projeto: INCOMPLETA");
        falsa = ord; falsa.quantidadeCiclo = 2; falsa.ciclo = ord.ordem;
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "ciclo registrado: INCOMPLETA");
        falsa = ord; falsa.ordem = NULL;
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "vetor de ordem NULL: INCOMPLETA");

        /* indices repetidos, NULL, invalidos */
        ordemPorIds(p, "A,B,C,D,E,E", vet, &n);
        falsa = ordenacaoManual(vet, n, 6);
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA && resultadoCPMVazio(&cpm),
                 "vertice repetido (E duas vezes): INVALIDA");
        ordemPorIds(p, "A,B,C,D,E,F", vet, &n);
        vet[3] = NULL;
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA, "vertice NULL: INVALIDA");
        {
            struct vertice falso = *vert(p, "F");     /* copia: mesmo id, outro ponteiro */
            ordemPorIds(p, "A,B,C,D,E,F", vet, &n);
            vet[5] = &falso;
            VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA,
                     "copia de vertice (indice valido, outro ponteiro): INVALIDA");
            falso.indice = 6;
            VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA, "indice 6 (>= V): INVALIDA");
            falso.indice = -1;
            VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA, "indice -1: INVALIDA");
        }

        /* dependencias desrespeitadas */
        ordemPorIds(p, "C,A,B,D,E,F", vet, &n);
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA,
                 "C antes de A (A -> C): INVALIDA");
        ordemPorIds(p, "A,B,C,D,F,E", vet, &n);
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA,
                 "F antes de E (ultima aresta): INVALIDA");
        ordemPorIds(p, "F,E,D,C,B,A", vet, &n);
        VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA, "ordem invertida: INVALIDA");

        /* ordenacao de OUTRO projeto (mesmo tamanho, mesmos ids) */
        {
            pDProjeto outro = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
            ResultadoOrdenacao ordOutro;
            ordenacaoTopologica(outro->grafo, &ordOutro);
            VERIFICA(calcularCPM(p, &ordOutro, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA,
                     "ordenacao de outro projeto igual: INVALIDA");
            ordemPorIds(p, "A,B,C,D,E,F", vet, &n);
            vet[2] = vert(outro, "C");                /* um so vertice estranho */
            VERIFICA(calcularCPM(p, &falsa, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA,
                     "um vertice de outro projeto no meio: INVALIDA");
            liberarResultadoOrdenacao(&ordOutro);
            destruirProjeto(outro);
            pDProjeto menor = montarProjeto("A:1,B:1", "A>B");
            ordenacaoTopologica(menor->grafo, &ordOutro);
            VERIFICA(calcularCPM(p, &ordOutro, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                     "ordenacao de outro projeto menor: INCOMPLETA");
            liberarResultadoOrdenacao(&ordOutro);
            destruirProjeto(menor);
        }
        VERIFICA(memVivos == vivos + 1 && assinaturaProjeto(p) == ap,
                 "nenhum bloco restante (so a ordenacao), projeto inalterado");

        /* projeto alterado depois da ordenacao: a ordem antiga deixa de valer */
        VERIFICA(incluirDependencia(p, "F", "B") == PROJETO_SUCESSO, "dependencia nova F -> B (cria ciclo)");
        VERIFICA(calcularCPM(p, &ord, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA,
                 "ordem antiga com a aresta nova F -> B: INVALIDA");
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);

        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        ordenacaoTopologica(p->grafo, &ord);
        incluirTarefa(p, "G", "nova", 1);
        VERIFICA(calcularCPM(p, &ord, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "tarefa nova depois da ordenacao: INCOMPLETA");
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);
    }

    secao("ordenacao de grafo ciclico nunca chega ao CPM");
    {
        ResultadoLeitura rl;
        p = lerProjeto("Testes/Entradas/ciclo.txt", &rl, NULL);
        VERIFICA(p != NULL, "ciclo.txt carregado");
        cod = ordenacaoTopologica(p->grafo, &ord);
        VERIFICA(cod == GRAFO_CICLO, "Kahn: GRAFO_CICLO");
        long vivos = memVivos;
        VERIFICA(calcularCPM(p, &ord, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA && resultadoCPMVazio(&cpm),
                 "ordem parcial com ciclo: INCOMPLETA");
        ResultadoOrdenacao semCiclo = ord;            /* ciclo omitido: ainda parcial */
        semCiclo.ciclo = NULL; semCiclo.quantidadeCiclo = 0;
        VERIFICA(calcularCPM(p, &semCiclo, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "mesmo sem o ciclo: parcial, INCOMPLETA");
        VERIFICA(memVivos == vivos, "nada alocado");
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);

        p = montarProjeto("A:1", "A>A");
        cod = ordenacaoTopologica(p->grafo, &ord);
        VERIFICA(cod == GRAFO_CICLO && calcularCPM(p, &ord, &cpm) == CPM_ERRO_ORDENACAO_INCOMPLETA,
                 "autodependencia: INCOMPLETA");
        {
            pVertice vet[1] = { vert(p, "A") };
            ResultadoOrdenacao forjada = ordenacaoManual(vet, 1, 1);
            VERIFICA(calcularCPM(p, &forjada, &cpm) == CPM_ERRO_ORDENACAO_INVALIDA,
                     "ordem 'completa' forjada com o laco A -> A: INVALIDA");
        }
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);
    }

    /* ================================================================ */
    /* integridade e memoria                                            */
    /* ================================================================ */
    secao("execucoes repetidas; projeto e ordenacao preservados");
    {
        ResultadoCPM ref;
        int i, iguais = 0;
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        ordenacaoTopologica(p->grafo, &ord);
        unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord);
        long vivos = memVivos;
        calcularCPM(p, &ord, &ref);
        for (i = 0; i < 50; i++){
            if (calcularCPM(p, &ord, &cpm) == CPM_SUCESSO && cpmIguais(&ref, &cpm)) iguais++;
            liberarResultadoCPM(&cpm);
        }
        VERIFICA(iguais == 50, "50 execucoes: resultados identicos");
        VERIFICA(assinaturaProjeto(p) == ap, "tarefas e grafo inalterados");
        VERIFICA(assinaturaOrdenacao(&ord) == ao, "ordenacao inalterada (campos e vetor)");
        liberarResultadoCPM(&ref);
        VERIFICA(memVivos == vivos, "nada restante");
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);
    }

    secao("multiplos resultados coexistindo e liberacao independente (D38)");
    {
        ResultadoCPM antes, depois;
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        ordenacaoTopologica(p->grafo, &ord);
        long vivos = memVivos;
        calcularCPM(p, &ord, &antes);
        buscarTarefa(p, "B")->duracao = 6;          /* "atraso" de 4 (so para o teste) */
        calcularCPM(p, &ord, &depois);              /* mesma ordenacao reaproveitada */
        VERIFICA(antes.tempos != depois.tempos && memVivos == vivos + 2, "dois vetores distintos");
        VERIFICA(antes.duracaoTotal == 11 && depois.duracaoTotal == 12, "antes 11, depois 12");
        conferirTarefa(p, &antes,  "B", 0, 2, 3, 5, 3);
        conferirTarefa(p, &depois, "B", 0, 6, 0, 6, 0);
        buscarTarefa(p, "B")->duracao = 2;
        liberarResultadoCPM(&antes);
        VERIFICA(resultadoCPMVazio(&antes) && depois.duracaoTotal == 12 && conferirPropriedades(p, &antes) == 0,
                 "liberar um nao afeta o outro");
        conferirTarefa(p, &depois, "D", 6, 8, 6, 8, 0);
        liberarResultadoCPM(&antes);                /* repetida: segura */
        liberarResultadoCPM(NULL);                  /* NULL: segura */
        VERIFICA(memVivos == vivos + 1 && memErros == 0, "liberacao repetida e NULL sem erro");

        /* o resultado continua legivel depois de liberar a ordenacao */
        liberarResultadoOrdenacao(&ord);
        conferirTarefa(p, &depois, "F", 11, 12, 11, 12, 0);
        liberarResultadoCPM(&depois);
        VERIFICA(memVivos == vivos - 1, "ordenacao e resultados liberados");
        destruirProjeto(p);
    }

    secao("consultas: por vertice, por id, criticas");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        calcularComKahn(p, &cpm);
        pVertice b = vert(p, "B");
        VERIFICA(buscarTemposVertice(&cpm, b) == &cpm.tempos[b->indice], "por vertice: acesso direto pelo indice");
        VERIFICA(buscarTemposTarefa(p, &cpm, "B") == &cpm.tempos[b->indice], "por id: mesma posicao");
        VERIFICA(buscarTemposTarefa(p, &cpm, "Z") == NULL && tarefaCritica(p, &cpm, "Z") == CPM_ERRO_PARAMETRO,
                 "id inexistente: NULL / CPM_ERRO_PARAMETRO");
        VERIFICA(buscarTemposVertice(NULL, b) == NULL && buscarTemposVertice(&cpm, NULL) == NULL &&
                 buscarTemposTarefa(NULL, &cpm, "B") == NULL && buscarTemposTarefa(p, &cpm, NULL) == NULL,
                 "argumentos NULL: NULL");
        struct vertice fora = *b;
        fora.indice = 6;
        VERIFICA(buscarTemposVertice(&cpm, &fora) == NULL && verticeCritico(&cpm, &fora) == CPM_ERRO_PARAMETRO,
                 "indice fora do resultado: NULL / CPM_ERRO_PARAMETRO");
        VERIFICA(verticeCritico(&cpm, vert(p, "A")) == 1 && verticeCritico(&cpm, b) == 0,
                 "A critica (1), B nao critica (0)");
        liberarResultadoCPM(&cpm);
        VERIFICA(buscarTemposVertice(&cpm, b) == NULL && contarTarefasCriticas(&cpm) == CPM_ERRO_PARAMETRO &&
                 contarTarefasCriticas(NULL) == CPM_ERRO_PARAMETRO, "resultado liberado: consultas recusadas");
        destruirProjeto(p);
    }

    secao("mostrarTabelaCPM (tabela preliminar)");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        calcularComKahn(p, &cpm);
        FILE *f = fopen("build/teste_tabela_cpm.txt", "wb");
        VERIFICA(f != NULL && mostrarTabelaCPM(p, &cpm, f) == CPM_SUCESSO, "impressa");
        if (f != NULL) fclose(f);
        VERIFICA(strcmp(lerArquivoSemCR("build/teste_tabela_cpm.txt"),
                 "Tarefa   ES   EF   LS   LF   Folga   Critica\n"
                 "A         0    3    0    3       0       Sim\n"
                 "B         0    2    3    5       3       Nao\n"
                 "C         3    7    3    7       0       Sim\n"
                 "D         3    5    5    7       2       Nao\n"
                 "E         7   10    7   10       0       Sim\n"
                 "F        10   11   10   11       0       Sim\n") == 0, "texto exato");
        VERIFICA(mostrarTabelaCPM(NULL, &cpm, stdout) == CPM_ERRO_PARAMETRO &&
                 mostrarTabelaCPM(p, NULL, stdout) == CPM_ERRO_PARAMETRO, "argumentos NULL recusados");
        liberarResultadoCPM(&cpm);
        destruirProjeto(p);
    }

    secao("falha de alocacao em cada posicao possivel");
    {
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        falhasEmCadaPosicao(p, "exemplo");
        destruirProjeto(p);
        p = montarProjeto("X:5", "");
        falhasEmCadaPosicao(p, "uma tarefa");
        destruirProjeto(p);
        p = criarProjeto();
        falhasEmCadaPosicao(p, "projeto vazio");
        destruirProjeto(p);

        /* validarOrdenacaoCPM isolada: 1 alocacao (posicoes) */
        p = montarProjeto(EXEMPLO_TAREFAS, EXEMPLO_DEPS);
        ordenacaoTopologica(p->grafo, &ord);
        long vivos = memVivos;
        memIniciarCenario(1);
        cod = validarOrdenacaoCPM(p, &ord);
        memIniciarCenario(0);
        VERIFICA(cod == CPM_ERRO_MEMORIA && memVivos == vivos, "validarOrdenacaoCPM: falha tratada");
        liberarResultadoOrdenacao(&ord);
        destruirProjeto(p);
    }

    secao("integracao com o ProjetoApp");
    {
        int s = executarApp("Testes/exemplo_enunciado.txt", "build/app_cpm_exemplo.txt");
        VERIFICA(s == 0, "exemplo: saida 0");
        VERIFICA(strcmp(lerArquivoSemCR("build/app_cpm_exemplo.txt"),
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
                 /* Fase 6: a saida do app passou a terminar com os caminhos criticos */
                 "CAMINHOS CRITICOS\n\n"
                 "Caminho 1: A -> C -> E -> F\n"
                 "Duracao: 11\n\n"
                 "Total de caminhos criticos: 1\n") == 0, "exemplo: saida completa identica a esperada");
        s = executarApp("Testes/exemplo_enunciado.txt --resumo", "build/app_cpm_resumo.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_cpm_resumo.txt", "Duracao total: 11 unidades de tempo\n"
                 "Tarefas criticas: 4\nTarefas nao criticas: 2\n") &&
                 arquivoContem("build/app_cpm_resumo.txt", "Tempo do CPM:") &&
                 !arquivoContem("build/app_cpm_resumo.txt", "Tarefa   ES"), "--resumo: totais sem a tabela");
        s = executarApp("Testes/Entradas/fora_de_ordem.txt", "build/app_cpm_fora.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_cpm_fora.txt", "Duracao total: 11 unidades"),
                 "fora de ordem: total 11");
        s = executarApp("Testes/Entradas/ciclo.txt", "build/app_cpm_ciclo.txt");
        VERIFICA(s == 4 && !arquivoContem("build/app_cpm_ciclo.txt", "Resultado CPM") &&
                 !arquivoContem("build/app_cpm_ciclo.txt", "Duracao total"),
                 "ciclo: saida 4 e o CPM nao e executado");
        s = executarApp("Testes/Entradas/invalido_dependencia.txt", "build/app_cpm_inv.txt");
        VERIFICA(s == 1, "arquivo invalido: saida 1 (inalterada)");
        s = executarApp("", "build/app_cpm_uso.txt");
        VERIFICA(s == 2, "uso incorreto: saida 2 (inalterada)");

        FILE *f = fopen("build/teste_cpm_intmax.txt", "wb");
        fprintf(f, "A ; a ; %d ;\nB ; b ; %d ; A\nC ; c ; %d ; B\nD ; d ; 0 ;\n", INT_MAX, INT_MAX, INT_MAX);
        fclose(f);
        s = executarApp("build/teste_cpm_intmax.txt", "build/app_cpm_intmax.txt");
        VERIFICA(s == 0 && arquivoContem("build/app_cpm_intmax.txt", "Duracao total: 6442450941 unidades") &&
                 arquivoContem("build/app_cpm_intmax.txt",
                               "C      4294967294 6442450941 4294967294 6442450941          0       Sim   2147483647   c\n") &&
                 arquivoContem("build/app_cpm_intmax.txt",
                               "D               0          0 6442450941 6442450941 6442450941       Nao            0   d\n"),
                 "app com INT_MAX: valores de 64 bits e colunas alargadas (tabela do RF4)");
    }

    /* ================================================================ */
    /* projetos grandes                                                 */
    /* ================================================================ */
    secao("grande: cadeia de 100.000 tarefas");
    {
        int n = 100000, i, ok = 1;
        p = projetoCadeia(n, -1);
        VERIFICA(p != NULL, "cadeia montada");
        long long esperado = 0;
        for (i = 0; i < n; i++) esperado += (long long) ((unsigned) i * 7u % 11u);
        double t0 = agoraSegundos();
        calcularComKahn(p, &cpm);
        double t1 = agoraSegundos();
        VERIFICA(cpm.duracaoTotal == esperado, "duracao total = soma das duracoes");
        VERIFICA(contarTarefasCriticas(&cpm) == n, "todas criticas");
        long long acumulado = 0;
        pNoh nv;
        for (nv = p->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
            const TemposTarefa *t = buscarTemposVertice(&cpm, (pVertice) nv->info);
            if (t->ES != acumulado || t->LS != acumulado) ok = 0;
            acumulado = t->EF;
        }
        VERIFICA(ok, "ES(i) = LS(i) = soma das anteriores");
        printf("      total %lld; Kahn + CPM + verificacoes %.4f s (-O0, verificador)\n",
               cpm.duracaoTotal, t1 - t0);
        liberarResultadoCPM(&cpm);
        destruirProjeto(p);
    }

    secao("grande: cadeia de 100.000 tarefas com duracao INT_MAX");
    {
        int n = 100000, ok = 1;
        p = projetoCadeia(n, INT_MAX);
        VERIFICA(p != NULL, "cadeia montada");
        calcularComKahn(p, &cpm);
        VERIFICA(cpm.duracaoTotal == 214748364700000LL, "duracao total 214748364700000");
        VERIFICA(contarTarefasCriticas(&cpm) == n, "todas com folga zero");
        const TemposTarefa *ult = buscarTemposTarefa(p, &cpm, "T99999");
        if (ult == NULL || ult->ES != 99999LL * INT_MAX || ult->LF != 214748364700000LL) ok = 0;
        VERIFICA(ok, "ultima tarefa: ES = 99999 * INT_MAX, LF = total");
        printf("      total %lld\n", cpm.duracaoTotal);
        liberarResultadoCPM(&cpm);
        destruirProjeto(p);
    }

    secao("grande: projeto gerado 100.000 tarefas / ~300.000 dependencias");
    {
        ResultadoLeitura rl;
        p = lerProjeto("build/projeto_100000.txt", &rl, NULL);
        VERIFICA(p != NULL, "build/projeto_100000.txt carregado (gerado pelo Makefile)");
        if (p != NULL){
            ResultadoCPM outro;
            ordenacaoTopologica(p->grafo, &ord);
            unsigned long long ap = assinaturaProjeto(p), ao = assinaturaOrdenacao(&ord);
            double t0 = agoraSegundos();
            cod = calcularCPM(p, &ord, &cpm);
            double t1 = agoraSegundos();
            VERIFICA(cod == CPM_SUCESSO && conferirPropriedades(p, &cpm), "sucesso e propriedades");
            VERIFICA(assinaturaProjeto(p) == ap && assinaturaOrdenacao(&ord) == ao,
                     "projeto e ordenacao inalterados");
            pVertice *aleatoria = ordemAleatoria(p);
            ResultadoOrdenacao alt = ordenacaoManual(aleatoria, ord.quantidadeOrdenada, ord.quantidadeVertices);
            VERIFICA(calcularCPM(p, &alt, &outro) == CPM_SUCESSO && cpmIguais(&cpm, &outro),
                     "outra ordem valida (aleatoria): resultado identico");
            printf("      %d tarefas, %d dependencias; total %lld; %d criticas; CPM %.4f s (-O0, verificador)\n",
                   quantidadeTarefas(p), quantidadeDependencias(p), cpm.duracaoTotal,
                   contarTarefasCriticas(&cpm), t1 - t0);
            liberarResultadoCPM(&outro);
            free(aleatoria);
            liberarResultadoCPM(&cpm);
            liberarResultadoOrdenacao(&ord);
            destruirProjeto(p);
        }
    }

    /* ---------------------------------------------------------------- */
    secao("verificador de memoria");
    VERIFICA(memVivos == vivosInicio, "nenhum bloco restante");
    VERIFICA(memErros == 0, "nenhuma liberacao invalida ou dupla");
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld, ainda vivos: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas, memVivos);

    memLiberarTabela();
    return resumoTestes("testeCPM");
}
