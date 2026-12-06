#ifndef COMPARAR_CAMINHOS_CRITICOS_H
#define COMPARAR_CAMINHOS_CRITICOS_H

/* CRIADO (Projeto CPM, Fase 8 - RF6): comparacao EXATA dos conjuntos de
   caminhos criticos de dois ResultadoCPM do MESMO projeto (D89, D90).

   int compararCaminhosCriticos(pDProjeto projeto, const ResultadoCPM *antes,
                                const ResultadoCPM *depois)

   Retorno: 1 = os conjuntos de caminhos criticos sao DIFERENTES;
            0 = sao IGUAIS;
            SIMULACAO_ERRO_PARAMETRO = ponteiro NULL, resultado vazio ou com
            quantidade de tarefas diferente de V.
   Pre-condicao (nao conferivel, D63): os dois resultados foram produzidos
   por calcularCPM sobre ESTE projeto (mesmo DAG; as duracoes podem diferir).
   NAO depende das duracoes ativas: so le os vetores de tempos e o grafo.

   ---------------------------------------------------------------------
   Por que quantidades nao bastam
   ---------------------------------------------------------------------
   Mesmo numero de caminhos com conjuntos diferentes (exemplo do PDF, D +3:
   {A-C-E-F} -> {A-D-E-F}); mesmas tarefas criticas com arestas criticas
   diferentes (A(1)->B(0)->C(1) e A->C: com B = 0 os caminhos sao {A-B-C,
   A-C}; com B = 1, so {A-B-C}); duas contagens saturadas (> ULLONG_MAX) nao
   dizem nada sobre igualdade. Por isso comparam-se os ELEMENTOS que definem
   os caminhos, nao numeros derivados deles.

   ---------------------------------------------------------------------
   Prova (num DAG com ResultadoCPM correto; definicoes de 5_arestaCritica.h)
   ---------------------------------------------------------------------
   Seja C(R) o conjunto de caminhos criticos completos de R: sequencias
   v0 -> ... -> vk em que v0 e inicio, vk e fim e cada vi -> vi+1 e aresta
   critica. Por definicao, C(R) e funcao apenas de I(R) (inicios), F(R)
   (fins) e A(R) (arestas criticas). Logo:
     (a) I, F e A iguais  =>  C(antes) == C(depois).
   Para a reciproca, basta que todo inicio, todo fim e toda aresta critica
   pertencam a pelo menos um caminho de C(R):
     - para frente (ja provado na Fase 6): toda tarefa critica com
       sucessores tem uma aresta critica de saida (LF(v) = min LS(w) =
       EF(v)), e toda critica sem sucessores e fim (EF = LF = T);
     - para tras: toda tarefa critica u com predecessores tem um
       predecessor p com EF(p) = ES(u) (ES(u) = max EF(p)); como
       EF(p) <= LF(p) <= LS(u) = ES(u) = EF(p), vale LF(p) = EF(p): p e
       critica e p -> u e aresta critica. Uma critica sem predecessores tem
       ES = 0 (passada de ida sem predecessores): e inicio.
     Num DAG finito, os dois percursos terminam: toda tarefa critica (e,
     portanto, toda aresta critica, cujas pontas sao criticas) esta num
     caminho completo de C(R). Entao:
     (b) se um vertice e inicio em antes e nao em depois, o caminho de
         C(antes) que comeca nele nao esta em C(depois) (que so tem caminhos
         comecando em inicios de depois). O mesmo para fins (ultimo vertice)
         e para arestas criticas (o caminho de C(antes) que usa a aresta nao
         pode estar em C(depois)). Simetrico trocando antes e depois.
   De (a) e (b): C(antes) == C(depois)  <=>  I, F e A iguais.
   O estado "critica" de cada tarefa tambem e comparado (exigido no
   enunciado da fase; e redundante: pelas propriedades acima, critica <=>
   pertence a algum caminho de C(R)).

   Casos particulares, cobertos pelas mesmas definicoes:
   - duracao zero: inicio/fim usam o GRAU (sem predecessores/sucessores),
     nao so ES == 0 / EF == T; a aresta exige EF(u) == ES(v);
   - tarefa isolada critica: inicio e fim ao mesmo tempo (caminho de 1
     tarefa); deixar de ser critica muda I e F;
   - componentes desconectados: cada componente tem seus inicios/fins; a
     comparacao percorre TODOS os vertices e arestas;
   - T == 0: todas as tarefas sao criticas e todas as arestas tambem.

   Complexidade: cada vertice uma vez (3 predicados O(1)) e cada aresta uma
   vez, na lista de sucessores da origem (arestaCritica O(1), pre-condicao
   "aresta existe" garantida pelo percurso): O(V + E). Para no primeiro
   elemento diferente (pior caso, conjuntos iguais: percorre tudo). Memoria
   adicional O(1). Nenhuma enumeracao, nenhum caminho guardado, nenhum grafo
   critico construido, nenhum hash probabilistico. Sem recursao. */
int compararCaminhosCriticos(pDProjeto projeto, const ResultadoCPM *antes, const ResultadoCPM *depois){

    pNoh nv, na;
    int  V;

    if (projeto == NULL || antes == NULL || depois == NULL ||
        antes->tempos == NULL || depois->tempos == NULL)
        return SIMULACAO_ERRO_PARAMETRO;
    V = quantidadeTarefas(projeto);
    if (antes->quantidadeTarefas != V || depois->quantidadeTarefas != V)
        return SIMULACAO_ERRO_PARAMETRO;

    for (nv = projeto->grafo->listaVertices->primeiro; nv != NULL; nv = nv->prox){
        pVertice u = (pVertice) nv->info;

        if (verticeCritico(antes, u)        != verticeCritico(depois, u)        ||
            inicioCaminhoCritico(antes, u)  != inicioCaminhoCritico(depois, u)  ||
            fimCaminhoCritico(antes, u)     != fimCaminhoCritico(depois, u))
            return 1;

        for (na = u->listaAdjacencias->primeiro; na != NULL; na = na->prox){
            pVertice w = (pVertice) na->info;
            if (arestaCritica(antes, u, w) != arestaCritica(depois, u, w))
                return 1;
        }
    }
    return 0;
}

#endif
