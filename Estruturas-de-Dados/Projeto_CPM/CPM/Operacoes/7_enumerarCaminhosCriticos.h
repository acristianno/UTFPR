#ifndef ENUMERAR_CAMINHOS_CRITICOS_H
#define ENUMERAR_CAMINHOS_CRITICOS_H

/* CRIADO (Projeto CPM, Fase 6 - RF3, parte 2): enumeracao de TODOS os
   caminhos criticos por busca em profundidade ITERATIVA (D50), sem limite
   de quantidade (D57) e sem guardar os caminhos (D54).

   int enumerarCaminhosCriticos(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                                const ResultadoCPM *cpm, ProcessarCaminho processar,
                                void *contexto, pContagemCaminhos processados)

   Estrutura (D51 - pilha em vetor, ver justificativa abaixo):
   - quadros[0..V-1] : pilha da DFS; quadros[p] = { vertice, proximo, expandiu },
                       "proximo" = proximo noh ainda nao examinado da lista de
                       sucessores (retomar um quadro e O(1), sem buscar posicao);
   - caminho[0..V-1] : o caminho atual (caminho[p] == quadros[p].vertice),
                       entregue a "processar". Ao descer, so caminho[topo] e
                       escrito: o caminho nunca e copiado.
   Um caminho simples num DAG tem no maximo V vertices, entao V quadros
   bastam (conferido: se faltasse espaco, o resultado seria incoerente).

   Algoritmo:
     para cada vertice s da listaVertices (ordem de declaracao):
         se s nao e inicio critico: proximo s
         empilha s
         enquanto a pilha nao estiver vazia:
             q = topo
             se q.vertice nao tem sucessores:        (fim do ramo)
                 se e fim critico: entrega caminho[0..topo] a "processar"
                 senao: resultado incoerente
                 desempilha; continua
             avanca q.proximo ate a proxima aresta CRITICA q.vertice -> w
             se nao ha mais: desempilha (volta ao ultimo ponto de ramificacao)
             senao: empilha w (q.proximo ja aponta para o sucessor seguinte)
   Nao ha conjunto de "visitados": um vertice pode (e deve) aparecer em
   varios caminhos. O grafo e aciclico (garantido pela validacao), entao
   nenhum caminho repete vertice e a busca termina. Como todo prefixo
   critico se completa (5_arestaCritica.h), nao ha ramos mortos: cada
   vertice empilhado pertence a pelo menos um caminho entregue. Cada caminho
   critico completo e produzido exatamente uma vez (a DFS percorre a arvore
   dos prefixos, e prefixos diferentes nunca se fundem).
   Ordem de saida: inicios na ordem de declaracao; ramos na ordem das
   listas de sucessores (ordem de inclusao das dependencias). Sem ordenar.

   Funcao de processamento (D55): chamada com (caminho, tamanho, contexto).
   O vetor e REUTILIZADO: so vale durante a chamada. CPM_CAMINHO_CONTINUAR
   segue; CPM_CAMINHO_INTERROMPER para com CPM_ENUMERACAO_INTERROMPIDA;
   qualquer outro valor para com CPM_ERRO_PROCESSAMENTO. Interrupcao e erro
   NUNCA devolvem CPM_SUCESSO.

   processados (pode ser NULL): quantos caminhos foram entregues a funcao
   (inclusive o ultimo, que interrompeu ou falhou), com saturacao e
   overflow como na contagem (D56).

   Retornos: CPM_SUCESSO (enumeracao completa), CPM_ENUMERACAO_INTERROMPIDA,
   CPM_ERRO_PROCESSAMENTO, CPM_ERRO_PARAMETRO (processar NULL), os erros de
   validarEntradasCaminhosCPM, CPM_ERRO_MEMORIA (sempre ANTES do primeiro
   caminho: toda a memoria e reservada no inicio) e
   CPM_ERRO_RESULTADO_INCOMPATIVEL se, durante a busca, os tempos se
   mostrarem incoerentes (tarefa critica com sucessores e sem aresta
   critica de saida, ou ramo critico terminando fora de um fim critico).
   Em todos os retornos os dois vetores sao liberados. Nada e alterado.

   Por que uma pilha em vetor e nao a Pilha do Cap4 (D51):
   - a Pilha do professor guarda void* numa lista encadeada: cada empilhar
     faz um malloc e cada desempilhar um free. A DFS empilha um vertice por
     prefixo de caminho (ate a soma dos comprimentos dos caminhos), entao
     seriam milhoes de alocacoes nos casos com muitos caminhos, e uma falta
     de memoria poderia ocorrer NO MEIO da enumeracao, com caminhos ja
     entregues (saida parcial);
   - a Pilha nao tem "consultar o topo": avancar o ponteiro "proximo" do
     quadro do topo exigiria desempilhar e empilhar de novo;
   - o vetor "caminho" e necessario de qualquer forma (a funcao de
     processamento recebe o caminho contiguo); a profundidade maxima e V.
   Com vetores, a enumeracao faz exatamente 2 alocacoes (+1 da validacao),
   todas antes do primeiro caminho. Medicao comparativa com a Pilha do Cap4
   em Ferramentas/desempenhoCaminhosCriticos.c.

   Complexidade:
   - validacao O(V + E); busca dos inicios O(V);
   - cada no da arvore da DFS (prefixo de caminho critico) e empilhado uma
     vez, e a lista de sucessores do seu vertice e percorrida uma vez,
     INCLUSIVE as arestas NAO criticas. Se um vertice aparece em k prefixos,
     sua lista e percorrida k vezes. Tempo: O(V + E + soma, sobre os
     prefixos, de (1 + grau de saida)) <= O(V + E + P * (L + soma dos graus
     do caminho)), com P caminhos de ate L vertices, mais o custo da
     funcao de processamento (imprimir: O(P * L));
   - NAO e O(V + E): P pode ser exponencial (k ramificacoes binarias
     sucessivas -> 2^k caminhos). A saida tem tamanho proporcional a P * L,
     que e um piso para qualquer enumeracao explicita;
   - memoria auxiliar O(V): quadros[V] e caminho[V] (+ o vetor temporario
     da validacao). Pilha de execucao O(1): sem recursao. */
