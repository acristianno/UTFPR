#ifndef INCLUIR_TAREFA_H
#define INCLUIR_TAREFA_H

/* CRIADO (Projeto CPM, Fase 3). */

/* --------------------------- */
/* copia "tamanho" bytes de "inicio" para uma string nova (terminada em '\0').
   Usa malloc (e nao strdup) para ser contada pelo verificador de memoria. */
char* copiarTrecho(const char *inicio, size_t tamanho){
    char *copia = malloc(tamanho + 1);
    if (copia == NULL)
        return NULL;
    memcpy(copia, inicio, tamanho);
    copia[tamanho] = '\0';
    return copia;
}

/* --------------------------- */
/* Cria a tarefa (copiando id e descricao) e a inclui como vertice.
   O(1) esperado (a verificacao de duplicidade usa a tabela hash do grafo).
   Em qualquer erro, nada fica alocado e o projeto fica como estava.
   A validacao do conteudo dos campos e responsabilidade de quem chama
   (lerProjeto); aqui so se exige duracao >= 0.
   CORRIGIDO (Fase 5): o contrato acima nao era conferido; duracao < 0 agora
   devolve PROJETO_ERRO_DURACAO_NEGATIVA antes de qualquer alocacao (projeto
   inalterado, nada alocado). */
int incluirTarefa(pDProjeto projeto, const char *id, const char *descricao, int duracao){

    if (duracao < 0)
        return PROJETO_ERRO_DURACAO_NEGATIVA;

    pTarefa tarefa = malloc(sizeof(Tarefa));
    if (tarefa == NULL)
        return PROJETO_ERRO_MEMORIA;

    tarefa->id        = copiarTrecho(id, strlen(id));
    tarefa->descricao = copiarTrecho(descricao, strlen(descricao));
    tarefa->duracaoOriginal = duracao;
    tarefa->duracao         = duracao;
    if (tarefa->id == NULL || tarefa->descricao == NULL){
        liberarTarefa(tarefa);
        return PROJETO_ERRO_MEMORIA;
    }

    int resultado = incluirVertice(projeto->grafo, tarefa, comparaVerticeTarefa);
    if (resultado == GRAFO_SUCESSO)
        return PROJETO_SUCESSO;

    /* o grafo nao guardou a tarefa: ela ainda e nossa */
    liberarTarefa(tarefa);
    if (resultado == GRAFO_JA_EXISTE)
        return PROJETO_ERRO_ID_DUPLICADO;
    return PROJETO_ERRO_MEMORIA;
}

#endif
