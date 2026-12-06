#ifndef MOSTRAR_SIMULACAO_H
#define MOSTRAR_SIMULACAO_H

/* CRIADO (Projeto CPM, Fase 8 - RF6): apresentacao da simulacao em texto.

   int mostrarSimulacao(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                        const ResultadoCPM *cpmOriginal,
                        const ResultadoSimulacao *sim, int listarCaminhos,
                        FILE *saida)

   Recebe o resultado de simularAtraso (ja calculado e com a duracao
   anterior restaurada). NAO recalcula o CPM nem a contagem, NAO executa o
   Kahn e nao cria DFS: a listagem usa mostrarCaminhosCriticos (Fase 6).

   Compatibilidade CPM x duracao ativa (contrato da Fase 6):
   - caminhos ANTES: listados com o CPM original e a duracao anterior ativa
     (o estado em que o projeto ja esta ao chamar esta operacao - conferido);
   - caminhos DEPOIS: a duracao simulada e reativada SOMENTE durante a
     chamada de mostrarCaminhosCriticos com o CPM simulado; a instrucao
     seguinte restaura a anterior, qualquer que seja o retorno (sucesso,
     falta de memoria, erro de escrita). As validacoes da Fase 6 continuam
     ativas e conferem o par CPM x duracao.
   - "Planejamento anterior preservado" so e escrito depois de conferir que
     a duracao ativa voltou ao valor anterior.

   Modo completo (listarCaminhos = 1): tarefa, duracoes, folgas, impacto no
   prazo, SIM/NAO para prazo e caminhos, tabela das tarefas com tempos
   alterados (ES, EF, folga: antes -> depois, ordem topologica), TODOS os
   caminhos antes e depois (sem limite; aviso previo com >= 100.000 ou
   overflow), ids das tarefas que se tornaram/deixaram de ser criticas.
   Modo resumo (0): o mesmo cabecalho, so contagens (sem enumeracao, sem
   tabela, sem listas de ids).

   Retorno: SIMULACAO_SUCESSO; SIMULACAO_ERRO_PARAMETRO (argumentos NULL,
   resultado vazio, tamanhos incompativeis, duracao ativa diferente da
   anterior: nada e escrito); SIMULACAO_ERRO_ESCRITA (falha de escrita ou no
   fflush: saida INCOMPLETA); SIMULACAO_ERRO_MEMORIA (alocacoes da
   enumeracao); SIMULACAO_ERRO_CAMINHOS (listados != contados); outros
   erros da enumeracao traduzidos por codigoSimulacaoCPM.

   Complexidade: cabecalho O(1); modo resumo O(1) (as contagens ja estao no
   resultado); modo completo: tabela O(V + S) (S = bytes dos ids) + duas
   enumeracoes da Fase 6 (O(V + E) + trabalho proporcional aos caminhos e a
   saida - pode ser exponencial em V, ARQUITETURA 4.8) + ids O(V + S).
   Memoria auxiliar: a da enumeracao (O(V), 3 alocacoes por listagem);
   nenhum caminho guardado. */

/* --------------------------- */
/* quantidade de algarismos de x >= 0 */
int digitosSimulacao(long long x){
    int n = 1;
    while (x >= 10){
        x /= 10;
        n++;
    }
    return n;
}

/* --------------------------- */
/* ids (ordem topologica) das tarefas que se tornaram (tornou = 1) ou
   deixaram de ser (tornou = 0) criticas; "nenhuma" se nao ha. O(V + S). */
void escreverMudancasSimulacao(FILE *saida, const ResultadoOrdenacao *ordenacao,
                               const ResultadoCPM *antes, const ResultadoCPM *depois, int tornou){
    int i, n = 0;
    for (i = 0; i < ordenacao->quantidadeOrdenada; i++){
        pVertice v = ordenacao->ordem[i];
        int ca = antes->tempos[v->indice].folga == 0;
        int cd = depois->tempos[v->indice].folga == 0;
        if (tornou ? (!ca && cd) : (ca && !cd)){
            fprintf(saida, "%s%s", n > 0 ? ", " : "", ((pTarefa) v->id)->id);
            n++;
        }
    }
    if (n == 0)
        fputs("nenhuma", saida);
}

/* --------------------------- */
/* tabela das tarefas com algum tempo diferente (ordem topologica).
   ES, EF e folga bastam: LS = ES + folga e LF = EF + folga. O(V + S). */
