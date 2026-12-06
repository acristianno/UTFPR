/* Testes da biblioteca de grafo adaptada (Bibliotecas/Cap6) - Fase 2.
   Cada cenario roda nos dois modos: com tabela hash (criarGrafoComHash, o modo
   que o CPM usara) e sem hash (criarGrafo, compatibilidade com o original). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../Bibliotecas/Cap6/Grafo.h"

/* ---- funcoes do "usuario" do grafo: ids textuais ---- */
int comparaVerticeTexto(void *v1, void *v2){
    return strcmp((char *) ((pVertice) v1)->id, (char *) ((pVertice) v2)->id);
}
unsigned long hashVerticeTexto(void *v){
    return hashString((char *) ((pVertice) v)->id);
}

pDGrafo novoGrafo(int comHash){
    if (comHash) return criarGrafoComHash(0, hashVerticeTexto, comparaVerticeTexto);
    return criarGrafo();
}

pVertice busca(pDGrafo g, const char *id){
    return buscarVertice(g, (void *) id, comparaVerticeTexto);
}
int aresta(pDGrafo g, const char *o, const char *d){
    return incluirAresta(g, (void *) o, (void *) d, comparaVerticeTexto);
}
int vertice(pDGrafo g, const char *id){
    return incluirVertice(g, (void *) id, comparaVerticeTexto);
}

/* quantas vezes "alvo" aparece na lista */
int ocorrencias(pDLista l, pVertice alvo){
    int n = 0;
    pNoh a;
    for (a = l->primeiro; a != NULL; a = a->prox) if (a->info == alvo) n++;
    return n;
}

/* lista de ids (na ordem) igual ao texto esperado, ex.: "C,D" */
int listaIds(pDLista l, const char *esperado){
    char buf[256] = "";
    pNoh a;
    for (a = l->primeiro; a != NULL; a = a->prox){
        if (buf[0] != '\0') strcat(buf, ",");
        strcat(buf, (char *) ((pVertice) a->info)->id);
    }
    return strcmp(buf, esperado) == 0;
}

/* invariantes completos do grafo (custo alto: so para grafos pequenos) */
int grafoConsistente(pDGrafo g){
    int k = 0;
    long somaSaida = 0, somaEntrada = 0;
    pNoh nv, na;
    for (nv = g->listaVertices->primeiro; nv != NULL; nv = nv->prox, k++){
        pVertice u = (pVertice) nv->info;
        if (u->indice != k) return 0;                                   /* indice estavel */
        if (u->grau != u->listaAdjacencias->quantidade) return 0;       /* grau = saida */
        if (u->grauEntrada != u->listaPredecessores->quantidade) return 0;
        if (busca(g, (char *) u->id) != u) return 0;                    /* indice por id */
        somaSaida   += u->grau;
        somaEntrada += u->grauEntrada;
        for (na = u->listaAdjacencias->primeiro; na != NULL; na = na->prox){
            pVertice v = (pVertice) na->info;
            if (ocorrencias(u->listaAdjacencias, v) != 1) return 0;     /* sem repetidas */
            if (ocorrencias(v->listaPredecessores, u) != 1) return 0;   /* espelho */
        }
        for (na = u->listaPredecessores->primeiro; na != NULL; na = na->prox){
            pVertice w = (pVertice) na->info;
            if (ocorrencias(w->listaAdjacencias, u) != 1) return 0;
        }
    }
    if (k != g->listaVertices->quantidade) return 0;
    if (somaSaida != g->quantidadeArestas || somaEntrada != g->quantidadeArestas) return 0;
    if (g->tabelaVertices != NULL && g->tabelaVertices->quantidade != k) return 0;
    if (g->tabelaArestas  != NULL && g->tabelaArestas->quantidade != g->quantidadeArestas) return 0;
    return 1;
}

/* grafo do exemplo do enunciado: A..F e 6 dependencias */
const char *IDS[] = {"A", "B", "C", "D", "E", "F"};
void montarExemplo(pDGrafo g){
    int i;
    for (i = 0; i < 6; i++) vertice(g, IDS[i]);
    aresta(g, "A", "C");
    aresta(g, "A", "D");
    aresta(g, "B", "D");
    aresta(g, "C", "E");
    aresta(g, "D", "E");
    aresta(g, "E", "F");
}

