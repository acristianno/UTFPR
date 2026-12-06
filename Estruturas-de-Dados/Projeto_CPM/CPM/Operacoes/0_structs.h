#ifndef STRUCTS_CPM_H
#define STRUCTS_CPM_H

/* CRIADO (Projeto CPM, Fase 5).

   Tempos de uma tarefa (formulas do PDF; d = duracao ATUAL da tarefa):
     ES    = max{ EF(u) : u -> v }, ou 0 sem predecessores
     EF    = ES + d
     LF    = min{ LS(w) : v -> w }, ou a duracao total sem sucessores
     LS    = LF - d
     folga = LS - ES   (== LF - EF);  critica <=> folga == 0
   Nao ha campo "critica": seria redundante com a folga (D36). */
struct temposTarefa{
    long long ES;
    long long EF;
    long long LS;
    long long LF;
    long long folga;
};

/* Resultado de calcularCPM (declarado por quem chama).
   - tempos            : vetor DONO, indexado por vertice->indice (D32);
                         tempos[v->indice] sao os tempos do vertice v;
   - quantidadeTarefas : V do projeto no momento do calculo (tamanho do vetor);
   - duracaoTotal      : maior EF (0 se o projeto nao tem tarefas).
   Vazio (antes do calculo, em erro ou depois de liberar): NULL, 0, 0.
   Nenhuma copia de ids, descricoes, tarefas ou dependencias: o resultado so
   guarda numeros e e consultado pelo indice do vertice. */
struct resultadoCPM{
    pTemposTarefa tempos;
    int           quantidadeTarefas;
    long long     duracaoTotal;
};

/* CRIADO (Projeto CPM, Fase 6): quantidade de caminhos criticos (D56).
   - overflow == 0: "quantidade" e o valor EXATO (inclusive ULLONG_MAX);
   - overflow == 1: a quantidade real e MAIOR que ULLONG_MAX; "quantidade"
                    fica saturada em ULLONG_MAX e NAO deve ser apresentada
                    como valor exato.
   Declarada por quem chama; nao aloca nada. */
struct contagemCaminhos{
    unsigned long long quantidade;
    int                overflow;
};

/* CRIADO (Projeto CPM, Fase 6): um quadro da DFS iterativa (7_).
   - vertice  : vertice desta profundidade do caminho atual;
   - proximo  : proximo noh da lista de SUCESSORES de "vertice" ainda nao
                examinado (NULL = todos examinados). Guardar o noh evita
                buscar de novo por posicao na lista ao voltar a este quadro;
   - expandiu : 1 se ja saiu deste quadro por alguma aresta critica (um
                vertice critico com sucessores e sem nenhuma aresta critica
                de saida indica um ResultadoCPM incoerente). */
struct quadroDFS{
    pVertice vertice;
    pNoh     proximo;
    int      expandiu;
};

/* CRIADO (Projeto CPM, Fase 6): contexto de imprimirCaminhoCritico (8_).
   numero = quantos caminhos ja foram impressos (numeracao sem overflow
   silencioso). */
struct impressaoCaminhos{
    FILE             *saida;
    ContagemCaminhos  numero;
};

#endif
