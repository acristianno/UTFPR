#ifndef STRUCTS_SIMULACAO_H
#define STRUCTS_SIMULACAO_H

/* CRIADO (Projeto CPM, Fase 8 - RF6).

   Mudancas na classificacao das tarefas (folga == 0 <=> critica, D36),
   obtidas por compararTarefasCriticas a partir dos dois vetores de tempos:
   - antes / depois : quantidade de tarefas criticas em cada cenario;
   - mantidas       : criticas nos dois cenarios;
   - tornaram       : nao criticas antes, criticas depois;
   - deixaram       : criticas antes, nao criticas depois;
   - temposAlterados: tarefas com ES, EF, LS, LF ou folga diferente.
   So numeros: os ids sao lidos do projeto quando necessario. */
struct comparacaoCriticas{
    int antes;
    int depois;
    int mantidas;
    int tornaram;
    int deixaram;
    int temposAlterados;
};

/* Resultado de simularAtraso (declarado por quem chama).
   - vertice         : vertice DA TAREFA simulada, do grafo (nao e dono);
                       a tarefa e (pTarefa) vertice->id (id e descricao nao
                       sao copiados);
   - duracaoAnterior : duracao ATIVA antes da simulacao (restaurada ao fim);
   - atraso          : k >= 0;
   - duracaoSimulada : duracaoAnterior + atraso (<= INT_MAX, conferido);
   - prazoAnterior   : duracao total do CPM original;
   - prazoSimulado   : duracao total do CPM simulado;
   - aumentoPrazo    : prazoSimulado - prazoAnterior (>= 0);
   - caminhosMudaram : 1 se o CONJUNTO de caminhos criticos mudou (comparacao
                       exata, 2_), 0 se e o mesmo;
   - criticas        : mudancas na classificacao das tarefas (3_);
   - caminhosAntes / caminhosDepois: contagens (DP da Fase 6, com overflow);
   - cpmSimulado     : CPM do cenario simulado; vetor DONO (D87). Corresponde
                       a duracao SIMULADA: so pode ser passado a contagem ou
                       enumeracao com essa duracao ativa.
   Os tempos anteriores nao sao copiados: ficam no CPM original de quem
   chamou (que deve continuar existindo para a apresentacao).
   Vazio (antes, em erro ou apos liberar): vertice NULL, numeros 0,
   cpmSimulado vazio. */
struct resultadoSimulacao{
    pVertice            vertice;
    int                 duracaoAnterior;
    int                 atraso;
    int                 duracaoSimulada;
    long long           prazoAnterior;
    long long           prazoSimulado;
    long long           aumentoPrazo;
    int                 caminhosMudaram;
    ComparacaoCriticas  criticas;
    ContagemCaminhos    caminhosAntes;
    ContagemCaminhos    caminhosDepois;
    ResultadoCPM        cpmSimulado;
};

#endif