int visitadosDFS = 0;
void contaVisita(void *v){ (void) v; visitadosDFS++; }

char *copiarTexto(const char *s){
    char *c = malloc(strlen(s) + 1);
    if (c != NULL) strcpy(c, s);
    return c;
}
long idsLiberados = 0;
void liberaId(void *p){ idsLiberados++; free(p); }

/* ------------------------------------------------------------------
   Testes das correcoes complementares (N3, N4): buscarVerticesIncidentes,
   existeCaminho e getCaminho.
   ------------------------------------------------------------------ */

/* algoritmo ORIGINAL de buscarVerticesIncidentes, usado como referencia */
pDLista incidentesReferencia(pDGrafo g, pVertice vDest){
    pDLista l = criarLista();
    pNoh atual;
    for (atual = g->listaVertices->primeiro; atual != NULL; atual = atual->prox){
        pVertice v = (pVertice) atual->info;
        if (contemInfo(v->listaAdjacencias, vDest, comparaVerticeTexto) != 0)
            incluirInfo(l, v);
    }
    return l;
}

/* mesmas referencias, na mesma ordem */
int mesmaLista(pDLista a, pDLista b){
    pNoh x = a->primeiro, y = b->primeiro;
    while (x != NULL && y != NULL){
        if (x->info != y->info) return 0;
        x = x->prox; y = y->prox;
    }
    return x == NULL && y == NULL && a->quantidade == b->quantidade;
}

void liberarLista(pDLista l){
    if (l == NULL) return;
    destruirLista(l);
    free(l);
}

/* FuncaoAlocacao do "usuario" para getCaminho: copia rasa do vertice */
long copiasVertice = 0;
void *copiarVertice(void *info){
    pVertice c = malloc(sizeof(Vertice));
    if (c != NULL){ *c = *(pVertice) info; copiasVertice++; }
    return c;
}
void liberarCopiaVertice(void *info){ free(info); }

/* nenhum elemento do caminho e um vertice do grafo (todos sao copias) */
int todosSaoCopias(pDGrafo g, pDLista caminho){
    pNoh a;
    for (a = caminho->primeiro; a != NULL; a = a->prox)
        if (busca(g, (char *) ((pVertice) a->info)->id) == a->info) return 0;
    return 1;
}

char nomesAleatorios[40][6];
unsigned long long sementeTeste = 12345;
int sortearTeste(int n){
    sementeTeste = sementeTeste * 6364136223846793005ULL + 1442695040888963407ULL;
    return (int) ((sementeTeste >> 33) % (unsigned long long) n);
}

