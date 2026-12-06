#ifndef MOSTRAR_RELATORIO_H
#define MOSTRAR_RELATORIO_H

/* CRIADO (Projeto CPM, Fase 7 - RF4): relatorio definitivo em texto.

   Tabela na ordem do OrdemRelatorio (ES crescente; empate: ordem
   topologica). As 7 primeiras colunas sao as do exemplo resolvido do
   enunciado, com as mesmas larguras minimas (Tarefa ES EF LS LF Folga
   Critica); depois vem Duracao (duracao ATUAL, a mesma usada no CPM) e
   Descricao. A descricao fica na ULTIMA coluna: descricoes longas nunca sao
   cortadas nem desalinham as outras colunas. A coluna Tarefa cresce com o
   maior id (nenhum id e cortado; ids longos so alargam a tabela). Os
   numeros sao long long, escritos com %lld (precisao integral); as larguras
   numericas crescem com os algarismos da duracao total (o maior valor de
   qualquer coluna, pois 0 <= ES, EF, LS, LF, folga, duracao <= T).
   Sem buffers de tamanho fixo: cada texto e escrito diretamente.

   Escrita: cada fprintf e conferido; no fim, fflush + ferror. Qualquer
   falha devolve RELATORIO_ERRO_ESCRITA (o relatorio ficou incompleto). */

/* --------------------------- */
/* comprimento de um texto como int (saturado em INT_MAX) */
int larguraTextoRelatorio(const char *s){
    size_t n = strlen(s);
    return n > (size_t) INT_MAX ? INT_MAX : (int) n;
}

/* algarismos de um valor >= 0 */
int algarismosRelatorio(long long valor){
    int d = 1;
    while (valor >= 10){
        valor /= 10;
        d++;
    }
    return d;
}

/* confere ordem x projeto x cpm (O(V)): tamanhos e indices */
int conferirOrdemRelatorio(pDProjeto projeto, const ResultadoCPM *cpm, const OrdemRelatorio *ordem){
    int i, V;
    if (projeto == NULL || cpm == NULL || ordem == NULL || cpm->tempos == NULL ||
        (ordem->vertices == NULL && ordem->quantidade > 0))
        return RELATORIO_ERRO_PARAMETRO;
    V = quantidadeTarefas(projeto);
    if (ordem->quantidade != V || cpm->quantidadeTarefas != V)
        return RELATORIO_ERRO_PARAMETRO;
    for (i = 0; i < V; i++)
        if (ordem->vertices[i] == NULL || ordem->vertices[i]->indice < 0 ||
            ordem->vertices[i]->indice >= V)
            return RELATORIO_ERRO_PARAMETRO;
    return RELATORIO_SUCESSO;
}

/* --------------------------- */
int mostrarTabelaRelatorio(pDProjeto projeto, const ResultadoCPM *cpm,
                           const OrdemRelatorio *ordem, FILE *saida){

    int largId = 6, largNum = 4, largFolga = 7, largDuracao = 7, digitos, i, ok = 1;

    if (saida == NULL || conferirOrdemRelatorio(projeto, cpm, ordem) != RELATORIO_SUCESSO)
        return RELATORIO_ERRO_PARAMETRO;

    for (i = 0; i < ordem->quantidade; i++){
        int n = larguraTextoRelatorio(((pTarefa) ordem->vertices[i]->id)->id);
        if (n > largId)
            largId = n;
    }
    digitos = algarismosRelatorio(cpm->duracaoTotal);
    if (digitos > largNum)     largNum     = digitos;
    if (digitos > largFolga)   largFolga   = digitos;
    if (digitos > largDuracao) largDuracao = digitos;

    ok = fprintf(saida, "%-*s %*s %*s %*s %*s %*s %9s   %*s   %s\n", largId, "Tarefa",
                 largNum, "ES", largNum, "EF", largNum, "LS", largNum, "LF", largFolga, "Folga",
                 "Critica", largDuracao, "Duracao", "Descricao") >= 0;

    for (i = 0; i < ordem->quantidade && ok; i++){
        pVertice v = ordem->vertices[i];
        pTarefa  t = (pTarefa) v->id;
        const TemposTarefa *tp = &cpm->tempos[v->indice];
        ok = fprintf(saida, "%-*s %*lld %*lld %*lld %*lld %*lld %9s   %*d   %s\n", largId, t->id,
                     largNum, tp->ES, largNum, tp->EF, largNum, tp->LS, largNum, tp->LF,
                     largFolga, tp->folga, tp->folga == 0 ? "Sim" : "Nao",
                     largDuracao, t->duracao, t->descricao) >= 0;
    }
    if (!ok || ferror(saida))
        return RELATORIO_ERRO_ESCRITA;
    return RELATORIO_SUCESSO;
}

