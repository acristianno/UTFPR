#ifndef CPM_H
#define CPM_H
/* CRIADO (Projeto CPM, Fase 5): agregador do modulo CPM (RF3, parte 1).
   Header-only, como as bibliotecas e o modulo Projeto: inclua apenas este
   arquivo (ele ja traz o modulo Projeto e, por ele, o grafo).

   O CPM fica FORA da biblioteca de grafo (D31): a biblioteca fornece a
   ordenacao topologica (Kahn) e nao conhece tarefas, duracoes nem tempos.
   Fase 6 (RF3, parte 2): operacoes 5_ a 8_ - arestas criticas, contagem
   (programacao dinamica, com overflow controlado) e enumeracao (DFS
   iterativa) de TODOS os caminhos criticos. */

#include <limits.h>

#include "../Projeto/Projeto.h"

#include "TAD_CPM.h"

#include "Operacoes/0_structs.h"

#include "Operacoes/1_calcularCPM.h"
#include "Operacoes/1_1_validarOrdenacaoCPM.h"
#include "Operacoes/1_2_calcularIdaCPM.h"
#include "Operacoes/1_3_calcularVoltaCPM.h"
#include "Operacoes/1_4_calcularFolgasCPM.h"

#include "Operacoes/2_buscarTemposTarefa.h"

#include "Operacoes/3_liberarResultadoCPM.h"

#include "Operacoes/4_mostrarTabelaCPM.h"

/* Fase 6: caminhos criticos (RF3, parte 2) */
#include "Operacoes/5_arestaCritica.h"
#include "Operacoes/5_1_validarEntradasCaminhosCPM.h"

#include "Operacoes/6_contarCaminhosCriticos.h"

#include "Operacoes/7_enumerarCaminhosCriticos.h"

#include "Operacoes/8_mostrarCaminhosCriticos.h"

#endif
