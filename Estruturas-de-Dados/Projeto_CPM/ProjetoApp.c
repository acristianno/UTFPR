/* Projeto CPM - programa principal.
   Fase 3: RF1 (carregamento). Fase 4: RF2 (ordenacao topologica pelo
   algoritmo de Kahn, da biblioteca de grafo; em caso de ciclo, exibe um
   ciclo concreto e para). Fase 5: RF3, parte 1 (CPM: ES, EF, LS, LF,
   folga, duracao total e tarefas criticas), modulo CPM fora da biblioteca.
   Fase 6: RF3, parte 2 (contagem e listagem de TODOS os caminhos criticos).
   Fase 7: RF4 (relatorio definitivo, tarefas ordenadas por ES com Heap
   Binario) e RF5 (Gantt em texto e relatorio HTML com Gantt em SVG), no
   modulo Relatorio. Fase 8: RF6 (simulacao do atraso de uma tarefa), no
   modulo Simulacao.

   Fluxo: carregar -> validar -> ordenar (Kahn) -> (ciclo? mostra e para) ->
          CPM sobre a ordenacao obtida ->
          [--atraso: simula (mesma ordenacao, CPM recalculado num resultado
           proprio, duracao restaurada), mostra a comparacao e para]
          contar caminhos criticos (DP) ->
          [--resumo: so totais e contagem]
          ordenar por ES (Heap, uma vez) -> relatorio em texto (tabela,
          totais, TODOS os caminhos) [+ Gantt em texto] ou arquivo HTML ->
          liberar.

   Uso (as opcoes sao mutuamente exclusivas; no maximo uma, exceto
   "--atraso ID k --resumo"):
     ProjetoApp <arquivo>                  relatorio definitivo: tabela
                                           ordenada por ES, totais e TODOS os
                                           caminhos criticos (sem limite, D57)
     ProjetoApp <arquivo> --gantt          o mesmo + diagrama de Gantt em texto
     ProjetoApp <arquivo> --html <saida>   gera <saida> (HTML com tabela, Gantt
                                           em SVG e todos os caminhos); no
                                           console so totais e a confirmacao
     ProjetoApp <arquivo> --resumo         so totais, tempos e ordem/ciclo
                                           abreviados (projetos grandes), sem
                                           tabela; conta os caminhos criticos
                                           SEM lista-los (D58), sem ordenar por ES
     ProjetoApp <arquivo> --atraso <ID> <k>
                                           RF6: aumenta TEMPORARIAMENTE a duracao
                                           da tarefa ID em k (inteiro >= 0),
                                           recalcula o CPM e compara prazo,
                                           caminhos criticos (todos listados,
                                           antes e depois) e tarefas criticas;
                                           o planejamento e o arquivo nao mudam
     ProjetoApp <arquivo> --atraso <ID> <k> --resumo
                                           o mesmo, sem enumerar caminhos (so
                                           contagens e totais) e com tempos
   Gramatica do atraso (D92, D93): exatamente "--atraso ID k" logo apos o
   arquivo, opcionalmente seguido de "--resumo" (nessa ordem). ID nao vazio
   e sem "--" no inicio; k no formato das duracoes ([+|-]digitos, sem
   decimais nem sufixos). Nao combina com --gantt nem --html.
   Qualquer outra combinacao (opcao desconhecida, repetida, duas opcoes,
   --html sem arquivo, --atraso incompleto, k invalido/negativo/> INT_MAX,
   argumentos excedentes) e uso incorreto (2). <saida> nao pode ser o arquivo
   de entrada (nem seu temporario <saida>.tmp): uso incorreto (2).

   Codigos de saida (D78: os mesmos da Fase 6; a Fase 8 nao cria codigos):
     0  projeto carregado e viavel (CPM calculado, relatorio/simulacao gerado)
     1  arquivo invalido ou inexistente (mensagem com linha e motivo)
     2  uso incorreto (argumentos; HTML sobre o arquivo de entrada; tarefa do
        --atraso inexistente; duracao + atraso acima de INT_MAX)
     3  memoria insuficiente (leitura, ordenacao, CPM, caminhos, relatorio ou
        simulacao)
     4  projeto inviavel: dependencia circular (ciclo exibido; sem CPM e sem
        simulacao)
     5  erro interno inesperado da ordenacao, do CPM, dos caminhos, do
        relatorio ou da simulacao
     6  erro de escrita na saida: relatorio em texto ou simulacao incompletos,
        HTML que nao pode ser criado/escrito/fechado (nenhum HTML parcial e
        mantido; inclusive quando <saida>.tmp ja existe, que nunca e
        sobrescrito nem removido - Fase 9B, A1) ou, numa execucao que seria bem-sucedida, falha ao
        descarregar o buffer no fim (D61) */
