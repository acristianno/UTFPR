#ifndef ARESTA_CRITICA_H
#define ARESTA_CRITICA_H

/* CRIADO (Projeto CPM, Fase 6 - RF3, parte 2): predicados dos caminhos
   criticos, todos O(1) e por vertice->indice (nenhuma busca por id).

   Definicoes (D49), com d = duracao atual e T = duracao total:
   - aresta critica u -> v (aresta EXISTENTE):
         folga(u) == 0  e  folga(v) == 0  e  EF(u) == ES(v)
     A ultima condicao (continuidade temporal) e indispensavel: duas tarefas
     criticas podem estar ligadas por uma aresta que nao e critica, p. ex.
     A(1) -> C(1), A(1) -> B(5) -> C: A e C sao criticas, mas EF(A) = 1 e
     ES(C) = 6, entao A -> C nao pertence a nenhum caminho critico;
   - inicio de caminho critico: SEM predecessores no grafo, folga 0 e ES 0.
     "ES == 0" sozinho nao basta: com duracao zero, A(0) -> B da a B ES 0,
     mas B nao e inicio (tem predecessor);
   - fim de caminho critico: SEM sucessores no grafo, folga 0 e EF == T.
     "EF == T" sozinho nao basta: com duracao zero, X -> Z(0) da a X EF == T,
     mas X nao e fim (tem sucessor).
   Caminho critico completo = inicio -> ... -> fim so por arestas criticas.
   Pela continuidade, ES(inicio) = 0, EF(u) = ES(v) em cada aresta e
   EF(fim) = T: a soma das duracoes do caminho e exatamente T.
   Sem vertices artificiais (D37): varios inicios e fins sao naturais.

   Propriedades usadas pela enumeracao (valem para um ResultadoCPM coerente):
   - toda tarefa critica v com sucessores tem ao menos uma aresta critica de
     saida: LF(v) = min LS(w) = EF(v), logo existe w com LS(w) = EF(v) <=
     ES(w) <= LS(w), isto e, w critica e ES(w) = EF(v);
   - toda tarefa critica sem sucessores tem LF = T = EF, logo e um fim.
   Portanto, a partir de um inicio, seguir arestas criticas SEMPRE termina
   num fim (nenhum ramo morto). */

/* --------------------------- */
/* PRE-CONDICAO: origem -> destino e uma aresta existente do grafo do
   projeto do calculo (nao e conferido aqui). 1 = critica, 0 = nao,
   CPM_ERRO_PARAMETRO = cpm vazio, vertice NULL ou indice fora do resultado. */
int arestaCritica(const ResultadoCPM *cpm, pVertice origem, pVertice destino){
    const TemposTarefa *tu = buscarTemposVertice(cpm, origem);
    const TemposTarefa *tv = buscarTemposVertice(cpm, destino);
    if (tu == NULL || tv == NULL)
        return CPM_ERRO_PARAMETRO;
    return tu->folga == 0 && tv->folga == 0 && tu->EF == tv->ES;
}

/* --------------------------- */
int inicioCaminhoCritico(const ResultadoCPM *cpm, pVertice vertice){
    const TemposTarefa *t = buscarTemposVertice(cpm, vertice);
    if (t == NULL)
        return CPM_ERRO_PARAMETRO;
    return vertice->grauEntrada == 0 && t->folga == 0 && t->ES == 0;
}

/* --------------------------- */
int fimCaminhoCritico(const ResultadoCPM *cpm, pVertice vertice){
    const TemposTarefa *t = buscarTemposVertice(cpm, vertice);
    if (t == NULL)
        return CPM_ERRO_PARAMETRO;
    return vertice->grau == 0 && t->folga == 0 && t->EF == cpm->duracaoTotal;
}

#endif
