#ifndef VALIDAR_SIMULACAO_H
#define VALIDAR_SIMULACAO_H

/* CRIADO (Projeto CPM, Fase 8 - RF6): validacao dos argumentos da
   simulacao (D94). Nada aqui altera o projeto, a ordenacao ou o CPM. */

/* --------------------------- */
/* traduz um codigo CPM_* (calculo, contagem, enumeracao) para SIMULACAO_* */
int codigoSimulacaoCPM(int codigoCPM){
    switch (codigoCPM){
        case CPM_SUCESSO:                     return SIMULACAO_SUCESSO;
        case CPM_ERRO_MEMORIA:                return SIMULACAO_ERRO_MEMORIA;
        case CPM_ERRO_PARAMETRO:              return SIMULACAO_ERRO_PARAMETRO;
        case CPM_ERRO_ORDENACAO_INCOMPLETA:   return SIMULACAO_ERRO_ORDENACAO_INCOMPLETA;
        case CPM_ERRO_ORDENACAO_INVALIDA:     return SIMULACAO_ERRO_ORDENACAO_INVALIDA;
        case CPM_ERRO_RESULTADO_INCOMPATIVEL: return SIMULACAO_ERRO_CPM_INCOMPATIVEL;
        case CPM_ERRO_PROCESSAMENTO:          return SIMULACAO_ERRO_ESCRITA;
        default:                              return SIMULACAO_ERRO_CALCULO;
    }
}

/* --------------------------- */
/* Texto do atraso -> inteiro, reaproveitando a conversao segura das
   duracoes do arquivo (converterDuracao, modulo Projeto): o texto inteiro
   deve ser [+|-]digitos. Sem atoi/strtol sem conferencia. */
int converterAtrasoSimulacao(const char *texto, int *atraso){
    int valor = 0, codigo;
    if (texto == NULL || atraso == NULL)
        return SIMULACAO_ERRO_PARAMETRO;
    codigo = converterDuracao(texto, &valor);
    if (codigo == PROJETO_ERRO_DURACAO_NEGATIVA)
        return SIMULACAO_ERRO_ATRASO_NEGATIVO;
    if (codigo == PROJETO_ERRO_DURACAO_EXCEDIDA)
        return SIMULACAO_ERRO_ATRASO_EXCEDIDO;
    if (codigo != PROJETO_SUCESSO)
        return SIMULACAO_ERRO_ATRASO_INVALIDO;
    *atraso = valor;
    return SIMULACAO_SUCESSO;
}

/* ---------------------------------------------------------------------
   int validarSimulacao(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                        const ResultadoCPM *cpmOriginal, const char *id,
                        int atraso, pVertice *vertice)

   Ordem das verificacoes (a primeira que falhar define o codigo):
   1) ponteiros nao NULL                                   -> _PARAMETRO
   2) validarEntradasCaminhosCPM (Fase 6, reaproveitada):
      ordenacao completa (sem ciclo), do proprio projeto e coerente com as
      arestas                                              -> _ORDENACAO_*
      CPM original nao vazio, com V posicoes e compativel com as duracoes
      ATUAIS (EF - ES == duracao)                          -> _CPM_INCOMPATIVEL
      (um projeto ciclico nunca tem ordenacao completa: sua ordenacao do Kahn
      vem com ciclo registrado -> _ORDENACAO_INCOMPLETA)
   3) tarefa existente (buscarVerticeTarefa, hash)         -> _TAREFA_INEXISTENTE
   4) atraso >= 0                                          -> _ATRASO_NEGATIVO
   5) atraso <= INT_MAX - duracao (sem calcular a soma)    -> _DURACAO_EXCEDIDA
      (duracao >= 0 esta garantida em 2: EF - ES == duracao e ES <= EF)

   Complexidade: O(V + E) (passo 2) + O(1) esperado (passo 3). Memoria: o
   vetor temporario da validacao da ordenacao (1 alocacao, liberada nela). */
int validarSimulacao(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                     const ResultadoCPM *cpmOriginal, const char *id, int atraso,
                     pVertice *vertice){

    int      codigo, duracao;
    pVertice v;

    if (vertice != NULL)
        *vertice = NULL;
    if (projeto == NULL || ordenacao == NULL || cpmOriginal == NULL || id == NULL || vertice == NULL)
        return SIMULACAO_ERRO_PARAMETRO;

    codigo = validarEntradasCaminhosCPM(projeto, ordenacao, cpmOriginal);
    if (codigo != CPM_SUCESSO)
        return codigoSimulacaoCPM(codigo);

    v = buscarVerticeTarefa(projeto, id);
    if (v == NULL)
        return SIMULACAO_ERRO_TAREFA_INEXISTENTE;

    if (atraso < 0)
        return SIMULACAO_ERRO_ATRASO_NEGATIVO;
    duracao = ((pTarefa) v->id)->duracao;
    if (duracao < 0 || atraso > INT_MAX - duracao)
        return SIMULACAO_ERRO_DURACAO_EXCEDIDA;

    *vertice = v;
    return SIMULACAO_SUCESSO;
}

#endif
