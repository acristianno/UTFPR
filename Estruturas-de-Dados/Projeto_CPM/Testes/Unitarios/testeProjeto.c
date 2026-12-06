/* Testes do modulo Projeto (Projeto/) - Fase 3, RF1: leitura do arquivo,
   construcao do grafo, validacao das entradas e liberacao da memoria.
   Os arquivos de entrada sao gravados pelo proprio teste (bytes exatos:
   CRLF, BOM, acentos, ultima linha sem '\n'), exceto o exemplo do
   enunciado, lido de Testes/exemplo_enunciado.txt.
   Executar a partir da pasta Projeto_CPM (como faz o Makefile). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../Projeto/Projeto.h"

#define ARQ_ENTRADA "build/tmp_testeProjeto_entrada.txt"
#define ARQ_SAIDA   "build/tmp_testeProjeto_saida.txt"
#define ARQ_EXEMPLO "Testes/exemplo_enunciado.txt"

ResultadoLeitura res;

/* ---------------- apoio ---------------- */
int gravarBytes(const char *caminho, const char *bytes, size_t n){
    FILE *f = fopen(caminho, "wb");
    if (f == NULL) return 0;
    size_t escritos = fwrite(bytes, 1, n, f);
    fclose(f);
    return escritos == n;
}

/* grava o texto e le como projeto (avisos vao para ARQ_SAIDA) */
pDProjeto carregarTexto(const char *texto){
    if (!gravarBytes(ARQ_ENTRADA, texto, strlen(texto))){
        printf("    nao foi possivel gravar %s\n", ARQ_ENTRADA);
        exit(2);
    }
    FILE *avisos = fopen(ARQ_SAIDA, "wb");
    pDProjeto p = lerProjeto(ARQ_ENTRADA, &res, avisos);
    if (avisos != NULL) fclose(avisos);
    return p;
}

/* conteudo de um arquivo pequeno (para conferir saidas e avisos) */
char conteudoArquivo[4096];
const char *lerArquivoTexto(const char *caminho){
    FILE *f = fopen(caminho, "rb");
    size_t n = 0;
    conteudoArquivo[0] = '\0';
    if (f == NULL) return conteudoArquivo;
    n = fread(conteudoArquivo, 1, sizeof conteudoArquivo - 1, f);
    conteudoArquivo[n] = '\0';
    fclose(f);
    return conteudoArquivo;
}

const char *idVertice(pVertice v){ return ((pTarefa) v->id)->id; }

/* lista de ids (na ordem) igual ao esperado, ex.: "C,D"; "" = vazia */
int listaIds(pDLista l, const char *esperado){
    char buf[1024] = "";
    pNoh a;
    for (a = l->primeiro; a != NULL; a = a->prox){
        if (strlen(buf) + strlen(idVertice((pVertice) a->info)) + 2 >= sizeof buf) return 0;
        if (buf[0] != '\0') strcat(buf, ",");
        strcat(buf, idVertice((pVertice) a->info));
    }
    return strcmp(buf, esperado) == 0;
}
int sucessores(pDProjeto p, const char *id, const char *esperado){
    pVertice v = buscarVerticeTarefa(p, id);
    return v != NULL && listaIds(v->listaAdjacencias, esperado);
}
int predecessores(pDProjeto p, const char *id, const char *esperado){
    pVertice v = buscarVerticeTarefa(p, id);
    return v != NULL && listaIds(v->listaPredecessores, esperado);
}

int ocorrencias(pDLista l, pVertice alvo){
    int n = 0;
    pNoh a;
    for (a = l->primeiro; a != NULL; a = a->prox) if (a->info == alvo) n++;
    return n;
}
/* a aresta u -> v existe exatamente uma vez (nos dois sentidos das listas) */
int temAresta(pDProjeto p, const char *u, const char *v){
    pVertice vu = buscarVerticeTarefa(p, u), vv = buscarVerticeTarefa(p, v);
    if (vu == NULL || vv == NULL) return 0;
    return ocorrencias(vu->listaAdjacencias, vv) == 1 &&
           ocorrencias(vv->listaPredecessores, vu) == 1;
}

/* invariantes do grafo do projeto (grafos pequenos) */
int projetoConsistente(pDProjeto p){
    pDGrafo g = p->grafo;
    long saida = 0, entrada = 0;
    int k = 0;
    pNoh nv, na;
    for (nv = g->listaVertices->primeiro; nv != NULL; nv = nv->prox, k++){
        pVertice u = (pVertice) nv->info;
        pTarefa  t = (pTarefa) u->id;
        if (u->indice != k) return 0;
        if (u->grau != u->listaAdjacencias->quantidade) return 0;
        if (u->grauEntrada != u->listaPredecessores->quantidade) return 0;
        if (buscarVerticeTarefa(p, t->id) != u) return 0;
        if (buscarTarefa(p, t->id) != t) return 0;
        if (t->duracao != t->duracaoOriginal || t->duracao < 0) return 0;
        saida += u->grau; entrada += u->grauEntrada;
        for (na = u->listaAdjacencias->primeiro; na != NULL; na = na->prox){
            pVertice v = (pVertice) na->info;
            if (ocorrencias(u->listaAdjacencias, v) != 1) return 0;
            if (ocorrencias(v->listaPredecessores, u) != 1) return 0;
        }
    }
    return k == quantidadeTarefas(p) && saida == quantidadeDependencias(p) &&
           entrada == quantidadeDependencias(p) &&
           g->tabelaVertices->quantidade == k &&
           g->tabelaArestas->quantidade == quantidadeDependencias(p);
}

