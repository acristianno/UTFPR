/* ADAPTADO (Projeto CPM): acrescentado include guard (o arquivo era incluido
   duas vezes via Grafo.h e Pilha.h); incluidos <stdio.h> e <stdlib.h>, pois as
   operacoes usam printf/malloc/free; incluidas as operacoes 6_1 e 6_2. */
#ifndef LISTA_H
#define LISTA_H

#include <stdio.h>
#include <stdlib.h>

#include "TAD_ListaLinear.h"

#include "Operacoes/0_structs.h"

#include "Operacoes/1_criarLista.h"
#include "Operacoes/1_1_criarListaComTamanho.h"

#include "Operacoes/2_incluirInfo.h"
#include "Operacoes/2_1_incluirInfoInicio.h"
#include "Operacoes/2_2_incluirInfoMeio.h"
#include "Operacoes/2_3_incluirInfoOrdenada.h"

#include "Operacoes/3_excluirInfo.h"
#include "Operacoes/3_1_excluirInfoPos.h"

#include "Operacoes/4_contemInfo.h"

#include "Operacoes/5_imprimirLista.h"

#include "Operacoes/6_destruirLista.h"
#include "Operacoes/6_1_destruirListaNormal.h"
#include "Operacoes/6_2_destruirListaInfo.h"

#include "Operacoes/7_duplicarLista.h"

#include "Operacoes/8_dividirLista.h"

#include "Operacoes/13_unirListas.h"

#include "Operacoes/9_buscarNohInfo.h"

#include "Operacoes/10_buscarInfoPos.h"

#endif /* LISTA_H */
