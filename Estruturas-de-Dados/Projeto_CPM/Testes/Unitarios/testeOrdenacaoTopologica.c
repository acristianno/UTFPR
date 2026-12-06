/* Testes da ordenacao topologica (Kahn) e da identificacao de ciclos -
   Fase 4, RF2. Biblioteca: Bibliotecas/Cap6 (15_ordenacaoTopologica,
   15_1_identificarCiclo, 15_2_liberarResultadoOrdenacao).

   Verificadores genericos (nao exigem uma sequencia unica):
   - ordem completa: cada vertice exatamente uma vez e, para toda aresta
     u -> v, u antes de v;
   - ordem parcial (grafo com ciclo): sem repeticao, cada vertice da ordem
     tem todos os predecessores antes dele, e todo vertice fora da ordem tem
     ao menos um predecessor fora da ordem (o Kahn foi ate o fim);
   - ciclo: comeca e termina no mesmo vertice, cada par consecutivo e uma
     aresta existente, sem vertices intermediarios repetidos, e nenhum
     vertice do ciclo foi ordenado.
   Sequencias exatas so sao exigidas onde o desempate FIFO (D24) as define.

   Executar a partir de Projeto_CPM/ (usa Testes/... e build/...). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../Projeto/Projeto.h"      /* traz o grafo (com a fila) */

/* ================================================================== */
/* ids textuais (grafos pequenos)                                      */
/* ================================================================== */
int comparaVerticeTexto(void *v1, void *v2){
    return strcmp((char *) ((pVertice) v1)->id, (char *) ((pVertice) v2)->id);
}
unsigned long hashVerticeTexto(void *v){
    return hashString((char *) ((pVertice) v)->id);
}
const char *idTexto(pVertice v){ return (const char *) v->id; }

pDGrafo novoGrafoTexto(void){
    return criarGrafoComHash(0, hashVerticeTexto, comparaVerticeTexto);
}

/* "A,B,C" -> vertices; "A>B,B>C" -> arestas (ids com uma letra ou mais) */
int montarGrafo(pDGrafo g, const char *vertices, const char *arestas){
    static char buf[64][16];
    static int  usados = 0;
    char tmp[1024];
    char *p;
    strcpy(tmp, vertices);
    for (p = strtok(tmp, ","); p != NULL; p = strtok(NULL, ",")){
        /* ids estaticos: o grafo guarda o ponteiro */
        int i, achou = -1;
        for (i = 0; i < usados; i++) if (strcmp(buf[i], p) == 0) achou = i;
        if (achou < 0){ strcpy(buf[usados], p); achou = usados++; }
        if (incluirVertice(g, buf[achou], comparaVerticeTexto) != GRAFO_SUCESSO) return 0;
    }
    if (arestas == NULL || arestas[0] == '\0') return 1;
    strcpy(tmp, arestas);
    for (p = strtok(tmp, ","); p != NULL; p = strtok(NULL, ",")){
        char *seta = strchr(p, '>');
        *seta = '\0';
        if (incluirAresta(g, p, seta + 1, comparaVerticeTexto) != GRAFO_SUCESSO) return 0;
    }
    return 1;
}

/* sequencia de ids (texto) == esperado, ex.: "D,B,C,D" */
int sequenciaIgual(pVertice *vet, int n, const char *esperado){
    char buf[2048] = "";
    int i;
    for (i = 0; i < n; i++){
        if (i > 0) strcat(buf, ",");
        strcat(buf, idTexto(vet[i]));
    }
    return strcmp(buf, esperado) == 0;
}

/* ================================================================== */
/* ids genericos inteiros (grafos grandes e "nao tarefas")             */
/* ================================================================== */
int comparaVerticeInteiro(void *v1, void *v2){
    int a = *(int *) ((pVertice) v1)->id, b = *(int *) ((pVertice) v2)->id;
    return (a > b) - (a < b);
}
unsigned long hashVerticeInteiro(void *v){
    return (unsigned long) (*(int *) ((pVertice) v)->id) * 2654435761UL;
}
pDGrafo novoGrafoInteiro(void){
    return criarGrafoComHash(0, hashVerticeInteiro, comparaVerticeInteiro);
}

/* ================================================================== */
/* verificadores genericos (O(V + E) ou O(V + E * grau) nos pequenos)  */
/* ================================================================== */
int existeAresta(pVertice u, pVertice v){
    pNoh a;
    for (a = u->listaAdjacencias->primeiro; a != NULL; a = a->prox)
        if (a->info == v) return 1;
    return 0;
}

/* posicao[indice] de cada vertice na ordem; -1 se ausente; 0 se repetido */
int *posicoesNaOrdem(pDGrafo g, pResultadoOrdenacao r, int *repetido){
    int V = g->listaVertices->quantidade, i;
    int *pos = malloc(sizeof(int) * (size_t) (V > 0 ? V : 1));
    *repetido = 0;
    for (i = 0; i < V; i++) pos[i] = -1;
    for (i = 0; i < r->quantidadeOrdenada; i++){
        int ind = r->ordem[i]->indice;
        if (ind < 0 || ind >= V || pos[ind] != -1) *repetido = 1;
        else pos[ind] = i;
    }
    return pos;
}

/* 1) cada vertice exatamente uma vez; 2) toda aresta u -> v: u antes de v */
int ordemCompletaValida(pDGrafo g, pResultadoOrdenacao r){
    int repetido, ok = 1;
    pNoh nv, na;
    if (r->quantidadeOrdenada != g->listaVertices->quantidade) return 0;
    if (r->quantidadeVertices != g->listaVertices->quantidade) return 0;
    int *pos = posicoesNaOrdem(g, r, &repetido);
    if (repetido) ok = 0;
    for (nv = g->listaVertices->primeiro; ok && nv != NULL; nv = nv->prox){
        pVertice u = (pVertice) nv->info;
        if (pos[u->indice] < 0) ok = 0;
        for (na = u->listaAdjacencias->primeiro; ok && na != NULL; na = na->prox)
            if (pos[u->indice] >= pos[((pVertice) na->info)->indice]) ok = 0;
    }
    free(pos);
    return ok;
}