void escreverTemposAlteradosSimulacao(FILE *saida, const ResultadoOrdenacao *ordenacao,
                                      const ResultadoCPM *antes, const ResultadoCPM *depois){
    int i, larguraId = 6, w, celula;
    long long maior = antes->duracaoTotal > depois->duracaoTotal ? antes->duracaoTotal : depois->duracaoTotal;

    for (i = 0; i < ordenacao->quantidadeOrdenada; i++){
        pVertice v = ordenacao->ordem[i];
        const TemposTarefa *ta = &antes->tempos[v->indice], *td = &depois->tempos[v->indice];
        if (ta->ES != td->ES || ta->EF != td->EF || ta->LS != td->LS || ta->LF != td->LF || ta->folga != td->folga){
            int n = (int) strlen(((pTarefa) v->id)->id);
            if (n > larguraId)
                larguraId = n;
        }
    }
    w = digitosSimulacao(maior);               /* todos os tempos estao em 0..maior */
    celula = 2 * w + 4;                        /* "a -> b" */

    fprintf(saida, "%-*s   %-*s   %-*s   %s\n", larguraId, "Tarefa", celula, "ES", celula, "EF", "Folga");
    for (i = 0; i < ordenacao->quantidadeOrdenada; i++){
        pVertice v = ordenacao->ordem[i];
        const TemposTarefa *ta = &antes->tempos[v->indice], *td = &depois->tempos[v->indice];
        if (ta->ES == td->ES && ta->EF == td->EF && ta->LS == td->LS && ta->LF == td->LF && ta->folga == td->folga)
            continue;
        fprintf(saida, "%-*s   %*lld -> %-*lld   %*lld -> %-*lld   %*lld -> %lld\n",
                larguraId, ((pTarefa) v->id)->id,
                w, ta->ES, w, td->ES, w, ta->EF, w, td->EF, w, ta->folga, td->folga);
    }
}

/* --------------------------- */
/* uma secao de caminhos: aviso previo (se muitos), todos os caminhos pela
   enumeracao da Fase 6, conferencia listados == contados, duracao e total.
   PRE: a duracao ativa corresponde a "cpm". */
int listarCaminhosSimulacao(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpm,
                            const ContagemCaminhos *esperado, const char *titulo, FILE *saida){
    ContagemCaminhos listados;
    int codigo;

    fprintf(saida, "\n%s\n\n", titulo);
    if (esperado->overflow || esperado->quantidade >= SIMULACAO_AVISO_CAMINHOS){
        fputs("Aviso: ", saida);
        escreverContagemCaminhos(saida, esperado);
        fputs(" caminhos criticos serao listados (o modo resumo apenas os conta).\n\n", saida);
    }
    codigo = mostrarCaminhosCriticos(projeto, ordenacao, cpm, saida, &listados);
    if (codigo != CPM_SUCESSO)
        return codigoSimulacaoCPM(codigo);
    if (listados.quantidade != esperado->quantidade || listados.overflow != esperado->overflow)
        return SIMULACAO_ERRO_CAMINHOS;
    fprintf(saida, "Duracao: %lld\n\nTotal: ", cpm->duracaoTotal);
    escreverContagemCaminhos(saida, esperado);
    fputc('\n', saida);
    return SIMULACAO_SUCESSO;
}

