#ifndef PROJETO_H
#define PROJETO_H
/* CRIADO (Projeto CPM, Fase 3): agregador do modulo Projeto (tarefas,
   leitura do arquivo e grafo de dependencias). Header-only, como as
   bibliotecas: inclua apenas este arquivo. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>
#include <time.h>

/* o projeto usa o grafo (que ja inclui Lista, Pilha e TabelaHash) */
#include "../Bibliotecas/Cap6/Grafo.h"

#include "TAD_Projeto.h"

#include "Operacoes/0_struct_Tarefa.h"
#include "Operacoes/0_struct_Projeto.h"

#include "Operacoes/1_criarProjeto.h"

#include "Operacoes/2_incluirTarefa.h"

#include "Operacoes/3_incluirDependencia.h"

#include "Operacoes/4_1_textoLeitura.h"
#include "Operacoes/4_lerProjeto.h"

#include "Operacoes/5_buscarTarefa.h"

#include "Operacoes/6_mostrarProjeto.h"

#include "Operacoes/7_destruirProjeto.h"

/* Fase 4: ids das tarefas de uma ordem topologica ou de um ciclo */
#include "Operacoes/8_mostrarSequenciaTarefas.h"

#endif