/* ordem parcial de um grafo com ciclo (ver cabecalho) */
int ordemParcialValida(pDGrafo g, pResultadoOrdenacao r){
    int repetido, ok = 1;
    pNoh nv, na;
    if (r->quantidadeOrdenada >= g->listaVertices->quantidade) return 0;
    int *pos = posicoesNaOrdem(g, r, &repetido);
    if (repetido) ok = 0;
    for (nv = g->listaVertices->primeiro; ok && nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        int predPendente = 0;
        for (na = v->listaPredecessores->primeiro; na != NULL; na = na->prox){
            int pu = pos[((pVertice) na->info)->indice];
            if (pu < 0) predPendente = 1;
            else if (pos[v->indice] >= 0 && pu >= pos[v->indice]) ok = 0;
        }
        if (pos[v->indice] >= 0 && predPendente) ok = 0;   /* ordenado antes da hora */
        if (pos[v->indice] <  0 && !predPendente) ok = 0;  /* Kahn parou cedo demais */
    }
    free(pos);
    return ok;
}

/* ciclo: fechado, arestas existentes, sem repeticao intermediaria, e so com
   vertices nao ordenados */
int cicloValido(pDGrafo g, pResultadoOrdenacao r){
    int V = g->listaVertices->quantidade, q = r->quantidadeCiclo, i, repetido, ok = 1;
    if (r->ciclo == NULL || q < 2 || q > V + 1) return 0;
    if (r->ciclo[0] != r->ciclo[q - 1]) return 0;
    int *pos   = posicoesNaOrdem(g, r, &repetido);
    char *visto = malloc((size_t) (V > 0 ? V : 1));
    memset(visto, 0, (size_t) (V > 0 ? V : 1));
    for (i = 0; ok && i < q - 1; i++){
        pVertice u = r->ciclo[i], v = r->ciclo[i + 1];
        if (!existeAresta(u, v)) ok = 0;
        if (visto[u->indice]) ok = 0;                       /* repeticao */
        visto[u->indice] = 1;
        if (pos[u->indice] >= 0) ok = 0;                    /* foi ordenado */
    }
    free(pos);
    free(visto);
    return ok;
}

int resultadoVazio(pResultadoOrdenacao r){
    return r->ordem == NULL && r->ciclo == NULL &&
           r->quantidadeOrdenada == 0 && r->quantidadeCiclo == 0;
}

/* assinatura do grafo: indices, graus, ordem e enderecos das listas e de
   cada noh (detecta qualquer alteracao, inclusive troca de nos) */
unsigned long long assinaturaGrafo(pDGrafo g){
    unsigned long long h = 1469598103934665603ULL;
    pNoh nv, na;
#define MISTURA(x) do { h ^= (unsigned long long) (x); h *= 1099511628211ULL; } while (0)
    MISTURA(g->listaVertices->quantidade);
    MISTURA(g->quantidadeArestas);
    for (nv = g->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        MISTURA((uintptr_t) nv); MISTURA((uintptr_t) v);
        MISTURA(v->indice); MISTURA(v->grau); MISTURA(v->grauEntrada);
        MISTURA(v->listaAdjacencias->quantidade); MISTURA(v->listaPredecessores->quantidade);
        for (na = v->listaAdjacencias->primeiro; na != NULL; na = na->prox){
            MISTURA((uintptr_t) na); MISTURA((uintptr_t) na->info);
        }
        MISTURA((uintptr_t) v->listaAdjacencias->ultimo);
        for (na = v->listaPredecessores->primeiro; na != NULL; na = na->prox){
            MISTURA((uintptr_t) na); MISTURA((uintptr_t) na->info);
        }
        MISTURA((uintptr_t) v->listaPredecessores->ultimo);
    }
#undef MISTURA
    return h;
}

/* graus coerentes com as listas (invariante do grafo) */
int grausCoerentes(pDGrafo g){
    pNoh nv;
    for (nv = g->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice v = (pVertice) nv->info;
        if (v->grau != v->listaAdjacencias->quantidade) return 0;
        if (v->grauEntrada != v->listaPredecessores->quantidade) return 0;
    }
    return 1;
}

/* ordena e confere: completa e valida, grafo intacto, sem sobras */
void conferirAciclico(pDGrafo g, const char *esperadoExato){
    ResultadoOrdenacao r;
    long vivos = memVivos;
    unsigned long long antes = assinaturaGrafo(g);
    int cod = ordenacaoTopologica(g, &r);
    VERIFICA(cod == GRAFO_SUCESSO, "aciclico: GRAFO_SUCESSO");
    VERIFICA(cod == GRAFO_SUCESSO && ordemCompletaValida(g, &r), "ordem completa e valida");
    VERIFICA(r.ciclo == NULL && r.quantidadeCiclo == 0, "aciclico: sem ciclo");
    if (esperadoExato != NULL)
        VERIFICA(sequenciaIgual(r.ordem, r.quantidadeOrdenada, esperadoExato),
                 "ordem exata pelo desempate FIFO (D24)");
    VERIFICA(assinaturaGrafo(g) == antes && grausCoerentes(g), "grafo inalterado");
    liberarResultadoOrdenacao(&r);
    VERIFICA(memVivos == vivos && resultadoVazio(&r), "resultado liberado, nada restante");
}