/* --------------------------- */
int mostrarSimulacao(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpmOriginal,
                     const ResultadoSimulacao *sim, int listarCaminhos, FILE *saida){

    const char *linha = "========================================\n";
    const TemposTarefa *ta, *td;
    pTarefa tarefa;
    int codigo;

    if (projeto == NULL || ordenacao == NULL || cpmOriginal == NULL || sim == NULL || saida == NULL ||
        sim->vertice == NULL || cpmOriginal->tempos == NULL || sim->cpmSimulado.tempos == NULL ||
        ordenacao->ordem == NULL ||
        cpmOriginal->quantidadeTarefas != quantidadeTarefas(projeto) ||
        sim->cpmSimulado.quantidadeTarefas != cpmOriginal->quantidadeTarefas ||
        ordenacao->quantidadeOrdenada != cpmOriginal->quantidadeTarefas)
        return SIMULACAO_ERRO_PARAMETRO;
    tarefa = (pTarefa) sim->vertice->id;
    if (tarefa->duracao != sim->duracaoAnterior)          /* o planejamento anterior deve estar ativo */
        return SIMULACAO_ERRO_PARAMETRO;
    ta = buscarTemposVertice(cpmOriginal, sim->vertice);
    td = buscarTemposVertice(&sim->cpmSimulado, sim->vertice);
    if (ta == NULL || td == NULL)
        return SIMULACAO_ERRO_PARAMETRO;

    /* cabecalho e impacto */
    fprintf(saida, "%s          SIMULACAO DE ATRASO\n%s\n", linha, linha);
    fprintf(saida, "Tarefa: %s - %s\n\n", tarefa->id, tarefa->descricao);
    fprintf(saida, "Duracao anterior: %d\n", sim->duracaoAnterior);
    fprintf(saida, "Atraso aplicado:  %d\n", sim->atraso);
    fprintf(saida, "Nova duracao:     %d\n\n", sim->duracaoSimulada);
    fprintf(saida, "Folga anterior:   %lld\n", ta->folga);
    fprintf(saida, "Folga simulada:   %lld\n\n", td->folga);
    fprintf(saida, "IMPACTO NO PROJETO\n\n");
    fprintf(saida, "Prazo anterior: %lld\n", sim->prazoAnterior);
    fprintf(saida, "Novo prazo:     %lld\n", sim->prazoSimulado);
    fprintf(saida, "Aumento:        %lld\n\n", sim->aumentoPrazo);
    fprintf(saida, "Prazo final mudou: %s\n", sim->aumentoPrazo > 0 ? "SIM" : "NAO");
    fprintf(saida, "Caminhos criticos mudaram: %s\n", sim->caminhosMudaram ? "SIM" : "NAO");

    if (listarCaminhos){
        /* tempos antes -> depois, so das tarefas alteradas */
        fprintf(saida, "\nTEMPOS ALTERADOS (antes -> depois): %d de %d tarefa(s)\n\n",
                sim->criticas.temposAlterados, cpmOriginal->quantidadeTarefas);
        if (sim->criticas.temposAlterados > 0)
            escreverTemposAlteradosSimulacao(saida, ordenacao, cpmOriginal, &sim->cpmSimulado);
        else
            fprintf(saida, "Nenhuma tarefa teve os tempos alterados.\n");

        /* caminhos ANTES: duracao anterior ativa, CPM original */
        codigo = listarCaminhosSimulacao(projeto, ordenacao, cpmOriginal, &sim->caminhosAntes,
                                         "CAMINHOS CRITICOS ANTES", saida);
        if (codigo != SIMULACAO_SUCESSO)
            return codigo;

        /* caminhos DEPOIS: reativa a duracao simulada so durante a listagem */
        tarefa->duracao = sim->duracaoSimulada;
        codigo = listarCaminhosSimulacao(projeto, ordenacao, &sim->cpmSimulado, &sim->caminhosDepois,
                                         "CAMINHOS CRITICOS DEPOIS", saida);
        tarefa->duracao = sim->duracaoAnterior;           /* restaura em qualquer retorno */
        if (codigo != SIMULACAO_SUCESSO)
            return codigo;
    } else {
        fprintf(saida, "\nTarefas com tempos alterados: %d de %d\n",
                sim->criticas.temposAlterados, cpmOriginal->quantidadeTarefas);
        fprintf(saida, "\nCAMINHOS CRITICOS (contados, nao listados)\n\nAntes:  ");
        escreverContagemCaminhos(saida, &sim->caminhosAntes);
        fprintf(saida, "\nDepois: ");
        escreverContagemCaminhos(saida, &sim->caminhosDepois);
        fputc('\n', saida);
    }

    /* mudancas na classificacao das tarefas */
    fprintf(saida, "\nMUDANCAS NAS TAREFAS CRITICAS\n\n");
    fprintf(saida, "Tarefas criticas antes:   %d\n", sim->criticas.antes);
    fprintf(saida, "Tarefas criticas depois:  %d\n", sim->criticas.depois);
    if (listarCaminhos){
        fprintf(saida, "Tornaram-se criticas (%d): ", sim->criticas.tornaram);
        escreverMudancasSimulacao(saida, ordenacao, cpmOriginal, &sim->cpmSimulado, 1);
        fprintf(saida, "\nDeixaram de ser criticas (%d): ", sim->criticas.deixaram);
        escreverMudancasSimulacao(saida, ordenacao, cpmOriginal, &sim->cpmSimulado, 0);
        fputc('\n', saida);
    } else {
        fprintf(saida, "Tornaram-se criticas:     %d\n", sim->criticas.tornaram);
        fprintf(saida, "Deixaram de ser criticas: %d\n", sim->criticas.deixaram);
    }

    /* so depois de conferir a restauracao */
    if (tarefa->duracao != sim->duracaoAnterior)
        return SIMULACAO_ERRO_CALCULO;
    fprintf(saida, "\nPlanejamento anterior preservado (duracao de %s restaurada para %d).\n%s",
            tarefa->id, sim->duracaoAnterior, linha);

    if (fflush(saida) == EOF || ferror(saida))
        return SIMULACAO_ERRO_ESCRITA;
    return SIMULACAO_SUCESSO;
}

#endif
