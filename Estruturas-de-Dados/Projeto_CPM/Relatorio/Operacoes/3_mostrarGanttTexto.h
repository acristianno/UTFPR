#ifndef MOSTRAR_GANTT_TEXTO_H
#define MOSTRAR_GANTT_TEXTO_H

/* CRIADO (Projeto CPM, Fase 7 - RF5): diagrama de Gantt em texto (D71).

   Uma linha por tarefa, na ordem do OrdemRelatorio (a mesma da tabela).
     #  tarefa critica            =  tarefa nao critica
     .  folga total (de EF a LF)  *  tarefa de duracao zero (marco, D74)
   Sufixo: "CRITICA" ou "folga N" (valor exato).

   ESCALA (D72). T = duracao total; W = colunas para o intervalo [0, T):
   - T <= 80: W = T, 1 coluna = 1 unidade de tempo (escala EXATA);
     a coluna c representa o intervalo semiaberto [c, c+1);
   - T > 80 : W = 80, escala proporcional APROXIMADA (informada no texto);
     a coluna c representa [c*T/80, (c+1)*T/80).
   Conversao tempo -> coluna por escalarTempoRelatorio (exata, sem overflow,
   O(1) por tempo, nunca proporcional a T).
   - tarefa com duracao > 0, intervalo [ES, EF): colunas de floor(ES*W/T)
     ate ceil(EF*W/T) - 1 (arredonda para FORA: a barra cobre todo o
     intervalo). Se o intervalo couber dentro de uma coluna, a barra ocupa
     1 coluna (tarefa muito curta nunca some). Com escala exata isso da
     exatamente as colunas ES .. EF-1;
   - folga (folga > 0): da coluna seguinte a barra (ou ao marco) ate
     ceil(LF*W/T) - 1, ao menos 1 coluna quando houver espaco;
   - duracao zero: '*' na coluna floor(ES*W/T). Uma tarefa de duracao zero
     no INSTANTE FINAL (ES = T) nao cabe em [0, T): para ela e reservada
     UMA coluna extra, depois da coluna W-1, que representa o instante T.
     A coluna extra so existe se houver algum marco em T (inclusive T = 0,
     quando todas as tarefas tem duracao zero: W = 0 e so ha a coluna
     extra). Nenhuma divisao por zero: T = 0 e tratado antes.
   Eixo: rotulos a cada 10 colunas (exata) ou 20 colunas (aproximada), com
   o menor tempo que cai na coluna (ceil(c*T/W)); os rotulos nunca se
   sobrepoem (T <= 80 tem ate 2 algarismos; T < 2^63 tem ate 19).

   FOLGA TOTAL x FOLGA LIVRE: os pontos mostram a folga TOTAL de cada
   tarefa (LF - EF), isto e, quanto ELA pode atrasar sozinha sem mudar o
   prazo. Nao significa que todas as tarefas possam usar suas folgas ao
   mesmo tempo: o atraso de uma consome a folga das sucessoras que dividem
   o mesmo caminho (a folga LIVRE, que nao afeta nenhuma sucessora, nao e
   mostrada).

   IDs: coluna de largura = maior id, limitada a 20; ids maiores aparecem
   cortados com "..." (sem partir um caractere UTF-8); o id completo esta
   na tabela, na mesma ordem de linhas.

   Buffers: a linha do grafico tem no maximo 81 colunas e o eixo no maximo
   81 + 20 caracteres: vetores locais de tamanho fixo COM limite provado
   (GANTT_TEXTO_LARGURA_MAXIMA); os textos (ids) sao escritos direto.
   Complexidade: O(V * W) = O(V) com W <= 81; nenhum laco proporcional a T.
   Escrita conferida (fprintf/fputs, ferror); devolve RELATORIO_SUCESSO,
   RELATORIO_ERRO_PARAMETRO (nada escrito) ou RELATORIO_ERRO_ESCRITA. */

#define GANTT_TEXTO_LARGURA_ID 20

/* escreve o id com largura fixa "largura" (corta com "..." se maior) */
int escreverIdGanttTexto(FILE *saida, const char *id, int largura){
    int n = larguraTextoRelatorio(id);
    if (n <= largura)
        return fprintf(saida, "%-*s", largura, id) >= 0;
    n = largura - 3;
    /* nao termina no meio de um caractere UTF-8 (bytes 10xxxxxx) */
    while (n > 0 && (((unsigned char) id[n]) & 0xC0) == 0x80)
        n--;
    return fprintf(saida, "%.*s...%*s", n, id, largura - 3 - n, "") >= 0;
}