/* ordena grafo com ciclo e confere (ciclo exato opcional) */
void conferirCiclico(pDGrafo g, const char *cicloExato, int ordenadosEsperados){
    ResultadoOrdenacao r;
    long vivos = memVivos;
    unsigned long long antes = assinaturaGrafo(g);
    int cod = ordenacaoTopologica(g, &r);
    VERIFICA(cod == GRAFO_CICLO, "ciclico: GRAFO_CICLO");
    VERIFICA(cod == GRAFO_CICLO && ordemParcialValida(g, &r), "ordem parcial valida e maximal");
    VERIFICA(cod == GRAFO_CICLO && cicloValido(g, &r), "ciclo concreto valido");
    if (ordenadosEsperados >= 0)
        VERIFICA(r.quantidadeOrdenada == ordenadosEsperados, "quantidade ordenada antes do bloqueio");
    if (cicloExato != NULL)
        VERIFICA(sequenciaIgual(r.ciclo, r.quantidadeCiclo, cicloExato), "ciclo exato (deterministico)");
    VERIFICA(assinaturaGrafo(g) == antes && grausCoerentes(g), "grafo inalterado");
    liberarResultadoOrdenacao(&r);
    VERIFICA(memVivos == vivos && resultadoVazio(&r), "resultado liberado, nada restante");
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
int arquivoContem(const char *caminho, const char *trecho){
    static char buf[1 << 16];
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) return 0;
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    /* stdout em modo texto no Windows grava "\r\n": compara sem os '\r' */
    size_t i, j = 0;
    for (i = 0; i < n; i++)
        if (buf[i] != '\r') buf[j++] = buf[i];
    buf[j] = '\0';
    return strstr(buf, trecho) != NULL;
}

/* falha forcada em cada alocacao da ordenacao: em erro, resultado vazio e
   nada restante; ao final (sem falha), o resultado e o de referencia */
void falhasEmCadaPosicao(pDGrafo g, int codigoEsperado, const char *nome){
    ResultadoOrdenacao ref, r;
    int k, erros = 0, cod;
    unsigned long long antes = assinaturaGrafo(g);
    long vivos = memVivos;

    memIniciarCenario(0);
    cod = ordenacaoTopologica(g, &ref);
    long alocacoes = memContador;
    VERIFICA(cod == codigoEsperado, "referencia sem falha");

    int coerente = 1;
    for (k = 1; k <= alocacoes; k++){
        memIniciarCenario(k);
        cod = ordenacaoTopologica(g, &r);
        memIniciarCenario(0);
        if (cod == GRAFO_ERRO_MEMORIA){
            erros++;
            if (!resultadoVazio(&r)) coerente = 0;
        } else {
            coerente = 0;         /* toda alocacao e necessaria: deveria falhar */
            liberarResultadoOrdenacao(&r);
        }
        if (memVivos != vivos + (long) (ref.ordem != NULL) + (long) (ref.ciclo != NULL))
            coerente = 0;         /* so os vetores da referencia continuam vivos */
    }
    liberarResultadoOrdenacao(&ref);
    printf("      %s: %ld alocacoes; cada uma forcada a falhar -> %d GRAFO_ERRO_MEMORIA\n",
           nome, alocacoes, erros);
    VERIFICA(erros == alocacoes, "cada falha devolve GRAFO_ERRO_MEMORIA");
    VERIFICA(coerente, "em erro: resultado vazio e nenhum bloco restante");
    VERIFICA(memVivos == vivos && assinaturaGrafo(g) == antes, "grafo intacto, nada restante");
}

