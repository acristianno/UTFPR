#ifndef STRUCT_PROJETO_H
#define STRUCT_PROJETO_H

/* CRIADO (Projeto CPM, Fase 3).

   Descritor do projeto. O grafo e criado com criarGrafoComHash: buscar uma
   tarefa pelo id e O(1) esperado. As tarefas ficam nos vertices
   (vertice->id), na ordem de declaracao do arquivo; vertice->indice
   (0..V-1, estavel) serve de indice para os vetores auxiliares das proximas
   fases (ES, EF, ...), sem precisar guardar outra copia das tarefas.

   Nao ha campos de quantidade: quantidadeTarefas() e quantidadeDependencias()
   leem do grafo, evitando dois contadores que poderiam divergir. */
struct dProjeto{
    pDGrafo grafo;     /* DONO; vertices -> Tarefa (liberadas em destruirProjeto) */
};

/* Resultado da leitura (preenchido por lerProjeto, inclusive em erro).
   linha: linha do arquivo onde o erro ocorreu (0 se nao se aplica). */
#define PROJETO_TAMANHO_MENSAGEM 512
struct resultadoLeitura{
    int    codigo;                 /* PROJETO_SUCESSO ou PROJETO_ERRO_* */
    int    linha;
    char   mensagem[PROJETO_TAMANHO_MENSAGEM];
    int    linhasLidas;            /* linhas fisicas do arquivo */
    int    avisos;                 /* dependencias repetidas ignoradas */
    double segundosTarefas;        /* 1a passada: leitura + cadastro das tarefas */
    double segundosDependencias;   /* 2a passada: criacao das arestas */
};

#endif