/* --------------------------- */
/* converte o retorno das operacoes de caminhos (Fase 6) */
int codigoCaminhosRelatorio(int codigoCPM){
    if (codigoCPM == CPM_SUCESSO)            return RELATORIO_SUCESSO;
    if (codigoCPM == CPM_ERRO_MEMORIA)       return RELATORIO_ERRO_MEMORIA;
    if (codigoCPM == CPM_ERRO_PROCESSAMENTO) return RELATORIO_ERRO_ESCRITA;
    return RELATORIO_ERRO_ENTRADAS;
}

/* 1 se os caminhos listados conferem com a contagem */
int caminhosConferemRelatorio(const ContagemCaminhos *contagem, const ContagemCaminhos *listados){
    if (listados->overflow != contagem->overflow)
        return 0;
    return contagem->overflow || listados->quantidade == contagem->quantidade;
}

/* ---------------------------------------------------------------------
   int mostrarRelatorio(projeto, ordenacao, cpm, ordem, contagem, saida, listados)

   RELATORIO DO PROJETO (CPM)        cabecalho com tarefas e dependencias
   <tabela>                          mostrarTabelaRelatorio
   Duracao total / criticas / nao criticas
   CAMINHOS CRITICOS                 aviso previo se a contagem >= 100.000
                                     ou overflow; TODOS os caminhos
                                     (mostrarCaminhosCriticos, Fase 6);
                                     "Duracao: T"; "Total de caminhos
                                     criticos: N" (escreverContagemCaminhos)
   Retornos: RELATORIO_SUCESSO; _PARAMETRO (nada escrito); _ESCRITA
   (relatorio incompleto); _MEMORIA (falta de memoria na enumeracao);
   _ENTRADAS (enumeracao recusou as entradas); _CAMINHOS (quantidade
   listada diferente da contada). Complexidade: O(V) da tabela + a da
   enumeracao (pode ser exponencial em V: ver CPM, Fase 6). */
int mostrarRelatorio(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpm,
                     const OrdemRelatorio *ordem, const ContagemCaminhos *contagem,
                     FILE *saida, pContagemCaminhos listados){

    ContagemCaminhos impressos;
    int codigo, criticas, ok;

    iniciarContagemCaminhos(listados);
    if (ordenacao == NULL || contagem == NULL || saida == NULL ||
        conferirOrdemRelatorio(projeto, cpm, ordem) != RELATORIO_SUCESSO)
        return RELATORIO_ERRO_PARAMETRO;
    criticas = contarTarefasCriticas(cpm);

    ok = fprintf(saida, "RELATORIO DO PROJETO (CPM)\n\n"
                        "Tarefas: %d\nDependencias: %d\n"
                        "Ordem da tabela: inicio mais cedo (ES) crescente; empates pela ordem topologica.\n\n",
                 quantidadeTarefas(projeto), quantidadeDependencias(projeto)) >= 0;
    if (!ok || mostrarTabelaRelatorio(projeto, cpm, ordem, saida) != RELATORIO_SUCESSO)
        return RELATORIO_ERRO_ESCRITA;

    ok = fprintf(saida, "\nDuracao total: %lld unidades de tempo\n"
                        "Tarefas criticas: %d\nTarefas nao criticas: %d\n\nCAMINHOS CRITICOS\n\n",
                 cpm->duracaoTotal, criticas, cpm->quantidadeTarefas - criticas) >= 0;
    if (ok && contagem->overflow){
        ok = fputs("Aviso: a quantidade de caminhos criticos e ", saida) != EOF &&
             escreverContagemCaminhos(saida, contagem) == CPM_SUCESSO &&
             fputs(".\nTodos serao listados, mas a listagem e impraticavel e pode nao terminar"
                   " em tempo util.\nUse --resumo para apenas conta-los.\n\n", saida) != EOF;
    } else if (ok && contagem->quantidade >= RELATORIO_AVISO_CAMINHOS){
        ok = fprintf(saida, "Aviso: %llu caminhos criticos serao listados; a listagem pode ser demorada.\n"
                            "Use --resumo para apenas conta-los.\n\n", contagem->quantidade) >= 0;
    }
    if (!ok || ferror(saida))
        return RELATORIO_ERRO_ESCRITA;

    codigo = codigoCaminhosRelatorio(mostrarCaminhosCriticos(projeto, ordenacao, cpm, saida, &impressos));
    if (listados != NULL)
        *listados = impressos;
    if (codigo != RELATORIO_SUCESSO)
        return codigo;
    if (!caminhosConferemRelatorio(contagem, &impressos))
        return RELATORIO_ERRO_CAMINHOS;

    if (contagem->quantidade > 0 || contagem->overflow)
        ok = fprintf(saida, "Duracao: %lld\n\n", cpm->duracaoTotal) >= 0;
    ok = ok && fputs("Total de caminhos criticos: ", saida) != EOF &&
         escreverContagemCaminhos(saida, contagem) == CPM_SUCESSO && fputc('\n', saida) != EOF;
    if (!ok || fflush(saida) == EOF || ferror(saida))
        return RELATORIO_ERRO_ESCRITA;
    return RELATORIO_SUCESSO;
}

#endif
