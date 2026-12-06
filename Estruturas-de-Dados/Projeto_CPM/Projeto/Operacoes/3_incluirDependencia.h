#ifndef INCLUIR_DEPENDENCIA_H
#define INCLUIR_DEPENDENCIA_H

/* CRIADO (Projeto CPM, Fase 3).
   "idPosterior depende de idAnterior" => aresta idAnterior -> idPosterior.
   As duas tarefas sao localizadas pela tabela hash (O(1) esperado) e a
   repeticao da aresta tambem e detectada pela tabela de arestas do grafo.
   Autodependencia (idAnterior == idPosterior) e aceita: e um ciclo, que sera
   detectado pela ordenacao topologica (Fase 4). */
int incluirDependencia(pDProjeto projeto, const char *idAnterior, const char *idPosterior){

    Tarefa chaveAnterior, chavePosterior;          /* so o campo id e usado */
    chaveAnterior.id  = (char *) idAnterior;
    chavePosterior.id = (char *) idPosterior;

    switch (incluirAresta(projeto->grafo, &chaveAnterior, &chavePosterior,
                          comparaVerticeTarefa)){
        case GRAFO_SUCESSO:        return PROJETO_SUCESSO;
        case GRAFO_JA_EXISTE:      return PROJETO_AVISO_DEPENDENCIA_REPETIDA;
        case GRAFO_NAO_ENCONTRADO: return PROJETO_ERRO_TAREFA_INEXISTENTE;
        default:                   return PROJETO_ERRO_MEMORIA;
    }
}

#endif