#include "Relatorio/Relatorio.h"
#include "Simulacao/Simulacao.h"

#define SAIDA_SUCESSO   0
#define SAIDA_ENTRADA   1
#define SAIDA_USO       2
#define SAIDA_MEMORIA   3
#define SAIDA_CICLO     4
#define SAIDA_INTERNO   5
#define SAIDA_ESCRITA   6

/* modos de execucao (opcoes mutuamente exclusivas) */
#define MODO_PADRAO     0
#define MODO_RESUMO     1
#define MODO_GANTT      2
#define MODO_HTML       3
#define MODO_ATRASO     4     /* Fase 8: simulacao completa */
#define MODO_ATRASO_RESUMO 5  /* Fase 8: simulacao sem enumerar caminhos */

/* quantos ids mostrar no modo --resumo (o ultimo sempre aparece) */
#define LIMITE_RESUMO  10

void mostrarUso(void){
    fprintf(stderr, "Uso: ProjetoApp <arquivo> [--resumo | --gantt | --html <saida.html>]\n");
    fprintf(stderr, "     ProjetoApp <arquivo> --atraso <ID> <k> [--resumo]\n");
    fprintf(stderr, "  (sem opcao)    relatorio: tabela ordenada por ES, totais e todos os caminhos criticos\n");
    fprintf(stderr, "  --gantt        relatorio + diagrama de Gantt em texto\n");
    fprintf(stderr, "  --html <saida> gera um relatorio HTML (tabela, Gantt em SVG, caminhos criticos)\n");
    fprintf(stderr, "  --resumo       nao lista as tarefas nem os caminhos criticos (so os conta)\n");
    fprintf(stderr, "  --atraso ID k  simula a tarefa ID atrasar k unidades (k inteiro >= 0): novo prazo,\n");
    fprintf(stderr, "                 caminhos criticos antes e depois; o planejamento nao e alterado\n");
}

/* Interpreta os argumentos. Aceita exatamente: <arquivo>, <arquivo>
   --resumo, <arquivo> --gantt, <arquivo> --html <saida>, <arquivo> --atraso
   <ID> <k> e <arquivo> --atraso <ID> <k> --resumo. Devolve 1 (ok) ou 0 (uso
   incorreto; um atraso invalido tem mensagem propria antes do uso). */
