#ifndef SIMULACAO_H
#define SIMULACAO_H
/* CRIADO (Projeto CPM, Fase 8): agregador do modulo Simulacao (RF6).
   Header-only, como os demais modulos: inclua apenas este arquivo (ele traz
   o CPM, o Projeto e o grafo). Codigo em LF, ASCII.

   Responsabilidades (D81):
   - Bibliotecas : estruturas e algoritmos genericos (Kahn incluso);
   - Projeto     : tarefas (duracao original e atual), dependencias, leitura;
   - CPM         : calculo, contagem e enumeracao dos caminhos criticos;
   - Relatorio   : apresentacao do planejamento (RF4, RF5);
   - Simulacao   : atraso temporario de UMA tarefa, recalculo pelo CPM
                   existente, comparacao antes/depois e restauracao (RF6);
   - ProjetoApp  : coordena as operacoes. */

#include <limits.h>
#include <string.h>

#include "../CPM/CPM.h"

#include "TAD_Simulacao.h"

#include "Operacoes/0_structs.h"

#include "Operacoes/1_1_validarSimulacao.h"
#include "Operacoes/1_simularAtraso.h"

#include "Operacoes/2_compararCaminhosCriticos.h"

#include "Operacoes/3_compararTarefasCriticas.h"

#include "Operacoes/4_mostrarSimulacao.h"

#include "Operacoes/5_liberarResultadoSimulacao.h"

#endif