int tarefaConfere(pDProjeto p, const char *id, const char *descricao, int duracao){
    pTarefa t = buscarTarefa(p, id);
    return t != NULL && strcmp(t->id, id) == 0 && strcmp(t->descricao, descricao) == 0 &&
           t->duracao == duracao && t->duracaoOriginal == duracao;
}

/* entrada invalida: NULL, codigo e linha esperados, mensagem, nada vivo */
void esperarErro(const char *nome, const char *texto, int codigo, int linha){
    long antes = memVivos;
    pDProjeto p = carregarTexto(texto);
    char d[160];
    snprintf(d, sizeof d, "%s: devolve NULL", nome);
    VERIFICA(p == NULL, d);
    snprintf(d, sizeof d, "%s: codigo %d (obtido %d)", nome, codigo, res.codigo);
    VERIFICA(res.codigo == codigo, d);
    snprintf(d, sizeof d, "%s: linha %d (obtida %d)", nome, linha, res.linha);
    VERIFICA(res.linha == linha, d);
    snprintf(d, sizeof d, "%s: mensagem preenchida", nome);
    VERIFICA(res.mensagem[0] != '\0', d);
    snprintf(d, sizeof d, "%s: nada fica alocado", nome);
    VERIFICA(memVivos == antes, d);
    printf("      %-28s -> %s\n", nome, res.mensagem);
    destruirProjeto(p);   /* NULL: nao faz nada */
}

/* como esperarErro, mas com bytes arbitrarios (inclusive '\0') */
void esperarErroBytes(const char *nome, const char *bytes, size_t n, int codigo, int linha){
    long antes = memVivos;
    char d[160];
    if (!gravarBytes(ARQ_ENTRADA, bytes, n)){ printf("    falha ao gravar\n"); exit(2); }
    pDProjeto p = lerProjeto(ARQ_ENTRADA, &res, NULL);
    snprintf(d, sizeof d, "%s: devolve NULL", nome);
    VERIFICA(p == NULL, d);
    snprintf(d, sizeof d, "%s: codigo %d (obtido %d)", nome, codigo, res.codigo);
    VERIFICA(res.codigo == codigo, d);
    snprintf(d, sizeof d, "%s: linha %d (obtida %d)", nome, linha, res.linha);
    VERIFICA(res.linha == linha, d);
    snprintf(d, sizeof d, "%s: nada fica alocado", nome);
    VERIFICA(memVivos == antes, d);
    printf("      %-28s -> %s\n", nome, res.mensagem);
    destruirProjeto(p);
}

const char *EXEMPLO =
    "# id ; descricao ; duracao ; dependencias (separadas por virgula)\n"
    " A ; Levantamento de requisitos ; 3 ;\n"
    " B ; Compra de equipamentos ; 2 ;\n"
    " C ; Projeto do sistema ; 4 ; A\n"
    " D ; Instalacao da rede ; 2 ; A,B\n"
    " E ; Implementacao ; 3 ; C,D\n"
    " F ; Testes e entrega ; 1 ; E\n";

/* confere o grafo do exemplo do enunciado (independe da ordem) */
void conferirGrafoExemplo(pDProjeto p, const char *nome){
    char d[160];
    snprintf(d, sizeof d, "%s: 6 tarefas e 6 dependencias", nome);
    VERIFICA(quantidadeTarefas(p) == 6 && quantidadeDependencias(p) == 6, d);
    snprintf(d, sizeof d, "%s: arestas A->C A->D B->D C->E D->E E->F", nome);
    VERIFICA(temAresta(p, "A", "C") && temAresta(p, "A", "D") && temAresta(p, "B", "D") &&
             temAresta(p, "C", "E") && temAresta(p, "D", "E") && temAresta(p, "E", "F"), d);
    snprintf(d, sizeof d, "%s: graus de saida/entrada", nome);
    pVertice a = buscarVerticeTarefa(p, "A"), b = buscarVerticeTarefa(p, "B"),
             c = buscarVerticeTarefa(p, "C"), dd = buscarVerticeTarefa(p, "D"),
             e = buscarVerticeTarefa(p, "E"), f = buscarVerticeTarefa(p, "F");
    VERIFICA(a && b && c && dd && e && f &&
             a->grau == 2 && a->grauEntrada == 0 && b->grau == 1 && b->grauEntrada == 0 &&
             c->grau == 1 && c->grauEntrada == 1 && dd->grau == 1 && dd->grauEntrada == 2 &&
             e->grau == 1 && e->grauEntrada == 2 && f->grau == 0 && f->grauEntrada == 1, d);
    snprintf(d, sizeof d, "%s: duracoes e descricoes", nome);
    VERIFICA(tarefaConfere(p, "A", "Levantamento de requisitos", 3) &&
             tarefaConfere(p, "B", "Compra de equipamentos", 2) &&
             tarefaConfere(p, "C", "Projeto do sistema", 4) &&
             tarefaConfere(p, "D", "Instalacao da rede", 2) &&
             tarefaConfere(p, "E", "Implementacao", 3) &&
             tarefaConfere(p, "F", "Testes e entrega", 1), d);
    snprintf(d, sizeof d, "%s: invariantes do grafo", nome);
    VERIFICA(projetoConsistente(p), d);
}