/* ================================================================== */
int main(void){

    printf("== testeOrdenacaoTopologica (Kahn e ciclos, Fase 4) ==\n");
    long vivosInicio = memVivos;
    pDGrafo g;
    ResultadoOrdenacao r;
    int cod;

    /* ---------------------------------------------------------------- */
    secao("exemplo do professor (6 tarefas): A,B,C,D,E,F");
    g = novoGrafoTexto();
    VERIFICA(montarGrafo(g, "A,B,C,D,E,F", "A>C,A>D,B>D,C>E,D>E,E>F"), "montagem");
    conferirAciclico(g, "A,B,C,D,E,F");
    destruirGrafo(g, NULL);

    secao("exemplo do professor lido do arquivo (modulo Projeto)");
    {
        ResultadoLeitura rl;
        pDProjeto p = lerProjeto("Testes/exemplo_enunciado.txt", &rl, NULL);
        VERIFICA(p != NULL, "carregado");
        if (p != NULL){
            cod = ordenacaoTopologica(p->grafo, &r);
            VERIFICA(cod == GRAFO_SUCESSO && ordemCompletaValida(p->grafo, &r), "ordem valida");
            char buf[64] = "";
            int i;
            for (i = 0; i < r.quantidadeOrdenada; i++){
                if (i) strcat(buf, ",");
                strcat(buf, ((pTarefa) r.ordem[i]->id)->id);
            }
            VERIFICA(strcmp(buf, "A,B,C,D,E,F") == 0, "A,B,C,D,E,F (PDF)");
            liberarResultadoOrdenacao(&r);
            destruirProjeto(p);
        }
    }

    /* ---------------------------------------------------------------- */
    secao("grafo vazio");
    g = novoGrafoTexto();
    cod = ordenacaoTopologica(g, &r);
    VERIFICA(cod == GRAFO_SUCESSO, "vazio: GRAFO_SUCESSO");
    VERIFICA(r.quantidadeOrdenada == 0 && r.quantidadeVertices == 0 && r.ciclo == NULL,
             "nenhum vertice, sem ciclo");
    liberarResultadoOrdenacao(&r);
    VERIFICA(identificarCiclo(g, &r) == GRAFO_ERRO_PARAMETRO, "identificarCiclo: nada a procurar");
    destruirGrafo(g, NULL);

    secao("um unico vertice");
    g = novoGrafoTexto();
    montarGrafo(g, "A", "");
    conferirAciclico(g, "A");
    destruirGrafo(g, NULL);

    secao("vertices independentes: ordem de inclusao (D24)");
    g = novoGrafoTexto();
    montarGrafo(g, "Q,W,E,R,T", "");
    conferirAciclico(g, "Q,W,E,R,T");
    destruirGrafo(g, NULL);

    secao("grafo desconectado (tres componentes)");
    g = novoGrafoTexto();
    montarGrafo(g, "A,B,C,X,Y,Z", "A>B,X>Y,Y>Z");
    conferirAciclico(g, "A,C,X,B,Y,Z");
    destruirGrafo(g, NULL);

    secao("cadeia declarada ao contrario: E,D,C,B,A com A>B>C>D>E");
    g = novoGrafoTexto();
    montarGrafo(g, "E,D,C,B,A", "A>B,B>C,C>D,D>E");
    conferirAciclico(g, "A,B,C,D,E");
    destruirGrafo(g, NULL);

    secao("multiplas ordenacoes possiveis (verificacao generica)");
    g = novoGrafoTexto();
    /* diamantes e vertices soltos: muitas ordens validas */
    montarGrafo(g, "S,M,N,O,P,T,U", "S>M,S>N,S>O,M>T,N>T,O>P,P>T");
    conferirAciclico(g, NULL);
    /* outra ordem de inclusao do mesmo grafo: ordem diferente, tambem valida */
    {
        pDGrafo g2 = novoGrafoTexto();
        ResultadoOrdenacao r1, r2;
        montarGrafo(g2, "U,T,P,O,N,M,S", "S>O,S>N,S>M,P>T,O>P,N>T,M>T");
        ordenacaoTopologica(g, &r1);
        ordenacaoTopologica(g2, &r2);
        VERIFICA(ordemCompletaValida(g, &r1) && ordemCompletaValida(g2, &r2), "as duas validas");
        printf("      ordem 1: ");
        int i;
        for (i = 0; i < r1.quantidadeOrdenada; i++) printf("%s%s", i ? " " : "", idTexto(r1.ordem[i]));
        printf(" | ordem 2: ");
        for (i = 0; i < r2.quantidadeOrdenada; i++) printf("%s%s", i ? " " : "", idTexto(r2.ordem[i]));
        printf("\n");
        liberarResultadoOrdenacao(&r1);
        liberarResultadoOrdenacao(&r2);
        destruirGrafo(g2, NULL);
    }
    destruirGrafo(g, NULL);

    secao("tarefas declaradas fora de ordem (arquivo)");
    {
        ResultadoLeitura rl;
        pDProjeto p = lerProjeto("Testes/Entradas/fora_de_ordem.txt", &rl, NULL);
        VERIFICA(p != NULL, "carregado");
        if (p != NULL){
            cod = ordenacaoTopologica(p->grafo, &r);
            VERIFICA(cod == GRAFO_SUCESSO && ordemCompletaValida(p->grafo, &r), "ordem valida");
            liberarResultadoOrdenacao(&r);
            destruirProjeto(p);
        }
    }

    /* ---------------------------------------------------------------- */
    secao("ciclo simples A>B>C>A");
    g = novoGrafoTexto();
    montarGrafo(g, "A,B,C", "A>B,B>C,C>A");
    conferirCiclico(g, "A,B,C,A", 0);
    destruirGrafo(g, NULL);

    secao("ciclo de dois vertices C>E>C (exemplo do PDF)");
    g = novoGrafoTexto();
    montarGrafo(g, "A,C,E", "A>C,E>C,C>E");
    conferirCiclico(g, "C,E,C", 1);
    destruirGrafo(g, NULL);

    secao("autodependencia A>A");
    g = novoGrafoTexto();
    montarGrafo(g, "A", "A>A");
    conferirCiclico(g, "A,A", 0);
    destruirGrafo(g, NULL);
    g = novoGrafoTexto();
    montarGrafo(g, "X,A,B,C", "X>A,A>A,A>B,B>C");     /* laco no meio de uma cadeia */
    conferirCiclico(g, "A,A", 1);
    destruirGrafo(g, NULL);

    secao("vertice bloqueado fora do ciclo: percurso E,D,C,B,D");
    g = novoGrafoTexto();
    montarGrafo(g, "E,D,C,B", "D>E,C>D,B>C,D>B");
    conferirCiclico(g, "D,B,C,D", 0);                   /* E fica de fora */
    destruirGrafo(g, NULL);
    g = novoGrafoTexto();                               /* cauda longa de bloqueados */
    montarGrafo(g, "Z5,Z4,Z3,Z2,Z1,P,Q", "Z4>Z5,Z3>Z4,Z2>Z3,Z1>Z2,P>Z1,Q>P,P>Q");
    conferirCiclico(g, "P,Q,P", 0);
    destruirGrafo(g, NULL);

    secao("multiplos ciclos");
    g = novoGrafoTexto();
    montarGrafo(g, "A,B,C,D,E,F,G,H", "A>B,B>C,C>A,C>D,D>E,E>F,F>D,G>H,H>G,F>G");
    conferirCiclico(g, NULL, 0);
    destruirGrafo(g, NULL);
    g = novoGrafoTexto();                               /* ciclos que compartilham vertices */
    montarGrafo(g, "R,A,B,C,D", "R>A,A>B,B>A,B>C,C>D,D>B,C>A");
    conferirCiclico(g, NULL, 1);
    destruirGrafo(g, NULL);

    secao("ciclo em componente desconectado");
    g = novoGrafoTexto();
    montarGrafo(g, "A,B,C,D,X,Y,Z", "A>B,B>C,C>D,X>Y,Y>Z,Z>X");
    conferirCiclico(g, "X,Y,Z,X", 4);   /* percurso X,Z,Y,X -> X>Y>Z>X */
    destruirGrafo(g, NULL);

    /* ---------------------------------------------------------------- */
    secao("identificadores genericos (inteiros, nao tarefas)");
    {
        static int ids[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        int i;
        g = novoGrafoInteiro();
        for (i = 9; i >= 0; i--) incluirVertice(g, &ids[i], comparaVerticeInteiro);
        for (i = 0; i < 9; i++) incluirAresta(g, &ids[i], &ids[i + 1], comparaVerticeInteiro);
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(cod == GRAFO_SUCESSO && ordemCompletaValida(g, &r), "cadeia 0..9 valida");
        int crescente = 1;
        for (i = 0; i < r.quantidadeOrdenada; i++) if (*(int *) r.ordem[i]->id != i) crescente = 0;
        VERIFICA(crescente, "0,1,...,9");
        liberarResultadoOrdenacao(&r);
        incluirAresta(g, &ids[9], &ids[3], comparaVerticeInteiro);  /* fecha 3..9 */
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(cod == GRAFO_CICLO && cicloValido(g, &r) && ordemParcialValida(g, &r), "ciclo valido");
        VERIFICA(r.quantidadeCiclo == 8 && r.quantidadeOrdenada == 3, "ciclo 3..9 (7 vertices + fechamento)");
        liberarResultadoOrdenacao(&r);
        destruirGrafo(g, NULL);
    }
    {
        ResultadoLeitura rl;
        pDProjeto p = lerProjeto("Testes/Entradas/ciclo.txt", &rl, NULL);
        VERIFICA(p != NULL, "ciclo.txt carregado");
        if (p != NULL){
            cod = ordenacaoTopologica(p->grafo, &r);
            VERIFICA(cod == GRAFO_CICLO && cicloValido(p->grafo, &r), "ciclo.txt: ciclo valido");
            char buf[64] = "";
            int i;
            for (i = 0; i < r.quantidadeCiclo; i++){
                if (i) strcat(buf, ",");
                strcat(buf, ((pTarefa) r.ciclo[i]->id)->id);
            }
            VERIFICA(strcmp(buf, "C,E,C") == 0, "ciclo.txt: C -> E -> C (PDF)");
            liberarResultadoOrdenacao(&r);
            destruirProjeto(p);
        }
    }

    /* ---------------------------------------------------------------- */
    secao("execucoes repetidas sobre o mesmo grafo");
    {
        ResultadoOrdenacao r1, r2;
        int i, iguais = 1, rodada;
        g = novoGrafoTexto();
        montarGrafo(g, "A,B,C,D,E,F", "A>C,A>D,B>D,C>E,D>E,E>F");
        unsigned long long antes = assinaturaGrafo(g);
        ordenacaoTopologica(g, &r1);
        for (rodada = 0; rodada < 50; rodada++){
            ordenacaoTopologica(g, &r2);
            if (r2.quantidadeOrdenada != r1.quantidadeOrdenada) iguais = 0;
            for (i = 0; iguais && i < r1.quantidadeOrdenada; i++)
                if (r1.ordem[i] != r2.ordem[i]) iguais = 0;
            liberarResultadoOrdenacao(&r2);
        }
        liberarResultadoOrdenacao(&r1);
        VERIFICA(iguais, "aciclico: 50 execucoes, mesmo resultado");
        VERIFICA(assinaturaGrafo(g) == antes, "grafo inalterado apos 51 execucoes");
        destruirGrafo(g, NULL);

        g = novoGrafoTexto();
        montarGrafo(g, "E,D,C,B", "D>E,C>D,B>C,D>B");
        antes = assinaturaGrafo(g);
        ordenacaoTopologica(g, &r1);
        for (rodada = 0; rodada < 50; rodada++){
            ordenacaoTopologica(g, &r2);
            if (r2.quantidadeCiclo != r1.quantidadeCiclo) iguais = 0;
            for (i = 0; iguais && i < r1.quantidadeCiclo; i++)
                if (r1.ciclo[i] != r2.ciclo[i]) iguais = 0;
            liberarResultadoOrdenacao(&r2);
        }
        liberarResultadoOrdenacao(&r1);
        VERIFICA(iguais, "ciclico: 50 execucoes, mesmo ciclo");
        VERIFICA(assinaturaGrafo(g) == antes, "grafo inalterado apos 51 execucoes");
        destruirGrafo(g, NULL);
    }

    secao("preservacao de graus e listas (conferencia explicita)");
    {
        g = novoGrafoTexto();
        montarGrafo(g, "A,B,C,D", "A>B,B>C,C>B,C>D,A>D,D>D");
        int grausS[4], grausE[4], i = 0, ok = 1;
        pNoh nv;
        for (nv = g->listaVertices->primeiro; nv != NULL; nv = nv->prox, i++){
            grausS[i] = ((pVertice) nv->info)->grau;
            grausE[i] = ((pVertice) nv->info)->grauEntrada;
        }
        unsigned long long antes = assinaturaGrafo(g);
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(cod == GRAFO_CICLO, "ciclo detectado");
        i = 0;
        for (nv = g->listaVertices->primeiro; nv != NULL; nv = nv->prox, i++)
            if (((pVertice) nv->info)->grau != grausS[i] || ((pVertice) nv->info)->grauEntrada != grausE[i]) ok = 0;
        VERIFICA(ok, "graus de entrada e de saida iguais aos de antes");
        VERIFICA(assinaturaGrafo(g) == antes, "listas de sucessores e predecessores (nos e ordem) iguais");
        VERIFICA(g->quantidadeArestas == 6 && g->tabelaArestas->quantidade == 6 &&
                 g->tabelaVertices->quantidade == 4, "contadores e tabelas hash iguais");
        liberarResultadoOrdenacao(&r);
        destruirGrafo(g, NULL);
    }

    /* ---------------------------------------------------------------- */
    secao("parametros invalidos e estrutura incoerente");
    {
        VERIFICA(ordenacaoTopologica(NULL, &r) == GRAFO_ERRO_PARAMETRO && resultadoVazio(&r), "grafo NULL");
        g = novoGrafoTexto();
        montarGrafo(g, "A,B,C", "A>B,B>C,C>B");
        VERIFICA(ordenacaoTopologica(g, NULL) == GRAFO_ERRO_PARAMETRO, "resultado NULL");
        VERIFICA(identificarCiclo(NULL, &r) == GRAFO_ERRO_PARAMETRO, "identificarCiclo: grafo NULL");
        VERIFICA(identificarCiclo(g, NULL) == GRAFO_ERRO_PARAMETRO, "identificarCiclo: resultado NULL");
        iniciarResultadoOrdenacao(&r, 0);
        VERIFICA(identificarCiclo(g, &r) == GRAFO_ERRO_PARAMETRO, "identificarCiclo: sem ordem");

        long vivos = memVivos;
        pVertice b = buscarVertice(g, "B", comparaVerticeTexto);
        b->indice = 7;                                       /* fora de 0..V-1 */
        VERIFICA(ordenacaoTopologica(g, &r) == GRAFO_ERRO_ESTRUTURA && resultadoVazio(&r), "indice fora do intervalo");
        b->indice = 0;                                       /* repetido (A tem 0) */
        VERIFICA(ordenacaoTopologica(g, &r) == GRAFO_ERRO_ESTRUTURA && resultadoVazio(&r), "indice repetido");
        b->indice = 1;                                       /* restaura */
        VERIFICA(memVivos == vivos, "erros nao deixam blocos");

        /* identificarCiclo isolado, sobre o resultado do Kahn */
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(cod == GRAFO_CICLO, "ciclo B,C");
        pVertice *cicloAntigo = r.ciclo;
        r.ciclo = NULL; r.quantidadeCiclo = 0;
        free(cicloAntigo);
        VERIFICA(identificarCiclo(g, &r) == GRAFO_CICLO && cicloValido(g, &r) &&
                 sequenciaIgual(r.ciclo, r.quantidadeCiclo, "B,C,B"), "identificarCiclo isolado: B,C,B");
        /* ordem incoerente: diz que B foi processado (nao veio do Kahn) */
        pVertice *ordemAntiga = r.ordem;
        pVertice falsa[2];
        falsa[0] = ordemAntiga[0];
        falsa[1] = b;
        free(r.ciclo); r.ciclo = NULL;
        r.ordem = falsa; r.quantidadeOrdenada = 2;
        VERIFICA(identificarCiclo(g, &r) == GRAFO_ERRO_ESTRUTURA && r.ciclo == NULL, "ordem incoerente detectada");
        r.ordem = ordemAntiga; r.quantidadeOrdenada = 1;
        liberarResultadoOrdenacao(&r);
        VERIFICA(memVivos == vivos, "nada restante");
        destruirGrafo(g, NULL);
    }

    secao("destruicao do resultado");
    {
        g = novoGrafoTexto();
        montarGrafo(g, "A,B,C", "A>B,B>C,C>B");
        long vivos = memVivos;
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(memVivos == vivos + 2, "resultado com ciclo: 2 blocos (ordem e ciclo)");
        liberarResultadoOrdenacao(&r);
        VERIFICA(memVivos == vivos && resultadoVazio(&r), "liberar: so os 2 vetores");
        liberarResultadoOrdenacao(&r);                      /* segunda vez: nada */
        liberarResultadoOrdenacao(NULL);
        VERIFICA(memErros == 0 && memVivos == vivos, "liberar duas vezes / NULL: seguro");
        VERIFICA(buscarVertice(g, "B", comparaVerticeTexto) != NULL && grausCoerentes(g),
                 "vertices continuam no grafo");
        cod = ordenacaoTopologica(g, &r);
        destruirGrafo(g, NULL);          /* ordem certa: resultado antes; aqui, so */
        liberarResultadoOrdenacao(&r);   /* vetores, sem tocar nos vertices        */
VERIFICA(memErros == 0, "liberar apos o grafo nao toca vertices");
        VERIFICA(memVivos == vivosInicio, "tudo liberado");
    }

    secao("mostrarSequenciaTarefas (modulo Projeto)");
    {
        ResultadoLeitura rl;
        pDProjeto p = lerProjeto("Testes/exemplo_enunciado.txt", &rl, NULL);
        ordenacaoTopologica(p->grafo, &r);
        FILE *f = fopen("build/teste_sequencia.txt", "wb");
        mostrarSequenciaTarefas(r.ordem, r.quantidadeOrdenada, 0, f);  fputc('|', f);
        mostrarSequenciaTarefas(r.ordem, r.quantidadeOrdenada, 6, f);  fputc('|', f);
        mostrarSequenciaTarefas(r.ordem, r.quantidadeOrdenada, 4, f);  fputc('|', f);
        mostrarSequenciaTarefas(r.ordem, r.quantidadeOrdenada, 1, f);  fputc('|', f);
        mostrarSequenciaTarefas(r.ordem, 0, 0, f);
        fclose(f);
        VERIFICA(arquivoContem("build/teste_sequencia.txt",
                 "A -> B -> C -> D -> E -> F|A -> B -> C -> D -> E -> F|A -> B -> C -> ... -> F|... -> F|"),
                 "completa, limite exato, abreviada");
        liberarResultadoOrdenacao(&r);
        destruirProjeto(p);
    }

    /* ---------------------------------------------------------------- */
    secao("falha de alocacao em cada posicao possivel");
    {
        g = novoGrafoTexto();
        montarGrafo(g, "A,B,C,D,E,F", "A>C,A>D,B>D,C>E,D>E,E>F");
        falhasEmCadaPosicao(g, GRAFO_SUCESSO, "exemplo (aciclico)");
        destruirGrafo(g, NULL);
        g = novoGrafoTexto();
        montarGrafo(g, "E,D,C,B,A", "D>E,C>D,B>C,D>B,A>B");
        falhasEmCadaPosicao(g, GRAFO_CICLO, "ciclo com bloqueado");
        destruirGrafo(g, NULL);
        g = novoGrafoTexto();
        montarGrafo(g, "A", "A>A");
        falhasEmCadaPosicao(g, GRAFO_CICLO, "autodependencia");
        destruirGrafo(g, NULL);
        g = novoGrafoTexto();
        falhasEmCadaPosicao(g, GRAFO_SUCESSO, "grafo vazio");
        destruirGrafo(g, NULL);

        /* identificarCiclo isolado: 3 alocacoes (posicao, percurso, ciclo) */
        g = novoGrafoTexto();
        montarGrafo(g, "A,B,C", "A>B,B>C,C>B");
        ordenacaoTopologica(g, &r);
        free(r.ciclo); r.ciclo = NULL; r.quantidadeCiclo = 0;
        long vivos = memVivos;
        int k, erros = 0;
        for (k = 1; k <= 3; k++){
            memIniciarCenario(k);
            cod = identificarCiclo(g, &r);
            memIniciarCenario(0);
            if (cod == GRAFO_ERRO_MEMORIA && r.ciclo == NULL && memVivos == vivos) erros++;
        }
        VERIFICA(erros == 3, "identificarCiclo: cada uma das 3 falhas tratada");
        VERIFICA(identificarCiclo(g, &r) == GRAFO_CICLO && cicloValido(g, &r), "sem falha: ciclo valido");
        liberarResultadoOrdenacao(&r);
        destruirGrafo(g, NULL);
    }

    /* ---------------------------------------------------------------- */
    secao("integracao com o ProjetoApp (codigos de saida e texto)");
    {
        int s;
        s = executarApp("Testes/exemplo_enunciado.txt", "build/app_exemplo.txt");
        VERIFICA(s == 0, "exemplo: saida 0");
        VERIFICA(arquivoContem("build/app_exemplo.txt", "Ordenacao topologica:\nA -> B -> C -> D -> E -> F\n"),
                 "exemplo: ordem impressa");
        VERIFICA(arquivoContem("build/app_exemplo.txt", "Projeto viavel: nenhuma dependencia circular."),
                 "exemplo: viavel");
        s = executarApp("Testes/Entradas/ciclo.txt", "build/app_ciclo.txt");
        VERIFICA(s == 4, "ciclo: saida 4 (projeto inviavel)");
        VERIFICA(arquivoContem("build/app_ciclo.txt", "ERRO: projeto inviavel.") &&
                 arquivoContem("build/app_ciclo.txt", "Ciclo: C -> E -> C\n"), "ciclo: C -> E -> C");
        VERIFICA(!arquivoContem("build/app_ciclo.txt", "viavel:"), "ciclo: nao se declara viavel");
        s = executarApp("Testes/Entradas/ciclo.txt --resumo", "build/app_ciclo_resumo.txt");
        VERIFICA(s == 4 && arquivoContem("build/app_ciclo_resumo.txt", "Ciclo: C -> E -> C\n"),
                 "ciclo --resumo: saida 4 e ciclo");
        s = executarApp("Testes/Entradas/autodependencia.txt", "build/app_auto.txt");
        VERIFICA(s == 4 && arquivoContem("build/app_auto.txt", "Ciclo: B -> B\n"), "autodependencia: B -> B");
        s = executarApp("Testes/Entradas/ciclo_bloqueado.txt", "build/app_bloq.txt");
        VERIFICA(s == 4 && arquivoContem("build/app_bloq.txt", "Ciclo: B -> C -> D -> B\n"),
                 "bloqueado fora do ciclo: B -> C -> D -> B");
        s = executarApp("Testes/Entradas/fora_de_ordem.txt", "build/app_fora.txt");
        VERIFICA(s == 0, "fora de ordem: saida 0");
        s = executarApp("Testes/Entradas/invalido_dependencia.txt", "build/app_inv.txt");
        VERIFICA(s == 1, "arquivo invalido: saida 1 (inalterada)");
        s = executarApp("", "build/app_uso.txt");
        VERIFICA(s == 2, "uso incorreto: saida 2 (inalterada)");
    }

    /* ---------------------------------------------------------------- */
    secao("grande: cadeia aciclica de 100.000 vertices");
    {
        int n = 100000, i;
        int *ids = malloc(sizeof(int) * (size_t) n);
        g = novoGrafoInteiro();
        /* inclusao em ordem inversa: a fila so recebe o ultimo incluido */
        for (i = n - 1; i >= 0; i--){ ids[i] = i; incluirVertice(g, &ids[i], comparaVerticeInteiro); }
        for (i = 0; i + 1 < n; i++) incluirAresta(g, &ids[i], &ids[i + 1], comparaVerticeInteiro);
        unsigned long long antes = assinaturaGrafo(g);
        double t0 = agoraSegundos();
        cod = ordenacaoTopologica(g, &r);
        double t1 = agoraSegundos();
        VERIFICA(cod == GRAFO_SUCESSO && ordemCompletaValida(g, &r), "ordem valida");
        int ok = 1;
        for (i = 0; i < n; i++) if (*(int *) r.ordem[i]->id != i) ok = 0;
        VERIFICA(ok, "0,1,...,99999");
        VERIFICA(assinaturaGrafo(g) == antes, "grafo inalterado");
        printf("      Kahn (-O0, com verificador de memoria): %.4f s\n", t1 - t0);
        liberarResultadoOrdenacao(&r);
        destruirGrafo(g, NULL);
        free(ids);
    }

    secao("grande: ciclo de 100.000 vertices");
    {
        int n = 100000, i;
        int *ids = malloc(sizeof(int) * (size_t) n);
        g = novoGrafoInteiro();
        for (i = 0; i < n; i++){ ids[i] = i; incluirVertice(g, &ids[i], comparaVerticeInteiro); }
        for (i = 0; i < n; i++) incluirAresta(g, &ids[i], &ids[(i + 1) % n], comparaVerticeInteiro);
        unsigned long long antes = assinaturaGrafo(g);
        double t0 = agoraSegundos();
        cod = ordenacaoTopologica(g, &r);
        double t1 = agoraSegundos();
        VERIFICA(cod == GRAFO_CICLO && r.quantidadeOrdenada == 0, "ciclo, nada ordenado");
        VERIFICA(r.quantidadeCiclo == n + 1 && cicloValido(g, &r), "ciclo com os 100.000 vertices, valido");
        VERIFICA(*(int *) r.ciclo[0]->id == 0 && *(int *) r.ciclo[1]->id == 1, "0 -> 1 -> ... -> 99999 -> 0");
        VERIFICA(assinaturaGrafo(g) == antes, "grafo inalterado");
        printf("      Kahn + ciclo (-O0, com verificador): %.4f s\n", t1 - t0);
        liberarResultadoOrdenacao(&r);

        /* cauda de bloqueados: 100.000 vertices fora de um laco 0 -> 0 */
        destruirGrafo(g, NULL);
        g = novoGrafoInteiro();
        for (i = n - 1; i >= 0; i--) incluirVertice(g, &ids[i], comparaVerticeInteiro);
        incluirAresta(g, &ids[0], &ids[0], comparaVerticeInteiro);
        for (i = 0; i + 1 < n; i++) incluirAresta(g, &ids[i], &ids[i + 1], comparaVerticeInteiro);
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(cod == GRAFO_CICLO && r.quantidadeCiclo == 2 && *(int *) r.ciclo[0]->id == 0 &&
                 cicloValido(g, &r), "percurso de 100.000 passos ate o laco 0 -> 0");
        liberarResultadoOrdenacao(&r);
        destruirGrafo(g, NULL);
        free(ids);
    }

    secao("grande: projeto gerado 100.000 tarefas / ~300.000 dependencias");
    {
        ResultadoLeitura rl;
        double t0 = agoraSegundos();
        pDProjeto p = lerProjeto("build/projeto_100000.txt", &rl, NULL);
        double t1 = agoraSegundos();
        VERIFICA(p != NULL, "build/projeto_100000.txt carregado (gerado pelo Makefile)");
        if (p != NULL){
            pDGrafo pg = p->grafo;
            unsigned long long antes = assinaturaGrafo(pg);
            double t2 = agoraSegundos();
            cod = ordenacaoTopologica(pg, &r);
            double t3 = agoraSegundos();
            VERIFICA(cod == GRAFO_SUCESSO && ordemCompletaValida(pg, &r), "DAG: ordem completa e valida");
            VERIFICA(assinaturaGrafo(pg) == antes, "grafo inalterado");
            printf("      %d tarefas, %d dependencias; leitura %.2f s, Kahn %.4f s (-O0, verificador)\n",
                   quantidadeTarefas(p), quantidadeDependencias(p), t1 - t0, t3 - t2);

            /* fecha um ciclo longo: a partir da ultima tarefa da ordem, segue
               o primeiro predecessor ate 1000 vezes e liga a ultima ao inicio */
            pVertice fim = r.ordem[r.quantidadeOrdenada - 1], ini = fim;
            int passos = 0;
            while (passos < 1000 && ini->listaPredecessores->primeiro != NULL){
                ini = (pVertice) ini->listaPredecessores->primeiro->info;
                passos++;
            }
            liberarResultadoOrdenacao(&r);
            VERIFICA(incluirDependencia(p, ((pTarefa) fim->id)->id, ((pTarefa) ini->id)->id) == PROJETO_SUCESSO,
                     "aresta de retorno incluida");
            cod = ordenacaoTopologica(pg, &r);
            VERIFICA(cod == GRAFO_CICLO && cicloValido(pg, &r) && ordemParcialValida(pg, &r),
                     "ciclo introduzido: detectado e valido");
            int usaNova = 0, q;
            for (q = 0; cod == GRAFO_CICLO && q + 1 < r.quantidadeCiclo; q++)
                if (r.ciclo[q] == fim && r.ciclo[q + 1] == ini) usaNova = 1;
            VERIFICA(usaNova, "o ciclo passa pela unica aresta de retorno");
            printf("      ciclo introduzido com %d tarefas; %d de %d ordenadas antes do bloqueio\n",
                   r.quantidadeCiclo - 1, r.quantidadeOrdenada, r.quantidadeVertices);
            liberarResultadoOrdenacao(&r);
            destruirProjeto(p);
        }
    }

    secao("grande: 100.000 vertices e 300.000 arestas aleatorias (com ciclos)");
    {
        int n = 100000, m = 300000, i, incluidas = 0;
        int *ids = malloc(sizeof(int) * (size_t) n);
        unsigned long long s = 12345;
        g = novoGrafoInteiro();
        for (i = 0; i < n; i++){ ids[i] = i; incluirVertice(g, &ids[i], comparaVerticeInteiro); }
        while (incluidas < m){
            s ^= s << 13; s ^= s >> 7; s ^= s << 17;
            int a = (int) (s % (unsigned long long) n);
            s ^= s << 13; s ^= s >> 7; s ^= s << 17;
            int b = (int) (s % (unsigned long long) n);
            if (incluirAresta(g, &ids[a], &ids[b], comparaVerticeInteiro) == GRAFO_SUCESSO) incluidas++;
        }
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(cod == GRAFO_CICLO && cicloValido(g, &r) && ordemParcialValida(g, &r),
                 "ciclo valido e ordem parcial maximal");
        printf("      %d ordenados antes do bloqueio; ciclo com %d vertices\n",
               r.quantidadeOrdenada, r.quantidadeCiclo - 1);
        liberarResultadoOrdenacao(&r);
        destruirGrafo(g, NULL);

        /* mesmo tamanho, aciclico: arestas so de indice menor para maior,
           mas incluidas com origem e destino embaralhados na inclusao */
        g = novoGrafoInteiro();
        for (i = n - 1; i >= 0; i--) incluirVertice(g, &ids[i], comparaVerticeInteiro);
        incluidas = 0;
        while (incluidas < m){
            s ^= s << 13; s ^= s >> 7; s ^= s << 17;
            int a = (int) (s % (unsigned long long) n);
            s ^= s << 13; s ^= s >> 7; s ^= s << 17;
            int b = (int) (s % (unsigned long long) n);
            if (a == b) continue;
            if (a > b){ int t = a; a = b; b = t; }
            if (incluirAresta(g, &ids[a], &ids[b], comparaVerticeInteiro) == GRAFO_SUCESSO) incluidas++;
        }
        cod = ordenacaoTopologica(g, &r);
        VERIFICA(cod == GRAFO_SUCESSO && ordemCompletaValida(g, &r), "aciclico: ordem completa e valida");
        liberarResultadoOrdenacao(&r);
        destruirGrafo(g, NULL);
        free(ids);
    }

    /* ---------------------------------------------------------------- */
    secao("verificador de memoria");
    VERIFICA(memVivos == vivosInicio, "nenhum bloco restante");
    VERIFICA(memErros == 0, "nenhuma liberacao invalida ou dupla");
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld, ainda vivos: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas, memVivos);

    memLiberarTabela();
    return resumoTestes("testeOrdenacaoTopologica");
}