int lerArgumentos(int argc, char *argv[], int *modo, const char **saidaHTML,
                  const char **idAtraso, int *atraso){
    *modo = MODO_PADRAO;
    *saidaHTML = NULL;
    *idAtraso = NULL;
    *atraso = 0;
    if (argc == 2)
        return 1;
    if ((argc == 5 || (argc == 6 && strcmp(argv[5], "--resumo") == 0)) && strcmp(argv[2], "--atraso") == 0){
        int codigo;
        if (argv[3][0] == '\0' || strncmp(argv[3], "--", 2) == 0){
            fprintf(stderr, "Erro: informe o identificador da tarefa apos --atraso.\n");
            return 0;
        }
        codigo = converterAtrasoSimulacao(argv[4], atraso);
        if (codigo == SIMULACAO_ERRO_ATRASO_NEGATIVO){
            fprintf(stderr, "Erro: atraso negativo \"%s\": o atraso deve ser um inteiro >= 0.\n", argv[4]);
            return 0;
        }
        if (codigo == SIMULACAO_ERRO_ATRASO_EXCEDIDO){
            fprintf(stderr, "Erro: atraso \"%s\" acima do limite (%d).\n", argv[4], INT_MAX);
            return 0;
        }
        if (codigo != SIMULACAO_SUCESSO){
            fprintf(stderr, "Erro: atraso invalido \"%s\": informe um inteiro >= 0 (ex.: 3).\n", argv[4]);
            return 0;
        }
        *modo = (argc == 6) ? MODO_ATRASO_RESUMO : MODO_ATRASO;
        *idAtraso = argv[3];
        return 1;
    }
    if (argc == 3 && strcmp(argv[2], "--resumo") == 0){ *modo = MODO_RESUMO; return 1; }
    if (argc == 3 && strcmp(argv[2], "--gantt") == 0){  *modo = MODO_GANTT;  return 1; }
    if (argc == 4 && strcmp(argv[2], "--html") == 0 &&
        argv[3][0] != '\0' && strncmp(argv[3], "--", 2) != 0){
        *modo = MODO_HTML;
        *saidaHTML = argv[3];
        return 1;
    }
    return 0;
}

/* RF4/RF5: ordena por ES (uma vez) e gera o relatorio em texto (com ou sem
   Gantt) ou o HTML. Devolve o codigo de saida do programa. */
