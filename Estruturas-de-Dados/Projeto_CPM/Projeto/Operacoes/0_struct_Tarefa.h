#ifndef STRUCT_TAREFA_H
#define STRUCT_TAREFA_H

/* CRIADO (Projeto CPM, Fase 3).
   Uma tarefa e o id (void*) de um vertice do grafo. A tarefa e DONA das
   strings id e descricao (copias alocadas por incluirTarefa).

   duracaoOriginal: valor lido do arquivo; nunca e alterado depois da leitura.
   duracao        : valor atual, usado nos calculos. Na leitura as duas sao
                    iguais; a simulacao de atrasos (Fase 8) altera so esta e
                    pode restaura-la a partir de duracaoOriginal. */
struct tarefa{
    char *id;
    char *descricao;
    int   duracaoOriginal;
    int   duracao;
};

#endif
