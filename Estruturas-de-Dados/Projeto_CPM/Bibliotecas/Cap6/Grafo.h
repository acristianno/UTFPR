#ifndef GRAFO_IMPL_H
#define GRAFO_IMPL_H
/* ADAPTADO (Projeto CPM): inclui a biblioteca Hash e as novas operacoes
   1_1_criarGrafoComHash e 16_destruirGrafo.
   Fase 4: inclui a Fila do Cap4 (usada pelo Kahn) e as operacoes
   15_ordenacaoTopologica, 15_1_identificarCiclo, 15_2_liberarResultadoOrdenacao. */

/* observe que o grafo utiliza as bibliotecas Lista.h e Pilha.h*/
#include "../Cap3/Lista.h"
#include "../Cap4/Pilha.h"
#include "../Cap4/Fila.h"          /* ordenacao topologica (ADAPTADO) */

/* indice de vertices e de arestas (ADAPTADO) */
#include "../Hash/TabelaHash.h"

/* implementacao de grafo */
#include "TAD_Grafo.h"

#include "Operacoes/0_structs.h"

#include "Operacoes/1_criarGrafo.h"
#include "Operacoes/1_1_criarGrafoComHash.h"

#include "Operacoes/2_incluirVertice.h"

#include "Operacoes/3_incluirAresta.h"

#include "Operacoes/4_mostrarGrafo.h"
/*
#include "Operacoes/5_excluirVertice.h"
#include "Operacoes/6_excluirAresta.h"
*/
#include "Operacoes/7_buscaProfundidade.h"
//#include "Operacoes/8_buscaAmplitude.h"

#include "Operacoes/9_existeCaminho.h"
#include "Operacoes/10_getCaminho.h"
#include "Operacoes/11_buscarVerticesIncidentes.h"

/*
#include "Operacoes/11_existeCaminhoHamiltoniano.h"
#include "Operacoes/12_existeCaminhoEuleriano.h"
#include "Operacoes/13_subGrafo.h"
*/

#include "Operacoes/14_buscarVertice.h"

#include "Operacoes/15_ordenacaoTopologica.h"
#include "Operacoes/15_1_identificarCiclo.h"
#include "Operacoes/15_2_liberarResultadoOrdenacao.h"

#include "Operacoes/16_destruirGrafo.h"

#endif