void testarOperacoesCorrigidas(int modo, const char *nomeModo){
    char titulo[120];
    pDGrafo g;
    int i;

    sprintf(titulo, "%s buscarVerticesIncidentes via predecessores (N4)", nomeModo);
    secao(titulo);
    {
        long antes = memVivos;
        /* ordem: arestas incluidas "fora de ordem" (B -> D antes de A -> D) */
        g = novoGrafo(modo);
        vertice(g, "A"); vertice(g, "B"); vertice(g, "D");
        aresta(g, "B", "D");
        aresta(g, "A", "D");
        aresta(g, "D", "D");                       /* laco */
        pDLista l = buscarVerticesIncidentes(g, busca(g, "D"), comparaVerticeTexto);
        VERIFICA(l != NULL && listaIds(l, "A,B,D"),
                 "ordem da listaVertices (A,B,D), nao a de inclusao das arestas");
        liberarLista(l);
        {
            Vertice temporario;
            char idCopia[] = "D";
            temporario.id = idCopia;            /* vertice fora do grafo, so com id */
            l = buscarVerticesIncidentes(g, &temporario, comparaVerticeTexto);
            VERIFICA(l != NULL && listaIds(l, "A,B,D"), "aceita vertice temporario (so com id)");
            liberarLista(l);
            temporario.id = "Z";
            l = buscarVerticesIncidentes(g, &temporario, comparaVerticeTexto);
            VERIFICA(l != NULL && l->quantidade == 0, "vertice inexistente: lista vazia");
            liberarLista(l);
        }
        l = buscarVerticesIncidentes(g, busca(g, "A"), comparaVerticeTexto);
        VERIFICA(l != NULL && l->quantidade == 0, "vertice sem predecessores: lista vazia");
        liberarLista(l);
        destruirGrafo(g, NULL);

        /* equivalencia com o algoritmo original em um grafo aleatorio com ciclos */
        g = novoGrafo(modo);
        for (i = 0; i < 40; i++){ sprintf(nomesAleatorios[i], "V%d", i); vertice(g, nomesAleatorios[i]); }
        for (i = 0; i < 160; i++)
            aresta(g, nomesAleatorios[sortearTeste(40)], nomesAleatorios[sortearTeste(40)]);
        int iguais = 1;
        pNoh nv;
        for (nv = g->listaVertices->primeiro; nv != NULL; nv = nv->prox){
            pDLista nova = buscarVerticesIncidentes(g, (pVertice) nv->info, comparaVerticeTexto);
            pDLista ref  = incidentesReferencia(g, (pVertice) nv->info);
            if (nova == NULL || !mesmaLista(nova, ref)) iguais = 0;
            liberarLista(nova);
            liberarLista(ref);
        }
        VERIFICA(iguais, "resultado identico ao do algoritmo original para os 40 vertices");
        destruirGrafo(g, NULL);
        VERIFICA(memVivos == antes, "sem vazamento");

        /* falha de alocacao em cada posicao */
        g = novoGrafo(modo);
        montarExemplo(g);
        long k, base = memVivos;
        int semVazamento = 1, resultadoValido = 1;
        for (k = 1; k <= 4; k++){
            memIniciarCenario(k);
            l = buscarVerticesIncidentes(g, busca(g, "E"), comparaVerticeTexto);
            if (l != NULL && !listaIds(l, "C,D")) resultadoValido = 0;
            liberarLista(l);
            memIniciarCenario(0);
            if (memVivos != base) semVazamento = 0;
        }
        VERIFICA(resultadoValido, "com falha de alocacao: NULL ou resultado correto");
        VERIFICA(semVazamento, "com falha de alocacao: sem vazamento");
        destruirGrafo(g, NULL);
    }

    sprintf(titulo, "%s existeCaminho sem vazamentos (N3)", nomeModo);
    secao(titulo);
    {
        long antes = memVivos;
        g = novoGrafo(modo);
        montarExemplo(g);
        vertice(g, "X"); vertice(g, "Y");
        aresta(g, "X", "Y"); aresta(g, "Y", "X");    /* ciclo isolado */
        VERIFICA(existeCaminho(g, "A", "F", comparaVerticeTexto) == 1, "A -> F existe");
        VERIFICA(existeCaminho(g, "B", "E", comparaVerticeTexto) == 1, "B -> E existe");
        VERIFICA(existeCaminho(g, "C", "D", comparaVerticeTexto) == 0, "C -> D nao existe");
        VERIFICA(existeCaminho(g, "A", "A", comparaVerticeTexto) == 1, "origem == destino");
        VERIFICA(existeCaminho(g, "A", "X", comparaVerticeTexto) == 0, "destino em ciclo inalcancavel");
        VERIFICA(existeCaminho(g, "A", "Q", comparaVerticeTexto) == 0, "vertice inexistente");
        {
            long semGrafo = memVivos;
            for (i = 0; i < 20; i++) existeCaminho(g, "A", "F", comparaVerticeTexto);
            VERIFICA(memVivos == semGrafo, "20 chamadas: nenhum bloco a mais");
        }
        /* falha de alocacao em cada posicao: nunca responde errado, nunca vaza */
        {
            long k, total, base = memVivos;
            int respostaValida = 1, semVazamento = 1, houveErro = 0;
            memIniciarCenario(0);
            existeCaminho(g, "A", "F", comparaVerticeTexto);
            total = memContador;
            for (k = 1; k <= total; k++){
                memIniciarCenario(k);
                int r = existeCaminho(g, "A", "F", comparaVerticeTexto);
                memIniciarCenario(0);
                if (r == GRAFO_ERRO_MEMORIA) houveErro = 1;
                else if (r != 1) respostaValida = 0;
                if (memVivos != base) semVazamento = 0;
            }
            printf("    existeCaminho(A, F): %ld alocacoes; cada uma foi forcada a falhar\n", total);
            VERIFICA(respostaValida && houveErro, "retorna 1 ou GRAFO_ERRO_MEMORIA, nunca resposta errada");
            VERIFICA(semVazamento, "nenhum vazamento em nenhum cenario de falha");
        }
        destruirGrafo(g, NULL);
        VERIFICA(memVivos == antes, "sem vazamento");
    }

    sprintf(titulo, "%s getCaminho sem vazamentos (N3)", nomeModo);
    secao(titulo);
    {
        long antes = memVivos;
        pDLista c;
        g = novoGrafo(modo);
        montarExemplo(g);
        long comGrafo = memVivos;

        copiasVertice = 0;
        c = getCaminho(g, "A", "F", comparaVerticeTexto, copiarVertice);
        VERIFICA(c != NULL && listaIds(c, "A,C,E,F"), "caminho A,C,E,F (mesmo do original)");
        VERIFICA(c != NULL && todosSaoCopias(g, c) && copiasVertice == 4,
                 "todos os elementos sao copias feitas por fa (4 copias)");
        if (c != NULL){ destruirListaInfo(c, liberarCopiaVertice); free(c); }
        VERIFICA(memVivos == comGrafo, "liberando copias e lista, nada sobra");

        c = getCaminho(g, "A", "F", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "A,C,E,F") && c->primeiro->info == busca(g, "A"),
                 "fa == NULL: referencias aos vertices do grafo");
        liberarLista(c);

        VERIFICA(getCaminho(g, "F", "A", comparaVerticeTexto, copiarVertice) == NULL, "F -> A: NULL");
        VERIFICA(getCaminho(g, "B", "C", comparaVerticeTexto, copiarVertice) == NULL, "B -> C: NULL");
        VERIFICA(getCaminho(g, "A", "Q", comparaVerticeTexto, copiarVertice) == NULL, "inexistente: NULL");
        c = getCaminho(g, "D", "D", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "D"), "origem == destino: caminho de um vertice");
        liberarLista(c);
        VERIFICA(memVivos == comGrafo, "nenhum vazamento nos casos sem caminho");

        /* falha de alocacao em cada posicao (fa == NULL: so alocacoes da biblioteca) */
        {
            long k, total;
            int respostaValida = 1, semVazamento = 1;
            memIniciarCenario(0);
            c = getCaminho(g, "A", "F", comparaVerticeTexto, NULL);
            total = memContador;
            liberarLista(c);
            for (k = 1; k <= total; k++){
                memIniciarCenario(k);
                c = getCaminho(g, "A", "F", comparaVerticeTexto, NULL);
                memIniciarCenario(0);
                if (c != NULL && !listaIds(c, "A,C,E,F")) respostaValida = 0;
                liberarLista(c);
                if (memVivos != comGrafo) semVazamento = 0;
            }
            printf("    getCaminho(A, F): %ld alocacoes; cada uma foi forcada a falhar\n", total);
            VERIFICA(respostaValida, "NULL ou o caminho correto");
            VERIFICA(semVazamento, "nenhum vazamento em nenhum cenario de falha");
        }
        destruirGrafo(g, NULL);

        /* ciclo com a origem alcancavel: a busca termina (A -> B, B <-> C) */
        g = novoGrafo(modo);
        vertice(g, "A"); vertice(g, "B"); vertice(g, "C");
        aresta(g, "A", "B"); aresta(g, "B", "C"); aresta(g, "C", "B");
        c = getCaminho(g, "A", "C", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "A,B,C"), "com ciclo e origem alcancavel: A,B,C");
        liberarLista(c);
        destruirGrafo(g, NULL);
        VERIFICA(memVivos == antes, "sem vazamento");
    }

    sprintf(titulo, "%s getCaminho em grafos ciclicos e com lacos (N5)", nomeModo);
    secao(titulo);
    {
        long antes = memVivos;
        pDLista c;

        /* ciclo B <-> C alcancavel a partir do destino, origem inalcancavel:
           no original a recursao nao terminava */
        g = novoGrafo(modo);
        vertice(g, "A"); vertice(g, "B"); vertice(g, "C");
        aresta(g, "B", "C"); aresta(g, "C", "B");
        VERIFICA(getCaminho(g, "A", "C", comparaVerticeTexto, NULL) == NULL,
                 "ciclo sem caminho: termina e retorna NULL");
        VERIFICA(getCaminho(g, "A", "C", comparaVerticeTexto, copiarVertice) == NULL,
                 "idem com fa (nenhuma copia sobra)");
        c = getCaminho(g, "B", "C", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "B,C"), "dentro do ciclo: B,C");
        liberarLista(c);
        c = getCaminho(g, "C", "B", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "C,B"), "dentro do ciclo: C,B");
        liberarLista(c);
        destruirGrafo(g, NULL);

        /* lacos */
        g = novoGrafo(modo);
        vertice(g, "A"); vertice(g, "B");
        aresta(g, "B", "B");
        VERIFICA(getCaminho(g, "A", "B", comparaVerticeTexto, NULL) == NULL,
                 "laco sem caminho: termina e retorna NULL");
        aresta(g, "A", "B");
        c = getCaminho(g, "A", "B", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "A,B"), "laco com caminho: A,B (laco nao repete B)");
        liberarLista(c);
        c = getCaminho(g, "B", "B", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "B"), "origem == destino com laco: B");
        liberarLista(c);
        destruirGrafo(g, NULL);

        /* ciclo visitado ANTES da origem na ordem dos incidentes:
           incidentes(Y) = X, A (ordem de inclusao) -> X ja visitado e pulado */
        g = novoGrafo(modo);
        vertice(g, "X"); vertice(g, "Y"); vertice(g, "A");
        aresta(g, "Y", "X"); aresta(g, "X", "Y"); aresta(g, "A", "Y");
        c = getCaminho(g, "A", "X", comparaVerticeTexto, NULL);
        VERIFICA(c != NULL && listaIds(c, "A,Y,X"), "ciclo antes da origem: A,Y,X");
        liberarLista(c);

        /* falha de alocacao em cada posicao, com e sem caminho */
        {
            long k, total, base = memVivos;
            int respostaValida = 1, semVazamento = 1;
            const char *destinos[2][3] = {{"A", "X", "A,Y,X"}, {"Y", "A", ""}};
            int caso;
            for (caso = 0; caso < 2; caso++){
                const char *o = destinos[caso][0], *d = destinos[caso][1], *esperado = destinos[caso][2];
                memIniciarCenario(0);
                c = getCaminho(g, (void *) o, (void *) d, comparaVerticeTexto, NULL);
                total = memContador;
                liberarLista(c);
                for (k = 1; k <= total; k++){
                    memIniciarCenario(k);
                    c = getCaminho(g, (void *) o, (void *) d, comparaVerticeTexto, NULL);
                    memIniciarCenario(0);
                    if (c != NULL && (esperado[0] == '\0' || !listaIds(c, esperado))) respostaValida = 0;
                    liberarLista(c);
                    if (memVivos != base) semVazamento = 0;
                }
                printf("    getCaminho(%s, %s) em grafo ciclico: %ld alocacoes; cada uma forcada a falhar\n",
                       o, d, total);
            }
            VERIFICA(respostaValida, "com falhas: NULL ou o caminho correto (nunca caminho falso)");
            VERIFICA(semVazamento, "com falhas: nenhum vazamento");
        }
        destruirGrafo(g, NULL);

        /* grafo aleatorio com ciclos e lacos: para TODOS os pares (u, v),
           getCaminho encontra caminho se e somente se existeCaminho == 1, e o
           caminho devolvido e valido e simples */
        g = novoGrafo(modo);
        sementeTeste = 999;
        for (i = 0; i < 25; i++){ sprintf(nomesAleatorios[i], "V%d", i); vertice(g, nomesAleatorios[i]); }
        for (i = 0; i < 40; i++)
            aresta(g, nomesAleatorios[sortearTeste(25)], nomesAleatorios[sortearTeste(25)]);
        {
            int u, v, coerente = 1, valido = 1, comCaminho = 0, semCaminho = 0;
            for (u = 0; u < 25; u++)
                for (v = 0; v < 25; v++){
                    char *o = nomesAleatorios[u], *d = nomesAleatorios[v];
                    int existe = existeCaminho(g, o, d, comparaVerticeTexto);
                    c = getCaminho(g, o, d, comparaVerticeTexto, NULL);
                    if ((c != NULL) != (existe == 1)) coerente = 0;
                    if (c != NULL){
                        pNoh a, b;
                        comCaminho++;
                        if (c->primeiro->info != busca(g, o) || c->ultimo->info != busca(g, d)) valido = 0;
                        for (a = c->primeiro; a != NULL; a = a->prox){
                            if (a->prox != NULL &&
                                ocorrencias(((pVertice) a->info)->listaAdjacencias, (pVertice) a->prox->info) != 1)
                                valido = 0;                         /* aresta inexistente */
                            for (b = a->prox; b != NULL; b = b->prox)
                                if (a->info == b->info) valido = 0; /* vertice repetido */
                        }
                    } else semCaminho++;
                    liberarLista(c);
                }
            printf("    grafo aleatorio 25 vertices / 40 arestas: %d pares com caminho, %d sem\n",
                   comCaminho, semCaminho);
            VERIFICA(coerente, "625 pares: getCaminho != NULL <=> existeCaminho == 1");
            VERIFICA(valido, "todo caminho devolvido liga origem a destino por arestas reais, sem repetir vertice");
            VERIFICA(comCaminho > 0 && semCaminho > 0, "o grafo testa os dois casos");
        }
        destruirGrafo(g, NULL);
        VERIFICA(memVivos == antes, "sem vazamento");
    }
}