int executarRelatorio(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpm,
                      const ContagemCaminhos *contagem, int modo, const char *entrada,
                      const char *saidaHTML){

    OrdemRelatorio ordem;
    ContagemCaminhos listados;
    int codigo = ordenarTarefasES(projeto, ordenacao, cpm, &ordem);

    if (codigo == RELATORIO_ERRO_MEMORIA){
        fprintf(stderr, "Erro: memoria insuficiente na ordenacao das tarefas por ES.\n");
        return SAIDA_MEMORIA;
    }
    if (codigo != RELATORIO_SUCESSO){
        fprintf(stderr, "Erro interno na ordenacao das tarefas por ES (codigo %d).\n", codigo);
        return SAIDA_INTERNO;
    }

    if (modo == MODO_HTML){
        int criticas = contarTarefasCriticas(cpm);
        printf("\nDuracao total: %lld unidades de tempo\n", cpm->duracaoTotal);
        printf("Tarefas criticas: %d\n", criticas);
        printf("Tarefas nao criticas: %d\n", cpm->quantidadeTarefas - criticas);
        printf("Caminhos criticos: ");
        escreverContagemCaminhos(stdout, contagem);
        printf("\n");
        if (contagem->overflow || contagem->quantidade >= RELATORIO_AVISO_CAMINHOS)
            printf("Aviso: todos os caminhos criticos serao escritos no HTML; o arquivo pode ficar"
                   " muito grande e a geracao, demorada. Use --resumo para apenas conta-los.\n");
        fflush(stdout);
        codigo = gravarRelatorioHTML(saidaHTML, entrada, projeto, ordenacao, cpm, &ordem, contagem, &listados);
        if (codigo == RELATORIO_SUCESSO)
            printf("\nRelatorio HTML gerado: %s\n(tabela ordenada por ES, Gantt em SVG e %llu caminho(s)"
                   " critico(s) listados)\n", saidaHTML, listados.quantidade);
    } else {
        printf("\n");
        codigo = mostrarRelatorio(projeto, ordenacao, cpm, &ordem, contagem, stdout, &listados);
        if (codigo == RELATORIO_SUCESSO && modo == MODO_GANTT){
            printf("\n");
            codigo = mostrarGanttTexto(projeto, cpm, &ordem, stdout);
            if (codigo == RELATORIO_SUCESSO && (fflush(stdout) == EOF || ferror(stdout)))
                codigo = RELATORIO_ERRO_ESCRITA;
        }
    }
    liberarOrdemRelatorio(&ordem);

    switch (codigo){
        case RELATORIO_SUCESSO:
            return SAIDA_SUCESSO;
        case RELATORIO_ERRO_MEMORIA:
            fprintf(stderr, "Erro: memoria insuficiente na geracao do relatorio.\n");
            return SAIDA_MEMORIA;
        case RELATORIO_ERRO_MESMO_ARQUIVO:
            fprintf(stderr, "Erro: o relatorio HTML nao pode ser gravado sobre o arquivo de entrada.\n");
            return SAIDA_USO;
        case RELATORIO_ERRO_ABERTURA:
            fprintf(stderr, "Erro: nao foi possivel criar o arquivo de saida \"%s\" (temporario \"%s.tmp\").\n"
                    "O relatorio HTML NAO foi gerado.\n", saidaHTML, saidaHTML);
            return SAIDA_ESCRITA;
        case RELATORIO_ERRO_TEMPORARIO_EXISTE:
            fprintf(stderr, "Erro: o arquivo temporario \"%s.tmp\" ja existe (de outro programa ou de uma\n"
                    "execucao interrompida) e nao sera sobrescrito. Remova-o ou escolha outro nome de saida.\n"
                    "O relatorio HTML NAO foi gerado; nenhum arquivo foi alterado.\n", saidaHTML);
            return SAIDA_ESCRITA;
        case RELATORIO_ERRO_ESCRITA:
            if (modo == MODO_HTML){
                /* o .tmp so pode existir aqui se foi criado por esta execucao (A1)
                   e nao pode ser removido (em uso por outro processo) */
                size_t n = strlen(saidaHTML);
                char *temporario = (char *) malloc(n + 5);
                FILE *t;
                int restou = 0;
                if (temporario != NULL){
                    memcpy(temporario, saidaHTML, n);
                    memcpy(temporario + n, ".tmp", 5);
                    t = fopen(temporario, "rb");
                    if (t != NULL){ restou = 1; fclose(t); }
                    free(temporario);
                }
                fprintf(stderr, "Erro de escrita: o relatorio HTML NAO foi gerado (um relatorio anterior"
                        " com o mesmo nome nao foi alterado).\n");
                if (restou)
                    fprintf(stderr, "O temporario \"%s.tmp\" criado por esta execucao nao pode ser removido"
                            " (em uso?); remova-o manualmente.\n", saidaHTML);
                else
                    fprintf(stderr, "Nenhum arquivo temporario foi mantido.\n");
            }
            else
                fprintf(stderr, "Erro de escrita: a saida do relatorio ficou INCOMPLETA "
                        "(%llu caminho(s) enviados a saida).\n", listados.quantidade);
            return SAIDA_ESCRITA;
        default:
            fprintf(stderr, "Erro interno na geracao do relatorio (codigo %d).\n", codigo);
            return SAIDA_INTERNO;
    }
}

/* RF3: conta os caminhos criticos (DP, sem enumerar). Devolve o codigo de
   saida (SAIDA_SUCESSO se contou). */
int contarCaminhosApp(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpm,
                      pContagemCaminhos contagem, double *segundos){
    double t0 = relogioProjeto();
    int codigo = contarCaminhosCriticos(projeto, ordenacao, cpm, contagem);
    *segundos = relogioProjeto() - t0;
    if (codigo == CPM_ERRO_MEMORIA){
        fprintf(stderr, "Erro: memoria insuficiente na contagem dos caminhos criticos.\n");
        return SAIDA_MEMORIA;
    }
    if (codigo != CPM_SUCESSO){
        fprintf(stderr, "Erro interno na contagem dos caminhos criticos (codigo %d).\n", codigo);
        return SAIDA_INTERNO;
    }
    return SAIDA_SUCESSO;
}

