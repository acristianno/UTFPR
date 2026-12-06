#ifndef SIMULAR_ATRASO_H
#define SIMULAR_ATRASO_H

/* CRIADO (Projeto CPM, Fase 8 - RF6): simulacao do atraso de uma tarefa.

   int simularAtraso(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                     const ResultadoCPM *cpmOriginal, const char *id,
                     int atraso, pResultadoSimulacao sim)

   Pre-condicoes (CONFERIDAS em validarSimulacao, antes de alterar qualquer
   coisa): ordenacao completa do projeto (Kahn com sucesso); cpmOriginal
   produzido por calcularCPM sobre as duracoes ATUAIS; tarefa existente;
   0 <= atraso <= INT_MAX - duracao. Nao conferivel (D63): cpmOriginal de
   OUTRO projeto identico.

   Fluxo:
     1) validarSimulacao                                       (nada muda)
     2) conta os caminhos do cenario ANTERIOR com o CPM original
        (duracao anterior ativa: contrato da Fase 6)            (nada muda)
     3) guarda duracaoAnterior = tarefa->duracao
     4) APLICA:     tarefa->duracao = duracaoAnterior + atraso
     5) calcularCenarioSimulado: calcularCPM (mesma ordenacao, sem Kahn) num
        vetor proprio + contagem do cenario simulado (duracao simulada ativa)
     6) RESTAURA:   tarefa->duracao = duracaoAnterior
        O passo 6 e a instrucao seguinte a chamada do passo 5 e nao depende
        do resultado dela: TODA saida do passo 5 (sucesso, falta de memoria
        no CPM ou na contagem, qualquer erro interno) passa por ele. Antes do
        passo 4 nada foi alterado; depois do passo 6 nada mais e alterado.
     7) comparacoes (so leem os dois vetores de tempos e o grafo): prazo,
        conjunto de caminhos (2_), tarefas criticas (3_).
   Em erro: liberarResultadoSimulacao (resultado vazio, nada alocado) - a
   duracao ja foi restaurada no passo 6 ou nunca foi alterada.

   Garantias ao retornar (sucesso ou erro): duracao atual == anterior;
   duracaoOriginal, grafo (vertices, arestas, listas, indices, graus),
   ordenacao e CPM original intactos (nenhuma escrita neles).

   Complexidade: validacao O(V + E); contagem anterior O(V + E); calcularCPM
   O(V + E); contagem simulada O(V + E); comparacoes O(V + E) e O(V);
   aplicar/restaurar O(1). Total O(V + E), sem enumeracao: o custo nao
   depende do numero de caminhos (mesmo 2^64). Memoria: o vetor tempos[V]
   do CPM simulado (permanece no resultado) + vetores temporarios O(V) das
   validacoes e das contagens (liberados nelas). Sem recursao.
   Alocacoes: 7 (validacao 1; contagem anterior 2; calcularCPM 2; contagem
   simulada 2), cada uma testada com falha forcada. */

/* --------------------------- */
void iniciarResultadoSimulacao(pResultadoSimulacao sim){
    if (sim == NULL)
        return;
    sim->vertice         = NULL;
    sim->duracaoAnterior = 0;
    sim->atraso          = 0;
    sim->duracaoSimulada = 0;
    sim->prazoAnterior   = 0;
    sim->prazoSimulado   = 0;
    sim->aumentoPrazo    = 0;
    sim->caminhosMudaram = 0;
    sim->criticas.antes = sim->criticas.depois = sim->criticas.mantidas = 0;
    sim->criticas.tornaram = sim->criticas.deixaram = sim->criticas.temposAlterados = 0;
    iniciarContagemCaminhos(&sim->caminhosAntes);
    iniciarContagemCaminhos(&sim->caminhosDepois);
    iniciarResultadoCPM(&sim->cpmSimulado);
}

/* --------------------------- */
/* Uso interno de simularAtraso. PRE: a duracao SIMULADA esta ativa.
   Recalcula o CPM (mesma ordenacao, sem Kahn) e conta os caminhos do
   cenario simulado. Em erro, deixa cpmSimulado vazio. NAO restaura a
   duracao: quem chama faz isso logo depois, em todos os casos. */
int calcularCenarioSimulado(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                            pResultadoSimulacao sim){
    int codigo = calcularCPM(projeto, ordenacao, &sim->cpmSimulado);
    if (codigo != CPM_SUCESSO)
        return codigoSimulacaoCPM(codigo);                 /* calcularCPM ja deixou vazio */
    codigo = contarCaminhosCriticos(projeto, ordenacao, &sim->cpmSimulado, &sim->caminhosDepois);
    if (codigo != CPM_SUCESSO){
        liberarResultadoCPM(&sim->cpmSimulado);
        return codigoSimulacaoCPM(codigo);
    }
    return SIMULACAO_SUCESSO;
}

/* --------------------------- */
int simularAtraso(pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                  const ResultadoCPM *cpmOriginal, const char *id, int atraso,
                  pResultadoSimulacao sim){

    pVertice v;
    pTarefa  tarefa;
    int      codigo;

    if (sim == NULL)
        return SIMULACAO_ERRO_PARAMETRO;
    iniciarResultadoSimulacao(sim);

    /* 1) validacao completa, antes de qualquer alteracao */
    codigo = validarSimulacao(projeto, ordenacao, cpmOriginal, id, atraso, &v);
    if (codigo != SIMULACAO_SUCESSO)
        return codigo;
    tarefa = (pTarefa) v->id;

    /* 2) cenario anterior: duracao anterior ativa, CPM original */
    codigo = contarCaminhosCriticos(projeto, ordenacao, cpmOriginal, &sim->caminhosAntes);
    if (codigo != CPM_SUCESSO){
        iniciarResultadoSimulacao(sim);
        return codigoSimulacaoCPM(codigo);
    }

    /* 3) preserva o estado anterior */
    sim->vertice         = v;
    sim->duracaoAnterior = tarefa->duracao;
    sim->atraso          = atraso;
    sim->duracaoSimulada = tarefa->duracao + atraso;      /* sem overflow: conferido em 1 */

    /* 4) aplica, 5) recalcula, 6) restaura (incondicional) */
    tarefa->duracao = sim->duracaoSimulada;
    codigo = calcularCenarioSimulado(projeto, ordenacao, sim);
    tarefa->duracao = sim->duracaoAnterior;

    if (codigo != SIMULACAO_SUCESSO){
        liberarResultadoSimulacao(sim);
        return codigo;
    }

    /* 7) comparacoes: independentes da duracao ativa */
    sim->prazoAnterior = cpmOriginal->duracaoTotal;
    sim->prazoSimulado = sim->cpmSimulado.duracaoTotal;
    sim->aumentoPrazo  = sim->prazoSimulado - sim->prazoAnterior;
    if (sim->aumentoPrazo < 0){                           /* defensivo: impossivel com atraso >= 0 */
        liberarResultadoSimulacao(sim);
        return SIMULACAO_ERRO_CALCULO;
    }

    codigo = compararCaminhosCriticos(projeto, cpmOriginal, &sim->cpmSimulado);
    if (codigo < 0){
        liberarResultadoSimulacao(sim);
        return codigo;
    }
    sim->caminhosMudaram = codigo;

    codigo = compararTarefasCriticas(cpmOriginal, &sim->cpmSimulado, &sim->criticas);
    if (codigo != SIMULACAO_SUCESSO){
        liberarResultadoSimulacao(sim);
        return codigo;
    }
    return SIMULACAO_SUCESSO;
}

#endif