int enumerarCaminhosCriticos(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                             const ResultadoCPM *cpm, ProcessarCaminho processar,
                             void *contexto, pContagemCaminhos processados){

    int              codigo, quantidade, topo, retorno;
    ContagemCaminhos entregues;
    pQuadroDFS       quadros;
    pVertice        *caminho;
    pNoh             atual;

    iniciarContagemCaminhos(&entregues);
    iniciarContagemCaminhos(processados);
    if (processar == NULL)
        return CPM_ERRO_PARAMETRO;

    codigo = validarEntradasCaminhosCPM(projeto, ordenacao, cpm);
    if (codigo != CPM_SUCESSO)
        return codigo;

    quantidade = quantidadeTarefas(projeto);
    quadros = malloc(sizeof(QuadroDFS) * (size_t) (quantidade > 0 ? quantidade : 1));
    caminho = malloc(sizeof(pVertice)  * (size_t) (quantidade > 0 ? quantidade : 1));
    if (quadros == NULL || caminho == NULL){
        free(quadros);
        free(caminho);
        return CPM_ERRO_MEMORIA;
    }

    for (atual = projeto->grafo->listaVertices->primeiro;
         atual != NULL && codigo == CPM_SUCESSO; atual = atual->prox){

        pVertice inicio = (pVertice) atual->info;
        if (inicioCaminhoCritico(cpm, inicio) != 1)
            continue;

        quadros[0].vertice  = inicio;
        quadros[0].proximo  = inicio->listaAdjacencias->primeiro;
        quadros[0].expandiu = 0;
        caminho[0] = inicio;
        topo = 1;

        while (topo > 0 && codigo == CPM_SUCESSO){
            pQuadroDFS q = &quadros[topo - 1];
            pVertice   w;

            /* sem sucessores: o ramo termina aqui */
            if (q->vertice->grau == 0){
                if (fimCaminhoCritico(cpm, q->vertice) != 1)
                    codigo = CPM_ERRO_RESULTADO_INCOMPATIVEL;
                else {
                    incrementarContagemCaminhos(&entregues);
                    retorno = processar((pVertice const *) caminho, topo, contexto);
                    if (retorno == CPM_CAMINHO_INTERROMPER)
                        codigo = CPM_ENUMERACAO_INTERROMPIDA;
                    else if (retorno != CPM_CAMINHO_CONTINUAR)
                        codigo = CPM_ERRO_PROCESSAMENTO;
                }
                topo--;
                continue;
            }

            /* proxima aresta critica a partir do ponto em que o quadro parou */
            while (q->proximo != NULL && arestaCritica(cpm, q->vertice, (pVertice) q->proximo->info) != 1)
                q->proximo = q->proximo->prox;

            if (q->proximo == NULL){
                if (!q->expandiu)                 /* critica, com sucessores, sem saida critica */
                    codigo = CPM_ERRO_RESULTADO_INCOMPATIVEL;
                topo--;                           /* volta ao ultimo ponto de ramificacao */
                continue;
            }

            w = (pVertice) q->proximo->info;
            q->proximo  = q->proximo->prox;       /* o proximo irmao, para quando voltar */
            q->expandiu = 1;
            if (topo >= quantidade){              /* impossivel num DAG (caminho > V) */
                codigo = CPM_ERRO_RESULTADO_INCOMPATIVEL;
                break;
            }
            quadros[topo].vertice  = w;
            quadros[topo].proximo  = w->listaAdjacencias->primeiro;
            quadros[topo].expandiu = 0;
            caminho[topo] = w;
            topo++;
        }
    }

    free(quadros);
    free(caminho);
    if (processados != NULL)
        *processados = entregues;
    return codigo;
}

#endif
