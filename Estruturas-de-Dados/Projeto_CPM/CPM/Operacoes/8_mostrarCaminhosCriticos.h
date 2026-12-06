#ifndef MOSTRAR_CAMINHOS_CRITICOS_H
#define MOSTRAR_CAMINHOS_CRITICOS_H

/* CRIADO (Projeto CPM, Fase 6 - RF3, parte 2): apresentacao dos caminhos
   criticos. A enumeracao (7_) nao imprime nada; aqui fica uma funcao de
   processamento (D55) que escreve cada caminho e uma operacao que liga as
   duas. Os ids das tarefas so sao lidos aqui ((pTarefa) v->id)->id. */

/* --------------------------- */
/* escreve uma contagem: o numero exato, ou "mais de ULLONG_MAX (excede o
   limite representavel)" se houve overflow (o valor saturado NUNCA e
   apresentado como exato). Retorna CPM_SUCESSO ou CPM_ERRO_PROCESSAMENTO
   (erro de escrita), CPM_ERRO_PARAMETRO se algum argumento for NULL. */
int escreverContagemCaminhos(FILE *saida, const ContagemCaminhos *c){
    int n;
    if (saida == NULL || c == NULL)
        return CPM_ERRO_PARAMETRO;
    if (c->overflow)
        n = fprintf(saida, "mais de %llu (excede o limite representavel)", ULLONG_MAX);
    else
        n = fprintf(saida, "%llu", c->quantidade);
    return n < 0 ? CPM_ERRO_PROCESSAMENTO : CPM_SUCESSO;
}

/* --------------------------- */
/* ProcessarCaminho que imprime "Caminho N: A -> C -> E -> F\n".
   contexto: pImpressaoCaminhos { saida, numero }; "numero" e incrementado
   antes da impressao (1, 2, ...) com saturacao: depois de ULLONG_MAX
   caminhos imprime "Caminho >ULLONG_MAX" (sem voltar a zero).
   Nao guarda o vetor "caminho" (reutilizado pelo enumerador).
   Retorna CPM_CAMINHO_CONTINUAR, ou CPM_CAMINHO_ERRO se o contexto for
   invalido ou a escrita falhar (fprintf negativo ou indicador de erro do
   arquivo): o chamador nunca informara que todos foram listados. O(L). */
int imprimirCaminhoCritico(pVertice const *caminho, int quantidade, void *contexto){

    pImpressaoCaminhos imp = (pImpressaoCaminhos) contexto;
    int i, ok = 1;

    if (imp == NULL || imp->saida == NULL || caminho == NULL || quantidade <= 0)
        return CPM_CAMINHO_ERRO;

    incrementarContagemCaminhos(&imp->numero);
    if (imp->numero.overflow)
        ok = fprintf(imp->saida, "Caminho >%llu: ", ULLONG_MAX) >= 0;
    else
        ok = fprintf(imp->saida, "Caminho %llu: ", imp->numero.quantidade) >= 0;

    for (i = 0; i < quantidade && ok; i++){
        if (i > 0 && fputs(" -> ", imp->saida) == EOF)
            ok = 0;
        else if (fputs(((pTarefa) caminho[i]->id)->id, imp->saida) == EOF)
            ok = 0;
    }
    if (ok && fputc('\n', imp->saida) == EOF)
        ok = 0;
    if (!ok || ferror(imp->saida))
        return CPM_CAMINHO_ERRO;
    return CPM_CAMINHO_CONTINUAR;
}

/* ---------------------------------------------------------------------
   int mostrarCaminhosCriticos(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                               const ResultadoCPM *cpm, FILE *saida,
                               pContagemCaminhos impressos)

   Enumera (7_) e imprime TODOS os caminhos criticos, um por linha, sem
   limite (D57). Ao final esvazia o buffer (fflush) e confere o indicador de
   erro do arquivo: um erro de escrita que so apareca no fflush tambem vira
   CPM_ERRO_PROCESSAMENTO. impressos (pode ser NULL): caminhos entregues a
   impressao. Retorno: o de enumerarCaminhosCriticos (CPM_SUCESSO so se
   todos foram escritos sem erro); saida NULL -> CPM_ERRO_PARAMETRO.
   Complexidade: a da enumeracao + O(tamanho do texto impresso). */
int mostrarCaminhosCriticos(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                            const ResultadoCPM *cpm, FILE *saida, pContagemCaminhos impressos){

    ImpressaoCaminhos imp;
    int codigo;

    iniciarContagemCaminhos(impressos);
    if (saida == NULL)
        return CPM_ERRO_PARAMETRO;
    imp.saida = saida;
    iniciarContagemCaminhos(&imp.numero);

    codigo = enumerarCaminhosCriticos(projeto, ordenacao, cpm, imprimirCaminhoCritico, &imp, impressos);
    if ((fflush(saida) == EOF || ferror(saida)) && codigo == CPM_SUCESSO)
        codigo = CPM_ERRO_PROCESSAMENTO;
    return codigo;
}

#endif
