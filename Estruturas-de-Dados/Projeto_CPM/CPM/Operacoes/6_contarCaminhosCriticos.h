#ifndef CONTAR_CAMINHOS_CRITICOS_H
#define CONTAR_CAMINHOS_CRITICOS_H

/* CRIADO (Projeto CPM, Fase 6 - RF3, parte 2): contagem dos caminhos
   criticos por programacao dinamica (D52), sem enumera-los.

   ---------------------------------------------------------------------
   Aritmetica saturada (D56)
   ---------------------------------------------------------------------
   ContagemCaminhos = { quantidade, overflow }. Antes de cada soma confere-se
   a > ULLONG_MAX - b (nunca se soma para depois "descobrir" a volta a zero).
   Se a soma excederia, ou se uma parcela ja estava em overflow, o resultado
   fica { ULLONG_MAX, overflow = 1 }. Assim:
   - quantidade EXATAMENTE ULLONG_MAX -> { ULLONG_MAX, 0 } (valor exato);
   - quantidade MAIOR que ULLONG_MAX  -> { ULLONG_MAX, 1 } (so "mais de").
   O overflow e "contagioso": uma contagem intermediaria em overflow faz o
   total ficar em overflow. Isso e matematicamente correto porque, num
   ResultadoCPM coerente, todo prefixo critico se completa ate um fim
   (5_arestaCritica.h): o total e >= qualquer contagem intermediaria. */

/* --------------------------- */
void iniciarContagemCaminhos(pContagemCaminhos c){
    if (c == NULL)
        return;
    c->quantidade = 0;
    c->overflow   = 0;
}

/* destino += parcela, saturando em ULLONG_MAX com overflow = 1. O(1). */
void somarContagemCaminhos(pContagemCaminhos destino, const ContagemCaminhos *parcela){
    if (destino == NULL || parcela == NULL || destino->overflow)
        return;
    if (parcela->overflow || destino->quantidade > ULLONG_MAX - parcela->quantidade){
        destino->quantidade = ULLONG_MAX;
        destino->overflow   = 1;
        return;
    }
    destino->quantidade += parcela->quantidade;
}

/* c += 1, com a mesma saturacao (numeracao dos caminhos enumerados). O(1). */
void incrementarContagemCaminhos(pContagemCaminhos c){
    ContagemCaminhos um;
    um.quantidade = 1;
    um.overflow   = 0;
    somarContagemCaminhos(c, &um);
}

/* ---------------------------------------------------------------------
   int contarCaminhosCriticos(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                              const ResultadoCPM *cpm, pContagemCaminhos contagem)

   parcial[v] = numero de caminhos criticos que comecam num inicio critico
   e chegam a v so por arestas criticas (vetor de V ContagemCaminhos,
   indexado por vertice->indice).

       parcial[*] = 0
       para cada v na ORDEM TOPOLOGICA recebida (o Kahn nao e refeito):
           se v e inicio critico:      parcial[v] = 1
           se parcial[v] > 0:
               se v e fim critico:     total += parcial[v]
               para cada sucessor w (lista de sucessores, por ponteiro):
                   se v -> w e critica: parcial[w] += parcial[v]

   Correcao: quando v e processado, todos os predecessores de v ja foram
   processados (ordem topologica), entao parcial[v] ja esta completo antes
   de ser propagado. Cada caminho critico completo e contado exatamente uma
   vez: no seu fim, como uma das parcial[fim] combinacoes de prefixos.
   Um inicio nao tem predecessores, entao a atribuicao "= 1" nunca apaga
   uma contribuicao. Um vertice isolado critico (inicio e fim) conta 1.

   Retorno: CPM_SUCESSO (contagem preenchida), ou os erros de
   validarEntradasCaminhosCPM, ou CPM_ERRO_MEMORIA. Em erro a contagem
   fica { 0, 0 }. Nada e alterado no projeto, ordenacao ou cpm.

   Complexidade: validacao O(V + E); DP: cada vertice uma vez e cada aresta
   uma vez (na lista de sucessores da origem): O(V + E) com contadores de
   tamanho fixo. Memoria auxiliar O(V): parcial[V] (16 bytes por tarefa) e,
   durante a validacao, o vetor temporario dela. Sem recursao; nenhuma
   enumeracao; nenhuma busca por id ou por posicao em lista.
   Alocacoes: 2 (validacao e parcial), cada uma testada com falha forcada. */
int contarCaminhosCriticos(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                           const ResultadoCPM *cpm, pContagemCaminhos contagem){

    int               codigo, quantidade, i;
    pContagemCaminhos parcial;
    pNoh              suc;

    if (contagem == NULL)
        return CPM_ERRO_PARAMETRO;
    iniciarContagemCaminhos(contagem);

    codigo = validarEntradasCaminhosCPM(projeto, ordenacao, cpm);
    if (codigo != CPM_SUCESSO)
        return codigo;

    quantidade = quantidadeTarefas(projeto);
    parcial = malloc(sizeof(ContagemCaminhos) * (size_t) (quantidade > 0 ? quantidade : 1));
    if (parcial == NULL)
        return CPM_ERRO_MEMORIA;
    for (i = 0; i < quantidade; i++)
        iniciarContagemCaminhos(&parcial[i]);

    for (i = 0; i < quantidade; i++){
        pVertice          v  = ordenacao->ordem[i];
        pContagemCaminhos pv = &parcial[v->indice];

        if (inicioCaminhoCritico(cpm, v) == 1){
            pv->quantidade = 1;
            pv->overflow   = 0;
        }
        if (pv->quantidade == 0 && !pv->overflow)
            continue;                         /* nenhum prefixo critico chega a v */

        if (fimCaminhoCritico(cpm, v) == 1)
            somarContagemCaminhos(contagem, pv);

        for (suc = v->listaAdjacencias->primeiro; suc != NULL; suc = suc->prox){
            pVertice w = (pVertice) suc->info;
            if (arestaCritica(cpm, v, w) == 1)
                somarContagemCaminhos(&parcial[w->indice], pv);
        }
    }

    free(parcial);
    return CPM_SUCESSO;
}

#endif