int main(void){
    int modo;
    char titulo[120];

    printf("Teste do grafo (Cap6)\n");

    for (modo = 1; modo >= 0; modo--){
        const char *nomeModo = modo ? "[com hash]" : "[sem hash]";
        pDGrafo g;
        /* blocos vivos no inicio do modo; cada cenario deve voltar a este valor */
        long base = memVivos;

        sprintf(titulo, "%s grafo vazio", nomeModo);
        secao(titulo);
        g = novoGrafo(modo);
        VERIFICA(g != NULL, "grafo criado");
        VERIFICA(g->listaVertices->quantidade == 0 && g->quantidadeArestas == 0, "V = 0, E = 0");
        VERIFICA(busca(g, "A") == NULL, "busca em grafo vazio retorna NULL");
        VERIFICA(aresta(g, "A", "B") == GRAFO_NAO_ENCONTRADO, "aresta sem vertices: NAO_ENCONTRADO");
        VERIFICA(grafoConsistente(g), "consistente");
        destruirGrafo(g, NULL);
        VERIFICA(memVivos == base, "destruicao completa");

        sprintf(titulo, "%s grafo com um unico vertice (e laco)", nomeModo);
        secao(titulo);
        g = novoGrafo(modo);
        {
            char outroA[] = "A";     /* mesmo texto, outro endereco */
            VERIFICA(vertice(g, "A") == GRAFO_SUCESSO, "inclui A");
            pVertice a = busca(g, "A");
            VERIFICA(a != NULL && a->indice == 0 && a->grau == 0 && a->grauEntrada == 0, "A: indice 0, graus 0");
            VERIFICA(vertice(g, outroA) == GRAFO_JA_EXISTE, "duplicado (por conteudo) recusado");
            VERIFICA(g->listaVertices->quantidade == 1, "continua com 1 vertice");
            VERIFICA(busca(g, outroA) == a && strcmp((char *) a->id, "A") == 0, "busca por conteudo acha o original");
            VERIFICA(aresta(g, "A", "Z") == GRAFO_NAO_ENCONTRADO, "destino inexistente");
            VERIFICA(aresta(g, "Z", "A") == GRAFO_NAO_ENCONTRADO, "origem inexistente");
            VERIFICA(g->quantidadeArestas == 0 && a->grau == 0, "nada mudou");
            VERIFICA(aresta(g, "A", "A") == GRAFO_SUCESSO, "laco A -> A aceito (e um ciclo)");
            VERIFICA(a->grau == 1 && a->grauEntrada == 1, "laco: grau 1, grauEntrada 1");
            VERIFICA(aresta(g, "A", "A") == GRAFO_JA_EXISTE, "laco repetido recusado");
            VERIFICA(grafoConsistente(g), "consistente");
        }
        destruirGrafo(g, NULL);
        VERIFICA(memVivos == base, "destruicao completa");

        sprintf(titulo, "%s exemplo do enunciado: arestas dirigidas e graus", nomeModo);
        secao(titulo);
        g = novoGrafo(modo);
        montarExemplo(g);
        {
            int i, indicesOk = 1;
            int entrada[] = {0, 0, 1, 2, 2, 1};
            int saida[]   = {2, 1, 1, 1, 1, 0};
            int grausOk = 1;
            for (i = 0; i < 6; i++){
                pVertice v = busca(g, IDS[i]);
                if (v == NULL || v->indice != i) indicesOk = 0;
                else if (v->grauEntrada != entrada[i] || v->grau != saida[i]) grausOk = 0;
            }
            VERIFICA(g->listaVertices->quantidade == 6 && g->quantidadeArestas == 6, "V = 6, E = 6");
            VERIFICA(indicesOk, "indices 0..5 na ordem de inclusao");
            VERIFICA(grausOk, "grauEntrada A0 B0 C1 D2 E2 F1 e grau(saida) A2 B1 C1 D1 E1 F0");
            VERIFICA(listaIds(busca(g, "A")->listaAdjacencias, "C,D"), "sucessores(A) = C,D");
            VERIFICA(listaIds(busca(g, "D")->listaPredecessores, "A,B"), "predecessores(D) = A,B");
            VERIFICA(listaIds(busca(g, "E")->listaPredecessores, "C,D"), "predecessores(E) = C,D");
            VERIFICA(listaIds(busca(g, "F")->listaAdjacencias, ""), "F sem sucessores");
            VERIFICA(listaIds(busca(g, "A")->listaPredecessores, ""), "A sem predecessores");
            VERIFICA(aresta(g, "A", "C") == GRAFO_JA_EXISTE, "aresta repetida A -> C recusada");
            VERIFICA(busca(g, "C")->grauEntrada == 1 && g->quantidadeArestas == 6, "graus inalterados");
            VERIFICA(aresta(g, "A", "Z") == GRAFO_NAO_ENCONTRADO && g->quantidadeArestas == 6,
                     "dependencia inexistente nao altera o grafo");
            VERIFICA(grafoConsistente(g), "sucessores x predecessores consistentes");
        }

        sprintf(titulo, "%s operacoes herdadas continuam funcionando", nomeModo);
        secao(titulo);
        {
            visitadosDFS = 0;
            long antes = memVivos;
            buscaEmProfundidade(g, busca(g, "A"), comparaVerticeTexto, contaVisita);
            VERIFICA(visitadosDFS == 5, "busca em profundidade a partir de A visita A,C,D,E,F");
            VERIFICA(memVivos == antes, "busca em profundidade nao vaza mais");
            VERIFICA(existeCaminho(g, "A", "F", comparaVerticeTexto) == 1, "existeCaminho A -> F");
            VERIFICA(existeCaminho(g, "F", "A", comparaVerticeTexto) == 0, "nao existe F -> A");
            VERIFICA(memVivos == antes, "existeCaminho nao vaza mais (P9 corrigido)");
        }
        destruirGrafo(g, NULL);

        testarOperacoesCorrigidas(modo, nomeModo);
        VERIFICA(memVivos == base, "operacoes corrigidas: memoria volta ao valor inicial");

        sprintf(titulo, "%s grafo com ciclos (somente representacao)", nomeModo);
        secao(titulo);
        {
            long vivosAntes = memVivos;
            g = novoGrafo(modo);
            vertice(g, "A"); vertice(g, "B"); vertice(g, "C"); vertice(g, "E");
            VERIFICA(aresta(g, "A", "B") == GRAFO_SUCESSO, "A -> B");
            VERIFICA(aresta(g, "B", "C") == GRAFO_SUCESSO, "B -> C");
            VERIFICA(aresta(g, "C", "A") == GRAFO_SUCESSO, "C -> A fecha o ciclo A-B-C");
            VERIFICA(aresta(g, "C", "E") == GRAFO_SUCESSO, "C -> E");
            VERIFICA(aresta(g, "E", "C") == GRAFO_SUCESSO, "E -> C (ciclo do enunciado C -> E -> C)");
            VERIFICA(aresta(g, "B", "A") == GRAFO_SUCESSO, "B -> A e distinta de A -> B");
            VERIFICA(busca(g, "A")->grauEntrada == 2 && busca(g, "C")->grauEntrada == 2 &&
                     busca(g, "C")->grau == 2, "graus com ciclos");
            VERIFICA(listaIds(busca(g, "C")->listaAdjacencias, "A,E"), "sucessores(C) = A,E");
            VERIFICA(listaIds(busca(g, "C")->listaPredecessores, "B,E"), "predecessores(C) = B,E");
            VERIFICA(g->quantidadeArestas == 6 && grafoConsistente(g), "consistente");
            destruirGrafo(g, NULL);
            VERIFICA(memVivos == vivosAntes, "destruicao completa");
        }

        sprintf(titulo, "%s destruirGrafo liberando tambem os ids", nomeModo);
        secao(titulo);
        {
            long vivosAntes = memVivos;
            int i;
            idsLiberados = 0;
            g = novoGrafo(modo);
            for (i = 0; i < 6; i++) vertice(g, copiarTexto(IDS[i]));
            aresta(g, "A", "B"); aresta(g, "B", "C"); aresta(g, "A", "C");
            destruirGrafo(g, liberaId);
            VERIFICA(idsLiberados == 6, "cada id liberado exatamente uma vez");
            VERIFICA(memVivos == vivosAntes, "sem vazamento");
        }

        sprintf(titulo, "%s falha de alocacao em cada posicao possivel", nomeModo);
        secao(titulo);
        {
            long k, total, vivosAntes = memVivos;
            int sempreConsistente = 1, semVazamento = 1, criacaoNula = 1;
            memIniciarCenario(0);
            g = novoGrafo(modo);
            montarExemplo(g);
            aresta(g, "A", "C");
            destruirGrafo(g, NULL);
            total = memContador;
            for (k = 1; k <= total; k++){
                memIniciarCenario(k);
                g = novoGrafo(modo);
                if (g == NULL){
                    if (memVivos != vivosAntes) criacaoNula = 0;
                } else {
                    montarExemplo(g);          /* algumas inclusoes falham */
                    aresta(g, "A", "C");
                    if (!grafoConsistente(g)) sempreConsistente = 0;
                    destruirGrafo(g, NULL);
                }
                if (memVivos != vivosAntes) semVazamento = 0;
            }
            memIniciarCenario(0);
            printf("    cenario com %ld alocacoes; cada uma delas foi forcada a falhar\n", total);
            VERIFICA(criacaoNula, "criacao parcial do grafo desfeita sem vazamento");
            VERIFICA(sempreConsistente, "grafo consistente apos qualquer falha");
            VERIFICA(semVazamento, "nenhum vazamento em nenhum cenario de falha");
        }
    }

    secao("verificador de memoria");
    VERIFICA(memErros == 0, "nenhum free invalido ou duplicado (cada vertice liberado uma vez)");
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld, ainda vivos: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas, memVivos);
    VERIFICA(memVivos == 0, "nenhum vazamento ao final (inclusive nas operacoes herdadas)");

    memLiberarTabela();
    return resumoTestes("testeGrafo");
}