/* RF6 (Fase 8): simula o atraso sobre o CPM original ja calculado (mesma
   ordenacao, sem Kahn), mostra a comparacao e libera o resultado. A duracao
   da tarefa e restaurada dentro de simularAtraso/mostrarSimulacao em todas
   as saidas; o arquivo de entrada nunca e reescrito. Devolve o codigo de
   saida do programa. */
int executarSimulacao(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpm,
                      const char *idAtraso, int atraso, int resumo){

    ResultadoSimulacao sim;
    double t0 = relogioProjeto();
    int codigo = simularAtraso(projeto, ordenacao, cpm, idAtraso, atraso, &sim);
    double t1 = relogioProjeto();

    switch (codigo){
        case SIMULACAO_SUCESSO:
            break;
        case SIMULACAO_ERRO_TAREFA_INEXISTENTE:
            fprintf(stderr, "Erro: a tarefa \"%s\" nao existe no projeto"
                    " (os ids diferenciam maiusculas de minusculas).\n", idAtraso);
            return SAIDA_USO;
        case SIMULACAO_ERRO_DURACAO_EXCEDIDA: {
            pTarefa t = buscarTarefa(projeto, idAtraso);
            fprintf(stderr, "Erro: o atraso %d faria a duracao da tarefa %s (%d) ultrapassar o limite de %d.\n",
                    atraso, idAtraso, t != NULL ? t->duracao : 0, INT_MAX);
            return SAIDA_USO;
        }
        case SIMULACAO_ERRO_MEMORIA:
            fprintf(stderr, "Erro: memoria insuficiente na simulacao do atraso.\n");
            return SAIDA_MEMORIA;
        default:
            fprintf(stderr, "Erro interno na simulacao do atraso (codigo %d).\n", codigo);
            return SAIDA_INTERNO;
    }

    if (resumo)
        printf("Tempo da simulacao (validacao, recalculo do CPM, contagens e comparacoes): %.4f s\n", t1 - t0);
    printf("\n");
    codigo = mostrarSimulacao(projeto, ordenacao, cpm, &sim, !resumo, stdout);
    liberarResultadoSimulacao(&sim);

    switch (codigo){
        case SIMULACAO_SUCESSO:
            return SAIDA_SUCESSO;
        case SIMULACAO_ERRO_MEMORIA:
            fprintf(stderr, "Erro: memoria insuficiente na apresentacao da simulacao.\n");
            return SAIDA_MEMORIA;
        case SIMULACAO_ERRO_ESCRITA:
            fprintf(stderr, "Erro de escrita: a saida da simulacao ficou INCOMPLETA"
                    " (o planejamento e o arquivo de entrada nao foram alterados).\n");
            return SAIDA_ESCRITA;
        default:
            fprintf(stderr, "Erro interno na apresentacao da simulacao (codigo %d).\n", codigo);
            return SAIDA_INTERNO;
    }
}

/* RF3: calcula o CPM sobre a ordenacao ja obtida, conta os caminhos
   criticos e chama o relatorio (RF4/RF5) ou o resumo; com --atraso, chama a
   simulacao (RF6). Devolve o codigo de saida do programa. */
