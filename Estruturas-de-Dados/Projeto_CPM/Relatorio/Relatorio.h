#ifndef RELATORIO_H
#define RELATORIO_H
/* CRIADO (Projeto CPM, Fase 7): agregador do modulo Relatorio (RF4 e RF5).
   Header-only, como os demais modulos: inclua apenas este arquivo (ele traz
   o CPM, o Projeto, o grafo e o Heap). Codigo em LF, ASCII.

   Responsabilidades (D67):
   - Bibliotecas : estruturas e algoritmos genericos (inclusive o Heap);
   - Projeto     : tarefas, dependencias e leitura;
   - CPM         : calculos e caminhos criticos;
   - Relatorio   : ordenacao para apresentacao e geracao das saidas
                   (tabela, Gantt em texto, HTML com Gantt em SVG);
   - ProjetoApp  : coordena as operacoes. */

#include "../CPM/CPM.h"
#include "../Bibliotecas/Heap/Heap.h"

#include "TAD_Relatorio.h"

#include "Operacoes/0_structs.h"

#include "Operacoes/1_ordenarTarefasES.h"

#include "Operacoes/2_mostrarRelatorio.h"

#include "Operacoes/3_1_escalarTempoRelatorio.h"
#include "Operacoes/3_mostrarGanttTexto.h"

#include "Operacoes/4_2_escapeHTML.h"
#include "Operacoes/4_1_gerarGanttSVG.h"
#include "Operacoes/4_gerarRelatorioHTML.h"

#include "Operacoes/5_gravarRelatorioHTML.h"

#endif
