#ifndef STRUCTS_GRAFO_H
#define STRUCTS_GRAFO_H

/* ADAPTADO (Projeto CPM): novos campos no descritor e no vertice; nova
   struct aresta. Nenhuma informacao especifica do CPM: o grafo continua
   generico (o id do vertice e um void*).

   Propriedade dos ponteiros:
   - listaVertices   : DONA dos vertices (cada vertice e liberado uma vez,
                       por destruirGrafo, a partir desta lista);
   - tabelaVertices  : so referencias aos mesmos vertices (indice por id);
   - tabelaArestas   : DONA das structs Aresta (pares origem/destino);
   - listaAdjacencias / listaPredecessores : so referencias a vertices;
   - vertice->id     : pertence a quem usa o grafo (destruirGrafo so o libera
                       se receber uma FuncaoLiberacao). */

struct dGrafo{

   pDLista       listaVertices;      /* vertices em ordem de inclusao */
   pDTabelaHash  tabelaVertices;     /* NULL = busca sequencial (original) */
   pDTabelaHash  tabelaArestas;      /* NULL = arestas repetidas detectadas
                                        percorrendo a menor das duas listas */
   int           quantidadeArestas;

};

struct vertice{
   void          *id; // id
   /* grau: no original, "o grau pode ser obtido do descritor da lista de
      adjacencias", ou seja, e o numero de adjacencias. Como o grafo e
      dirigido, isso e o GRAU DE SAIDA. Semantica preservada e agora o campo
      e mantido atualizado por incluirAresta (== listaAdjacencias->quantidade). */
   int            grau;
   int            grauEntrada;        /* == listaPredecessores->quantidade */
   int            indice;             /* 0..V-1, ordem de inclusao; estavel
                                         (nao ha exclusao de vertices) */
   pDLista        listaAdjacencias;   /* SUCESSORES:    u -> v  guarda v em u */
   pDLista        listaPredecessores; /* PREDECESSORES: u -> v  guarda u em v */
};

/* chave da tabela de arestas: identifica a aresta origem -> destino */
struct aresta{
   pVertice origem;
   pVertice destino;
};

/* CRIADO (Projeto CPM, Fase 4): resultado de ordenacaoTopologica.
   - ordem : vetor DONO (do resultado) de ponteiros para vertices DO GRAFO;
             retorno GRAFO_SUCESSO: os quantidadeVertices vertices em ordem
             topologica; GRAFO_CICLO: ordem PARCIAL (quantidadeOrdenada <
             quantidadeVertices), valida para os vertices processados;
   - ciclo : vetor DONO; so no retorno GRAFO_CICLO: quantidadeCiclo posicoes,
             primeiro == ultimo (ex.: C, E, C), cada par consecutivo e uma aresta;
   - em qualquer erro: ponteiros NULL e quantidades 0.
   Os vertices nao sao do resultado: liberarResultadoOrdenacao so libera os
   vetores, e os ponteiros so valem enquanto o grafo existir. */
struct resultadoOrdenacao{
   pVertice *ordem;
   int       quantidadeOrdenada;
   int       quantidadeVertices;     /* V do grafo no momento da ordenacao */
   pVertice *ciclo;
   int       quantidadeCiclo;        /* inclui o vertice repetido no fim */
};

#endif