/* gerador pseudoaleatorio xorshift */
unsigned long long estado = 88172645463325252ULL;
unsigned long sorteio(void){
    estado ^= estado << 13; estado ^= estado >> 7; estado ^= estado << 17;
    return (unsigned long) (estado >> 1);
}

int main(void){

    long base = memVivos;
    pDProjeto p;

    printf("== testeProjeto (modulo Projeto, Fase 3) ==\n");

    /* ------------------------------------------------------------ */
    secao("exemplo do enunciado (arquivo original)");
    p = lerProjeto(ARQ_EXEMPLO, &res, NULL);
    VERIFICA(p != NULL && res.codigo == PROJETO_SUCESSO, "carregado");
    if (p != NULL){
        conferirGrafoExemplo(p, "exemplo");
        VERIFICA(sucessores(p, "A", "C,D") && sucessores(p, "B", "D") &&
                 sucessores(p, "C", "E") && sucessores(p, "D", "E") &&
                 sucessores(p, "E", "F") && sucessores(p, "F", ""), "sucessores em ordem");
        VERIFICA(predecessores(p, "A", "") && predecessores(p, "B", "") &&
                 predecessores(p, "C", "A") && predecessores(p, "D", "A,B") &&
                 predecessores(p, "E", "C,D") && predecessores(p, "F", "E"),
                 "predecessores em ordem");
        VERIFICA(buscarVerticeTarefa(p, "A")->indice == 0 &&
                 buscarVerticeTarefa(p, "F")->indice == 5, "indices na ordem do arquivo");
        VERIFICA(buscarTarefa(p, "G") == NULL && buscarTarefa(p, "a") == NULL &&
                 buscarTarefa(p, "") == NULL, "id inexistente -> NULL (diferencia maiusculas)");
        VERIFICA(res.avisos == 0 && res.linhasLidas == 7, "0 avisos, 7 linhas lidas");

        FILE *s = fopen(ARQ_SAIDA, "wb");
        mostrarProjeto(p, s);
        fclose(s);
        VERIFICA(strcmp(lerArquivoTexto(ARQ_SAIDA),
                 "Tarefa A | Duracao: 3 | Sucessores: C, D\n"
                 "Tarefa B | Duracao: 2 | Sucessores: D\n"
                 "Tarefa C | Duracao: 4 | Sucessores: E\n"
                 "Tarefa D | Duracao: 2 | Sucessores: E\n"
                 "Tarefa E | Duracao: 3 | Sucessores: F\n"
                 "Tarefa F | Duracao: 1 | Sucessores: Nenhum\n") == 0, "mostrarProjeto");
        destruirProjeto(p);
    }
    VERIFICA(memVivos == base, "destruido sem sobras");

    /* ------------------------------------------------------------ */
    secao("tarefas declaradas fora de ordem");
    p = carregarTexto(
        "F ; Testes e entrega ; 1 ; E\n"
        "E ; Implementacao ; 3 ; C,D\n"
        "D ; Instalacao da rede ; 2 ; A,B\n"
        "C ; Projeto do sistema ; 4 ; A\n"
        "B ; Compra de equipamentos ; 2 ;\n"
        "A ; Levantamento de requisitos ; 3 ;\n");
    VERIFICA(p != NULL, "carregado (dependencias declaradas depois)");
    if (p != NULL){
        conferirGrafoExemplo(p, "invertido");
        VERIFICA(buscarVerticeTarefa(p, "F")->indice == 0 &&
                 buscarVerticeTarefa(p, "A")->indice == 5, "indices seguem a declaracao");
        destruirProjeto(p);
    }
    p = carregarTexto(
        "D ; Instalacao da rede ; 2 ; A,B\n"
        "A ; Levantamento de requisitos ; 3 ;\n"
        "F ; Testes e entrega ; 1 ; E\n"
        "C ; Projeto do sistema ; 4 ; A\n"
        "E ; Implementacao ; 3 ; C,D\n"
        "B ; Compra de equipamentos ; 2 ;\n");
    VERIFICA(p != NULL, "carregado (ordem embaralhada)");
    if (p != NULL){ conferirGrafoExemplo(p, "embaralhado"); destruirProjeto(p); }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("uma unica tarefa; tarefas sem dependencias");
    p = carregarTexto("X ; Unica ; 5 ;\n");
    VERIFICA(p != NULL && quantidadeTarefas(p) == 1 && quantidadeDependencias(p) == 0,
             "1 tarefa, 0 dependencias");
    if (p != NULL){
        VERIFICA(tarefaConfere(p, "X", "Unica", 5) && sucessores(p, "X", "") &&
                 predecessores(p, "X", ""), "dados da tarefa");
        destruirProjeto(p);
    }
    p = carregarTexto("A;a;1;\nB;b;2;\nC;c;3;\nD;d;4;\n");
    VERIFICA(p != NULL && quantidadeTarefas(p) == 4 && quantidadeDependencias(p) == 0 &&
             projetoConsistente(p), "4 tarefas independentes");
    destruirProjeto(p);
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("duracoes: zero e formatos aceitos");
    p = carregarTexto("A ; zero ; 0 ;\nB ; mais ; +7 ;\nC ; zeros ; 007 ;\n"
                      "D ; menos zero ; -0 ;\nE ; maximo ; 2147483647 ; A\n");
    VERIFICA(p != NULL, "carregado");
    if (p != NULL){
        VERIFICA(tarefaConfere(p, "A", "zero", 0), "duracao 0 aceita");
        VERIFICA(tarefaConfere(p, "B", "mais", 7) && tarefaConfere(p, "C", "zeros", 7),
                 "'+7' e '007' valem 7");
        VERIFICA(tarefaConfere(p, "D", "menos zero", 0), "'-0' vale 0");
        VERIFICA(tarefaConfere(p, "E", "maximo", 2147483647), "INT_MAX aceito");
        destruirProjeto(p);
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("identificadores com varios caracteres e textos longos");
    {
        static char texto[40000];
        char idLongo[301];
        static char descLonga[20001];
        memset(idLongo, 'L', 300); idLongo[300] = '\0';
        memset(descLonga, 'd', 20000); descLonga[20000] = '\0';
        snprintf(texto, sizeof texto,
                 "T1 ; Primeira ; 1 ;\n"
                 "T100000 ; Grande ; 2 ; T1\n"
                 "Tarefa_Final-v2.0 ; Final ; 3 ; T100000,T1\n"
                 "%s ; %s ; 4 ; Tarefa_Final-v2.0\n", idLongo, descLonga);
        p = carregarTexto(texto);
        VERIFICA(p != NULL && quantidadeTarefas(p) == 4 && quantidadeDependencias(p) == 4,
                 "carregado: 4 tarefas, 4 dependencias");
        if (p != NULL){
            VERIFICA(tarefaConfere(p, "T1", "Primeira", 1) &&
                     tarefaConfere(p, "T100000", "Grande", 2), "ids T1 e T100000");
            VERIFICA(buscarTarefa(p, "T10") == NULL && buscarTarefa(p, "T1000000") == NULL,
                     "prefixos/extensoes nao confundem");
            VERIFICA(sucessores(p, "T1", "T100000,Tarefa_Final-v2.0") &&
                     predecessores(p, "Tarefa_Final-v2.0", "T100000,T1"),
                     "arestas com ids longos");
            VERIFICA(tarefaConfere(p, idLongo, descLonga, 4),
                     "id de 300 e descricao de 20000 caracteres sem truncar");
            VERIFICA(temAresta(p, "Tarefa_Final-v2.0", idLongo), "aresta para id longo");
            destruirProjeto(p);
        }
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("espacos extras, tabulacoes, comentarios e linhas vazias");
    p = carregarTexto(
        "\n"
        "   # comentario com espacos antes\n"
        "\t#comentario com tabulacao\n"
        "      \t   \n"
        "   A   ;   Levantamento de requisitos   ;   3   ;   \n"
        "\tB\t;\tCompra de equipamentos\t;\t2\t;\n"
        "\n"
        "C;Projeto do sistema;4;A\n"
        "  D ;  Instalacao da rede ; 2 ;   A   ,   B   \n"
        "# E ; comentada ; 9 ; A\n"
        " E ; Implementacao ; 3 ; C ,D\n"
        " F ; Testes e entrega ; 1 ; E\n"
        "\n\n");
    VERIFICA(p != NULL, "carregado");
    if (p != NULL){
        conferirGrafoExemplo(p, "espacos");
        VERIFICA(res.linhasLidas == 14, "14 linhas lidas");
        destruirProjeto(p);
    }
    p = carregarTexto("A ; Item #1 da lista ; 1 ;\n");
    VERIFICA(p != NULL && tarefaConfere(p, "A", "Item #1 da lista", 1),
             "'#' no meio da descricao nao e comentario");
    destruirProjeto(p);
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("arquivos LF, CRLF, sem '\\n' final e com BOM UTF-8");
    {
        const char *crlf =
            "# comentario\r\n"
            " A ; Levantamento de requisitos ; 3 ;\r\n"
            " B ; Compra de equipamentos ; 2 ;\r\n"
            "\r\n"
            " C ; Projeto do sistema ; 4 ; A\r\n"
            " D ; Instalacao da rede ; 2 ; A,B\r\n"
            " E ; Implementacao ; 3 ; C,D\r\n"
            " F ; Testes e entrega ; 1 ; E\r\n";
        p = carregarTexto(crlf);
        VERIFICA(p != NULL, "CRLF carregado");
        if (p != NULL){ conferirGrafoExemplo(p, "CRLF"); destruirProjeto(p); }

        p = carregarTexto(" A ; a ; 3 ;\r\n B ; b ; 2 ; A\r\n C ; c ; 1 ; B");
        VERIFICA(p != NULL && quantidadeTarefas(p) == 3 && temAresta(p, "B", "C") &&
                 tarefaConfere(p, "C", "c", 1), "CRLF sem quebra na ultima linha");
        destruirProjeto(p);

        p = carregarTexto("A ; a ; 3 ;\nB ; b ; 2 ; A\r\nC ; c ; 1 ; A,B\n");
        VERIFICA(p != NULL && quantidadeDependencias(p) == 3 && tarefaConfere(p, "B", "b", 2),
                 "LF e CRLF misturados");
        destruirProjeto(p);

        p = carregarTexto("\xEF\xBB\xBF" "A ; com BOM ; 3 ;\r\nB ; b ; 1 ; A\r\n");
        VERIFICA(p != NULL && tarefaConfere(p, "A", "com BOM", 3) && temAresta(p, "A", "B"),
                 "BOM UTF-8 ignorado (id 'A' sem bytes extras)");
        destruirProjeto(p);

        p = carregarTexto("\xEF\xBB\xBF# comentario apos BOM\nA ; a ; 1 ;\n");
        VERIFICA(p != NULL && quantidadeTarefas(p) == 1, "BOM seguido de comentario");
        destruirProjeto(p);
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("descricoes com acentos (UTF-8 e Latin-1 preservados)");
    p = carregarTexto(
        "A ; Instala\xC3\xA7\xC3\xA3o el\xC3\xA9trica ; 2 ;\n"       /* UTF-8 */
        "B ; Revis\xE3o t\xE9" "cnica ; 1 ; A\n"                     /* Latin-1 */
        "\xC3\x81rea ; Pr\xC3\xA9-obra ; 3 ; B\n");                   /* id UTF-8 */
    VERIFICA(p != NULL, "carregado");
    if (p != NULL){
        VERIFICA(tarefaConfere(p, "A", "Instala\xC3\xA7\xC3\xA3o el\xC3\xA9trica", 2),
                 "UTF-8 byte a byte");
        VERIFICA(tarefaConfere(p, "B", "Revis\xE3o t\xE9" "cnica", 1), "Latin-1 byte a byte");
        VERIFICA(tarefaConfere(p, "\xC3\x81rea", "Pr\xC3\xA9-obra", 3) &&
                 temAresta(p, "B", "\xC3\x81rea"), "id acentuado");
        destruirProjeto(p);
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("dependencias repetidas: ignoradas com aviso");
    p = carregarTexto("A ; a ; 1 ;\nB ; b ; 1 ;\nC ; c ; 1 ; A, B ,A\nD ; d ; 1 ; B,B,B\n");
    VERIFICA(p != NULL, "carregado");
    if (p != NULL){
        VERIFICA(quantidadeDependencias(p) == 3 && res.avisos == 3, "3 arestas, 3 avisos");
        VERIFICA(sucessores(p, "A", "C") && predecessores(p, "C", "A,B") &&
                 predecessores(p, "D", "B"), "uma aresta por par");
        VERIFICA(buscarVerticeTarefa(p, "D")->grauEntrada == 1 &&
                 buscarVerticeTarefa(p, "B")->grau == 2, "graus sem repeticao");
        VERIFICA(projetoConsistente(p), "invariantes");
        destruirProjeto(p);
        lerArquivoTexto(ARQ_SAIDA);
        VERIFICA(strstr(conteudoArquivo, "Aviso (linha 3): dependencia 'A' repetida na tarefa 'C'")
                 != NULL, "aviso com linha, dependencia e tarefa");
        printf("      aviso emitido: %.*s\n", (int) strcspn(conteudoArquivo, "\n"), conteudoArquivo);
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("ciclos e autodependencias (aceitos nesta fase)");
    p = carregarTexto("A ; a ; 1 ; C\nB ; b ; 1 ; A\nC ; c ; 1 ; B,E\nE ; e ; 1 ; C\n"
                      "X ; laco ; 2 ; X\n");
    VERIFICA(p != NULL, "carregado sem detectar ciclos");
    if (p != NULL){
        VERIFICA(quantidadeDependencias(p) == 6, "6 arestas");
        VERIFICA(temAresta(p, "C", "A") && temAresta(p, "A", "B") && temAresta(p, "B", "C") &&
                 temAresta(p, "E", "C") && temAresta(p, "C", "E"), "ciclos A->B->C->A e C->E->C");
        pVertice x = buscarVerticeTarefa(p, "X");
        VERIFICA(temAresta(p, "X", "X") && x->grau == 1 && x->grauEntrada == 1,
                 "autodependencia X->X");
        VERIFICA(projetoConsistente(p), "invariantes");
        destruirProjeto(p);
    }
    p = carregarTexto("X ; laco ; 2 ; X,X\n");
    VERIFICA(p != NULL && quantidadeDependencias(p) == 1 && res.avisos == 1,
             "autodependencia repetida: 1 aresta, 1 aviso");
    destruirProjeto(p);
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("entradas invalidas (codigo, linha, mensagem, sem sobras)");
    esperarErro("id vazio",            "A ; a ; 1 ;\n ; sem id ; 2 ;\n", PROJETO_ERRO_ID_VAZIO, 2);
    esperarErro("id com espaco",       "Tarefa A ; a ; 1 ;\n", PROJETO_ERRO_ID_INVALIDO, 1);
    esperarErro("id com virgula",      "A,B ; a ; 1 ;\n", PROJETO_ERRO_ID_INVALIDO, 1);
    esperarErro("descricao vazia",     "A ; a ; 1 ;\nB ;   ; 2 ;\n", PROJETO_ERRO_DESCRICAO_VAZIA, 2);
    esperarErro("id duplicado",        "A ; a ; 1 ;\nB ; b ; 1 ;\n\nA ; de novo ; 2 ;\n",
                PROJETO_ERRO_ID_DUPLICADO, 4);
    esperarErro("dependencia inexistente", "A ; a ; 1 ;\nB ; b ; 1 ; A,Z\nC ; c ; 1 ; B\n",
                PROJETO_ERRO_DEPENDENCIA_INEXISTENTE, 2);
    esperarErro("dependencia so difere em caixa", "A ; a ; 1 ;\nB ; b ; 1 ; a\n",
                PROJETO_ERRO_DEPENDENCIA_INEXISTENTE, 2);
    esperarErro("dependencia vazia (,,)", "A ; a ; 1 ;\nB ; b ; 1 ; A,,A\n",
                PROJETO_ERRO_DEPENDENCIA_VAZIA, 2);
    esperarErro("dependencia vazia (final)", "A ; a ; 1 ;\nB ; b ; 1 ; A,\n",
                PROJETO_ERRO_DEPENDENCIA_VAZIA, 2);
    esperarErro("duracao negativa",    "A ; a ; -3 ;\n", PROJETO_ERRO_DURACAO_NEGATIVA, 1);
    esperarErro("duracao negativa enorme", "A ; a ; -99999999999999 ;\n",
                PROJETO_ERRO_DURACAO_NEGATIVA, 1);
    esperarErro("duracao texto",       "A ; a ; tres ;\n", PROJETO_ERRO_DURACAO_INVALIDA, 1);
    esperarErro("duracao decimal",     "A ; a ; 3.5 ;\n", PROJETO_ERRO_DURACAO_INVALIDA, 1);
    esperarErro("duracao com sufixo",  "A ; a ; 3d ;\n", PROJETO_ERRO_DURACAO_INVALIDA, 1);
    esperarErro("duracao com espaco",  "A ; a ; 3 4 ;\n", PROJETO_ERRO_DURACAO_INVALIDA, 1);
    esperarErro("duracao so sinal",    "A ; a ; - ;\n", PROJETO_ERRO_DURACAO_INVALIDA, 1);
    esperarErro("duracao vazia",       "A ; a ;  ;\n", PROJETO_ERRO_DURACAO_INVALIDA, 1);
    esperarErro("duracao INT_MAX+1",   "A ; a ; 2147483648 ;\n", PROJETO_ERRO_DURACAO_EXCEDIDA, 1);
    esperarErro("duracao 20 digitos",  "A ; a ; 99999999999999999999 ;\n",
                PROJETO_ERRO_DURACAO_EXCEDIDA, 1);
    esperarErro("3 campos",            "A ; a ; 1 ;\nB ; b ; 2\n", PROJETO_ERRO_CAMPOS, 2);
    esperarErro("1 campo",             "A\n", PROJETO_ERRO_CAMPOS, 1);
    esperarErro("5 campos",            "A ; a ; 1 ; ; extra\n", PROJETO_ERRO_CAMPOS, 1);
    esperarErro("6 campos",            "A ; a ; 1 ; ; ; \n", PROJETO_ERRO_CAMPOS, 1);
    esperarErro("arquivo vazio (0 bytes)", "", PROJETO_ERRO_ARQUIVO_VAZIO, 0);
    esperarErro("so comentarios e brancos", "# a\n\n   # b\r\n \t \n", PROJETO_ERRO_ARQUIVO_VAZIO, 0);
    esperarErro("erro na ultima linha (sem \\n)", "A ; a ; 1 ;\nB ; b ; x ; A",
                PROJETO_ERRO_DURACAO_INVALIDA, 2);
    {
        long antes = memVivos;
        p = lerProjeto("Testes/nao_existe_xyz.txt", &res, NULL);
        VERIFICA(p == NULL && res.codigo == PROJETO_ERRO_ARQUIVO && res.linha == 0 &&
                 memVivos == antes, "arquivo inexistente");
        printf("      %-28s -> %s\n", "arquivo inexistente", res.mensagem);
        p = lerProjeto(ARQ_EXEMPLO, NULL, NULL);       /* resultado opcional */
        VERIFICA(p != NULL && quantidadeTarefas(p) == 6, "resultado NULL e aceito");
        destruirProjeto(p);
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("byte nulo: erro de arquivo invalido com a linha");
    {
        /* sizeof - 1: os literais abaixo contem '\0' explicitos */
        static const char meio[]    = "A ; a ; 1 ;\nB ; des\0cricao ; 2 ; A\nC ; c ; 1 ;\n";
        static const char inicio[]  = "A ; a ; 1 ;\n\0B ; b ; 2 ;\n";
        static const char primeira[]= "A ; a\0 ; 1 ;\n";
        static const char comentario[] = "# coment\0ario\nA ; a ; 1 ;\n";
        static const char final[]   = "A ; a ; 1 ;\nB ; b ; 2 ; A\n\0";
        static const char semFim[]  = "A ; a ; 1 ;\r\nB ; b ; 2 ; A\0";
        static const char dep[]     = "A ; a ; 1 ;\nB ; b ; 2 ; A\0,C\nC ; c ; 1 ;\n";
        /* "A;a;1;\n" em UTF-16LE com BOM (cada caractere ASCII seguido de 0x00) */
        static const char utf16[]   = "\xFF\xFE" "A\0;\0a\0;\0" "1\0;\0\n\0";
        esperarErroBytes("nulo no meio da linha 2", meio, sizeof meio - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 2);
        esperarErroBytes("nulo no inicio da linha 2", inicio, sizeof inicio - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 2);
        esperarErroBytes("nulo na linha 1", primeira, sizeof primeira - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 1);
        esperarErroBytes("nulo em comentario", comentario, sizeof comentario - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 1);
        esperarErroBytes("nulo apos o ultimo '\\n'", final, sizeof final - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 3);
        esperarErroBytes("nulo no fim (CRLF, sem '\\n')", semFim, sizeof semFim - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 2);
        esperarErroBytes("nulo nas dependencias", dep, sizeof dep - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 2);
        esperarErroBytes("arquivo UTF-16LE", utf16, sizeof utf16 - 1,
                         PROJETO_ERRO_ARQUIVO_INVALIDO, 1);
        /* antes da correcao, "B ; b ; 2 ; A\0,C" virava as linhas "...A" e ",C"
           e o arquivo era aceito ou rejeitado por outro motivo */
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("medicao de tempo nao interfere na leitura (D15)");
    {
        ResultadoLeitura r1;
        pDProjeto p1 = lerProjeto(ARQ_EXEMPLO, &r1, NULL);
        pDProjeto p2 = lerProjeto(ARQ_EXEMPLO, NULL, NULL);
        VERIFICA(p1 != NULL && p2 != NULL, "carrega com e sem resultado");
        VERIFICA(r1.segundosTarefas >= 0 && r1.segundosDependencias >= 0,
                 "tempos nao negativos");
        if (p1 != NULL && p2 != NULL)
            VERIFICA(quantidadeTarefas(p1) == quantidadeTarefas(p2) &&
                     quantidadeDependencias(p1) == quantidadeDependencias(p2) &&
                     projetoConsistente(p1) && projetoConsistente(p2), "mesmo projeto");
        destruirProjeto(p1);
        destruirProjeto(p2);
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("operacoes incluirTarefa / incluirDependencia");
    p = criarProjeto();
    VERIFICA(p != NULL && quantidadeTarefas(p) == 0 && quantidadeDependencias(p) == 0,
             "projeto vazio");
    if (p != NULL){
        VERIFICA(incluirTarefa(p, "A", "a", 3) == PROJETO_SUCESSO, "inclui A");
        VERIFICA(incluirTarefa(p, "A", "outra", 1) == PROJETO_ERRO_ID_DUPLICADO &&
                 tarefaConfere(p, "A", "a", 3) && quantidadeTarefas(p) == 1,
                 "A duplicada recusada; original intacta");
        VERIFICA(incluirTarefa(p, "B", "b", 0) == PROJETO_SUCESSO, "inclui B");
        {
            /* Fase 5: duracao negativa recusada (contrato de incluirTarefa) */
            long vivosAntes = memVivos;
            VERIFICA(incluirTarefa(p, "N", "negativa", -1) == PROJETO_ERRO_DURACAO_NEGATIVA &&
                     incluirTarefa(p, "M", "minima", INT_MIN) == PROJETO_ERRO_DURACAO_NEGATIVA,
                     "duracao -1 e INT_MIN: PROJETO_ERRO_DURACAO_NEGATIVA");
            VERIFICA(buscarTarefa(p, "N") == NULL && buscarTarefa(p, "M") == NULL &&
                     quantidadeTarefas(p) == 2 && tarefaConfere(p, "A", "a", 3) &&
                     tarefaConfere(p, "B", "b", 0) && projetoConsistente(p),
                     "duracao negativa: projeto inalterado");
            VERIFICA(memVivos == vivosAntes, "duracao negativa: nada alocado");
            VERIFICA(incluirTarefa(p, "N", "agora valida", 0) == PROJETO_SUCESSO &&
                     quantidadeTarefas(p) == 3, "o mesmo id com duracao 0 e aceito depois");
        }
        VERIFICA(incluirDependencia(p, "A", "B") == PROJETO_SUCESSO, "A -> B");
        VERIFICA(incluirDependencia(p, "A", "B") == PROJETO_AVISO_DEPENDENCIA_REPETIDA,
                 "A -> B repetida");
        VERIFICA(incluirDependencia(p, "Z", "B") == PROJETO_ERRO_TAREFA_INEXISTENTE &&
                 incluirDependencia(p, "A", "Z") == PROJETO_ERRO_TAREFA_INEXISTENTE,
                 "tarefa inexistente nos dois lados");
        VERIFICA(quantidadeDependencias(p) == 1 && projetoConsistente(p), "estado final");
        destruirProjeto(p);
    }
    destruirProjeto(NULL);
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("projeto gerado: 400 tarefas embaralhadas, grafo exato");
    {
        enum { N = 400 };
        static int ordem[N], preds[N][3], nPreds[N];
        static char texto[N * 64];
        size_t usado = 0;
        int i, j, k, esperadas = 0;
        for (i = 0; i < N; i++) ordem[i] = i;
        for (i = N - 1; i > 0; i--){ j = (int) (sorteio() % (unsigned long) (i + 1));
                                     k = ordem[i]; ordem[i] = ordem[j]; ordem[j] = k; }
        for (i = 0; i < N; i++){
            nPreds[i] = 0;
            for (k = 0; k < 3 && i > 0; k++){
                int u = (int) (sorteio() % (unsigned long) i), rep = 0;
                for (j = 0; j < nPreds[i]; j++) if (preds[i][j] == u) rep = 1;
                if (!rep) preds[i][nPreds[i]++] = u;
            }
            esperadas += nPreds[i];
        }
        for (i = 0; i < N; i++){
            int t = ordem[i];
            usado += snprintf(texto + usado, sizeof texto - usado, "T%d ; tarefa %d ; %d ; ",
                              t, t, t % 10);
            for (j = 0; j < nPreds[t]; j++)
                usado += snprintf(texto + usado, sizeof texto - usado, "%sT%d",
                                  j ? "," : "", preds[t][j]);
            usado += snprintf(texto + usado, sizeof texto - usado, "\n");
        }
        p = carregarTexto(texto);
        VERIFICA(p != NULL && quantidadeTarefas(p) == N &&
                 quantidadeDependencias(p) == esperadas, "quantidades");
        if (p != NULL){
            int ok = 1;
            char a[16], b[16];
            for (i = 0; i < N && ok; i++){
                snprintf(b, sizeof b, "T%d", i);
                pVertice v = buscarVerticeTarefa(p, b);
                if (v == NULL || v->grauEntrada != nPreds[i]) ok = 0;
                for (j = 0; j < nPreds[i] && ok; j++){
                    snprintf(a, sizeof a, "T%d", preds[i][j]);
                    if (!temAresta(p, a, b)) ok = 0;
                }
            }
            VERIFICA(ok, "cada dependencia gerada virou exatamente uma aresta");
            VERIFICA(projetoConsistente(p), "invariantes (nenhuma aresta extra)");
            printf("      %d tarefas, %d dependencias, %d avisos\n",
                   quantidadeTarefas(p), quantidadeDependencias(p), res.avisos);
            destruirProjeto(p);
        }
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("destruicao completa");
    {
        long aloc0 = memAlocacoes, lib0 = memLiberacoes;
        p = lerProjeto(ARQ_EXEMPLO, &res, NULL);
        long vivosCarregado = memVivos - base;
        long lib1 = memLiberacoes;
        destruirProjeto(p);
        printf("      exemplo: %ld blocos vivos apos carregar; destruirProjeto liberou %ld\n",
               vivosCarregado, memLiberacoes - lib1);
        VERIFICA(vivosCarregado > 0 && memLiberacoes - lib1 == vivosCarregado,
                 "destruirProjeto libera todos os blocos do projeto");
        VERIFICA(memAlocacoes - aloc0 == memLiberacoes - lib0 && memVivos == base,
                 "alocacoes == liberacoes");
    }

    /* ------------------------------------------------------------ */
    secao("falha de alocacao em cada posicao possivel");
    {
        const char *casos[3];
        const char *nomes[3] = {"exemplo", "linha longa + repetidas", "50 tarefas (hash cresce)"};
        static char texto50[4096];
        static char longo[2000];
        size_t u = 0;
        int c, i;
        casos[0] = EXEMPLO;
        memset(longo, 'x', 1500); longo[1500] = '\0';
        static char texto1[2200];
        snprintf(texto1, sizeof texto1, "A ; %s ; 1 ;\nB ; b ; 2 ; A,A\nC ; c ; 0 ; B,A,B\n", longo);
        casos[1] = texto1;
        u += snprintf(texto50 + u, sizeof texto50 - u, "T0 ; t ; 1 ;\n");
        for (i = 1; i < 50; i++)
            u += snprintf(texto50 + u, sizeof texto50 - u, "T%d ; t ; 1 ; T%d\n", i, i - 1);
        casos[2] = texto50;

        for (c = 0; c < 3; c++){
            int k, total, nulos = 0, sucessos = 0, errado = 0;
            memIniciarCenario(0);
            p = carregarTexto(casos[c]);
            total = (int) memContador;
            int tarefasOk = p ? quantidadeTarefas(p) : -1;
            int arestasOk = p ? quantidadeDependencias(p) : -1;
            destruirProjeto(p);
            char d[160];
            snprintf(d, sizeof d, "%s: carregado sem falhas", nomes[c]);
            VERIFICA(tarefasOk > 0, d);
            for (k = 1; k <= total; k++){
                long antes = memVivos;
                memIniciarCenario(k);
                p = carregarTexto(casos[c]);
                memIniciarCenario(0);
                if (p == NULL){
                    nulos++;
                    if (res.codigo != PROJETO_ERRO_MEMORIA) errado++;
                } else {
                    sucessos++;   /* falha tolerada (ex.: redimensionar a hash) */
                    if (quantidadeTarefas(p) != tarefasOk ||
                        quantidadeDependencias(p) != arestasOk || !projetoConsistente(p))
                        errado++;
                    destruirProjeto(p);
                }
                if (memVivos != antes) errado++;
            }
            printf("      %s: %d alocacoes; cada uma forcada a falhar -> %d erros de "
                   "memoria, %d cargas completas\n", nomes[c], total, nulos, sucessos);
            snprintf(d, sizeof d, "%s: erro de memoria limpo ou carga completa e correta", nomes[c]);
            VERIFICA(errado == 0, d);
        }
    }
    VERIFICA(memVivos == base, "sem sobras");

    /* ------------------------------------------------------------ */
    secao("verificador de memoria");
    remove(ARQ_ENTRADA);
    remove(ARQ_SAIDA);
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld, ainda vivos: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas, memVivos);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");
    VERIFICA(memErros == 0, "nenhuma liberacao invalida ou dupla");
    memLiberarTabela();

    return resumoTestes("testeProjeto");
}