int executarCPM(pDProjeto projeto, const ResultadoOrdenacao *ordenacao, int modo,
                const char *entrada, const char *saidaHTML, const char *idAtraso, int atraso){

    ResultadoCPM cpm;
    ContagemCaminhos contagem;
    double t0 = relogioProjeto(), segundosContagem;
    int codigo = calcularCPM(projeto, ordenacao, &cpm);
    double t1 = relogioProjeto();
    int saida;

    if (codigo == CPM_ERRO_MEMORIA){
        fprintf(stderr, "Erro: memoria insuficiente no calculo do CPM.\n");
        return SAIDA_MEMORIA;
    }
    if (codigo != CPM_SUCESSO){
        fprintf(stderr, "Erro interno no calculo do CPM (codigo %d).\n", codigo);
        return SAIDA_INTERNO;
    }

    if (modo == MODO_ATRASO || modo == MODO_ATRASO_RESUMO){
        /* RF6: sem relatorio da Fase 7 (evita duplica-lo); a simulacao conta
           os caminhos dos dois cenarios */
        if (modo == MODO_ATRASO_RESUMO)
            printf("Tempo do CPM: %.4f s\n", t1 - t0);
        saida = executarSimulacao(projeto, ordenacao, &cpm, idAtraso, atraso, modo == MODO_ATRASO_RESUMO);
        liberarResultadoCPM(&cpm);
        return saida;
    }

    saida = contarCaminhosApp(projeto, ordenacao, &cpm, &contagem, &segundosContagem);
    if (saida == SAIDA_SUCESSO && modo == MODO_RESUMO){
        /* --resumo (inalterado, D58/D78): totais e contagem; sem tabela, sem
           ordenacao por ES, sem enumeracao, sem Gantt */
        int criticas = contarTarefasCriticas(&cpm);
        printf("Tempo do CPM: %.4f s\n", t1 - t0);
        printf("\nResultado CPM (resumo):\n\n");
        printf("Duracao total: %lld unidades de tempo\n", cpm.duracaoTotal);
        printf("Tarefas criticas: %d\n", criticas);
        printf("Tarefas nao criticas: %d\n", cpm.quantidadeTarefas - criticas);
        printf("\nTempo da contagem de caminhos criticos: %.4f s\n", segundosContagem);
        printf("Caminhos criticos (contados, nao listados): ");
        escreverContagemCaminhos(stdout, &contagem);
        printf("\n");
    } else if (saida == SAIDA_SUCESSO){
        saida = executarRelatorio(projeto, ordenacao, &cpm, &contagem, modo, entrada, saidaHTML);
    }

    liberarResultadoCPM(&cpm);
    return saida;
}

