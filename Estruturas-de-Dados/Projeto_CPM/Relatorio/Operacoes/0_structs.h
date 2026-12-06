#ifndef STRUCTS_RELATORIO_H
#define STRUCTS_RELATORIO_H

/* CRIADO (Projeto CPM, Fase 7). */

/* Registro auxiliar da ordenacao por ES (D68). Um por tarefa, num unico
   vetor (sem alocacao por elemento); existe so durante ordenarTarefasES.
   - vertice           : vertice do grafo (nao e dono);
   - ES                : copia de cpm->tempos[vertice->indice].ES (chave 1);
   - posicaoTopologica : posicao do vertice na ordenacao recebida (chave 2,
                         desempate D70). */
struct itemOrdenacaoRelatorio{
    pVertice   vertice;
    long long  ES;
    int        posicaoTopologica;
};

/* Tarefas na ordem do relatorio (ES crescente; empate: ordem topologica).
   - vertices   : vetor DONO de V ponteiros para vertices DO GRAFO;
   - quantidade : V.
   Vazia (antes, em erro ou depois de liberar): NULL, 0. */
struct ordemRelatorio{
    pVertice  *vertices;
    int        quantidade;
};

/* Contexto da escrita do HTML (4_).
   - arquivo : destino;
   - latin1  : 1 = os textos do projeto NAO sao UTF-8 valido e sao lidos
               como Latin-1 (cada byte >= 0x80 vira &#xHH;); 0 = UTF-8;
   - erro    : 1 depois da primeira falha de escrita (as escritas seguintes
               sao ignoradas e o resultado final e RELATORIO_ERRO_ESCRITA);
   - numero  : caminhos ja escritos (numeracao com saturacao). */
struct saidaHTML{
    FILE              *arquivo;
    int                latin1;
    int                erro;
    ContagemCaminhos   numero;
};

#endif