int mostrarGanttTexto(pDProjeto projeto, const ResultadoCPM *cpm, const OrdemRelatorio *ordem, FILE *saida){

    char      linha[GANTT_TEXTO_LARGURA_MAXIMA + 2];
    char      eixo[GANTT_TEXTO_LARGURA_MAXIMA + 32];
    long long T;
    int       W, colunas, extra = 0, exata, espaco, largId = 5, i, c, ok;

    if (saida == NULL || conferirOrdemRelatorio(projeto, cpm, ordem) != RELATORIO_SUCESSO)
        return RELATORIO_ERRO_PARAMETRO;

    T     = cpm->duracaoTotal;
    exata = T <= GANTT_TEXTO_LARGURA_MAXIMA;
    W     = exata ? (int) T : GANTT_TEXTO_LARGURA_MAXIMA;
    for (i = 0; i < ordem->quantidade; i++){
        const TemposTarefa *tp = &cpm->tempos[ordem->vertices[i]->indice];
        int n = larguraTextoRelatorio(((pTarefa) ordem->vertices[i]->id)->id);
        if (tp->EF == tp->ES && tp->ES == T)
            extra = 1;                           /* marco no instante final */
        if (n > largId)
            largId = n;
    }
    if (largId > GANTT_TEXTO_LARGURA_ID)
        largId = GANTT_TEXTO_LARGURA_ID;
    colunas = W + extra;
    espaco  = exata ? 10 : 20;

    ok = fputs("DIAGRAMA DE GANTT\n\n", saida) != EOF;
    if (exata)
        ok = ok && fprintf(saida, "Escala: 1 coluna = 1 unidade de tempo (exata).\n") >= 0;
    else
        ok = ok && fprintf(saida, "Escala APROXIMADA: %d colunas para %lld unidades de tempo "
                                  "(1 coluna = cerca de %lld unidades);\n"
                                  "barras arredondadas para fora; valores exatos na tabela.\n",
                           W, T, T / W) >= 0;
    if (extra)
        ok = ok && fputs("A ultima coluna representa o instante final (marcos com ES = duracao total).\n", saida) != EOF;
    ok = ok && fputc('\n', saida) != EOF;

    /* eixo: rotulos (tempo no inicio da coluna) e regua */
    memset(eixo, ' ', sizeof eixo);
    for (c = 0; c < colunas; c += espaco){
        long long rotulo = (W == 0) ? 0 : multiplicarDividirRelatorio(c, T, W, 1);
        char numero[24];
        int  n = snprintf(numero, sizeof numero, "%lld", rotulo);
        memcpy(eixo + c, numero, (size_t) n);
    }
    for (i = (int) sizeof eixo - 1; i >= 0 && eixo[i] == ' '; i--)   /* corta espacos finais */
        ;
    eixo[i + 1] = '\0';
    ok = ok && fprintf(saida, "%-*s  %s\n", largId, "Tempo", eixo) >= 0;
    for (c = 0; c < colunas; c++)
        linha[c] = (c % espaco == 0) ? '+' : '-';
    linha[colunas] = '\0';
    ok = ok && fprintf(saida, "%-*s  %s\n", largId, "", linha) >= 0;

    /* uma linha por tarefa */
    for (i = 0; i < ordem->quantidade && ok; i++){
        pVertice v = ordem->vertices[i];
        const TemposTarefa *tp = &cpm->tempos[v->indice];
        int critica = tp->folga == 0, inicio, fim, fimFolga, ultima = -1;

        memset(linha, ' ', (size_t) colunas);
        linha[colunas] = '\0';
        if (tp->EF > tp->ES){                    /* barra [ES, EF) */
            inicio = escalarTempoRelatorio(tp->ES, T, W, 0);
            fim    = escalarTempoRelatorio(tp->EF, T, W, 1);
            if (fim <= inicio)
                fim = inicio + 1;
            for (c = inicio; c < fim; c++)
                linha[c] = critica ? '#' : '=';
        } else {                                 /* marco */
            inicio = (tp->ES >= T) ? W : escalarTempoRelatorio(tp->ES, T, W, 0);
            fim    = inicio + 1;
            linha[inicio] = '*';
        }
        if (tp->folga > 0){                      /* folga [EF, LF) */
            fimFolga = escalarTempoRelatorio(tp->LF, T, W, 1);
            if (fimFolga <= fim && fim < W)
                fimFolga = fim + 1;
            if (fimFolga > W)
                fimFolga = W;
            for (c = fim; c < fimFolga; c++)
                linha[c] = '.';
        }
        for (c = colunas - 1; c >= 0 && ultima < 0; c--)
            if (linha[c] != ' ')
                ultima = c;
        linha[ultima + 1] = '\0';                /* sem espacos no fim */

        ok = escreverIdGanttTexto(saida, ((pTarefa) v->id)->id, largId) &&
             fprintf(saida, "  %s%*s  ", linha, colunas - (ultima + 1), "") >= 0;
        if (ok && critica)
            ok = fputs("CRITICA\n", saida) != EOF;
        else if (ok)
            ok = fprintf(saida, "folga %lld\n", tp->folga) >= 0;
    }

    ok = ok && fprintf(saida, "\nLegenda: # tarefa critica   = tarefa nao critica   . folga total"
                              "   * tarefa de duracao zero (marco)\n"
                              "Barras: intervalo semiaberto [ES, EF); folga: de EF ate LF.\n"
                              "Duracao total: %lld unidades de tempo\n"
                              "Folga total: quanto a tarefa pode atrasar SOZINHA sem mudar o prazo;\n"
                              "as folgas de tarefas no mesmo caminho nao podem ser usadas todas ao mesmo tempo.\n",
                       T) >= 0;
    if (!ok || ferror(saida))
        return RELATORIO_ERRO_ESCRITA;
    return RELATORIO_SUCESSO;
}

#endif