int main(int argc, char *argv[]){

    int modo, resumo, atraso;
    const char *saidaHTML, *idAtraso;
    if (!lerArgumentos(argc, argv, &modo, &saidaHTML, &idAtraso, &atraso)){
        mostrarUso();
        return SAIDA_USO;
    }
    resumo = (modo == MODO_RESUMO || modo == MODO_ATRASO_RESUMO);

    /* o HTML nunca e gravado sobre o arquivo de entrada (nem o temporario):
       conferido pela IDENTIDADE dos arquivos, antes de qualquer trabalho */
    if (modo == MODO_HTML){
        size_t n = strlen(saidaHTML);
        char *temporario = (char *) malloc(n + 5);
        int mesmo;
        if (temporario == NULL){
            fprintf(stderr, "Erro: memoria insuficiente.\n");
            return SAIDA_MEMORIA;
        }
        memcpy(temporario, saidaHTML, n);
        memcpy(temporario + n, ".tmp", 5);
        mesmo = mesmoArquivoRelatorio(argv[1], saidaHTML) || mesmoArquivoRelatorio(argv[1], temporario);
        free(temporario);
        if (mesmo){
            fprintf(stderr, "Erro: o arquivo de saida \"%s\" (ou \"%s.tmp\") e o proprio arquivo de entrada.\n"
                    "Escolha outro nome para o relatorio HTML.\n", saidaHTML, saidaHTML);
            return SAIDA_USO;
        }
    }

    /* RF1: carregamento */
    ResultadoLeitura resultado;
    pDProjeto projeto = lerProjeto(argv[1], &resultado, stderr);
    if (projeto == NULL){
        fprintf(stderr, "Erro ao carregar o projeto: %s\n", resultado.mensagem);
        return resultado.codigo == PROJETO_ERRO_MEMORIA ? SAIDA_MEMORIA : SAIDA_ENTRADA;
    }

    printf("Projeto carregado com sucesso!\n\n");
    printf("Tarefas: %d\n", quantidadeTarefas(projeto));
    printf("Dependencias: %d\n", quantidadeDependencias(projeto));
    if (resultado.avisos > 0)
        printf("Avisos: %d dependencia(s) repetida(s) ignorada(s)\n", resultado.avisos);
    if (resumo)
        printf("Tempo de carregamento: %.4f s (tarefas %.4f s, dependencias %.4f s)\n",
               resultado.segundosTarefas + resultado.segundosDependencias,
               resultado.segundosTarefas, resultado.segundosDependencias);

    /* RF2: ordenacao topologica (biblioteca de grafo); a impressao fica aqui */
    ResultadoOrdenacao ordenacao;
    double t0 = relogioProjeto();
    int codigo = ordenacaoTopologica(projeto->grafo, &ordenacao);
    double t1 = relogioProjeto();
    int limite = resumo ? LIMITE_RESUMO : 0;
    int saida;

    if (codigo == GRAFO_SUCESSO){
        if (resumo)
            printf("Tempo da ordenacao topologica: %.4f s\n", t1 - t0);
        printf("\nOrdenacao topologica");
        if (resumo && ordenacao.quantidadeOrdenada > LIMITE_RESUMO)
            printf(" (%d tarefas; listagem abreviada)", ordenacao.quantidadeOrdenada);
        printf(":\n");
        mostrarSequenciaTarefas(ordenacao.ordem, ordenacao.quantidadeOrdenada, limite, stdout);
        printf("\n\nProjeto viavel: nenhuma dependencia circular.\n");

        /* RF3 (parte 1): so projetos viaveis chegam ao CPM */
        if (resumo)
            printf("\n");
        saida = executarCPM(projeto, &ordenacao, modo, argv[1], saidaHTML, idAtraso, atraso);
    } else if (codigo == GRAFO_CICLO){
        if (resumo)
            printf("Tempo da ordenacao topologica (com identificacao do ciclo): %.4f s\n", t1 - t0);
        printf("\nERRO: projeto inviavel.\n");
        printf("Foi encontrada uma dependencia circular.\n");
        printf("Tarefas que nao puderam ser ordenadas: %d de %d\n\n",
               ordenacao.quantidadeVertices - ordenacao.quantidadeOrdenada,
               ordenacao.quantidadeVertices);
        printf("Ciclo");
        if (resumo && ordenacao.quantidadeCiclo > LIMITE_RESUMO)
            printf(" (%d tarefas; listagem abreviada)", ordenacao.quantidadeCiclo - 1);
        printf(": ");
        mostrarSequenciaTarefas(ordenacao.ciclo, ordenacao.quantidadeCiclo, limite, stdout);
        printf("\n");
        saida = SAIDA_CICLO;      /* nao prossegue: sem CPM */
    } else if (codigo == GRAFO_ERRO_MEMORIA){
        fprintf(stderr, "Erro: memoria insuficiente na ordenacao topologica.\n");
        saida = SAIDA_MEMORIA;
    } else {
        fprintf(stderr, "Erro interno na ordenacao topologica (codigo %d).\n", codigo);
        saida = SAIDA_INTERNO;
    }

    liberarResultadoOrdenacao(&ordenacao);   /* antes do grafo */
    destruirProjeto(projeto);

    /* Fase 6 (D61): um erro de escrita pode aparecer so ao descarregar o
       buffer (ex.: --resumo, cuja saida cabe toda no buffer). Uma execucao
       que seria bem-sucedida nao termina com 0 se a saida nao foi escrita.
       Outros codigos (1 a 5) sao mantidos: ja indicam um problema. */
    if (saida == SAIDA_SUCESSO && (fflush(stdout) == EOF || ferror(stdout))){
        fprintf(stderr, "Erro de escrita na saida padrao: a saida ficou incompleta.\n");
        saida = SAIDA_ESCRITA;
    }
    return saida;
}
