#ifndef GERAR_RELATORIO_HTML_H
#define GERAR_RELATORIO_HTML_H

/* CRIADO (Projeto CPM, Fase 7 - RF4/RF5): relatorio em HTML autocontido
   (HTML + CSS embutido + SVG), D71, D75. Sem JavaScript, bibliotecas,
   CDN ou qualquer recurso externo: abre localmente, sem internet.

   Conteudo: titulo; resumo (duracao total, tarefas, dependencias,
   criticas, nao criticas, caminhos criticos); tabela ordenada por ES (a
   mesma ordem do texto; criticas destacadas); Gantt em SVG (4_1) com
   legenda e escala; TODOS os caminhos criticos (enumeracao da Fase 6,
   escrita incremental, D76) e a quantidade; marca de fim do relatorio.

   Textos do projeto: sempre por escreverTextoHTML (escape + codificacao,
   4_2). Numeros: %lld/%llu (valores exatos).

   int gerarRelatorioHTML(FILE *arquivo, projeto, ordenacao, cpm, ordem,
                          contagem, titulo, listados)
   - contagem: resultado de contarCaminhosCriticos para os mesmos dados
     (a quantidade e escrita ANTES da lista; aviso se >= 100.000 ou overflow);
   - titulo (pode ser NULL): normalmente o nome do arquivo de entrada;
   - listados (pode ser NULL): caminhos escritos.
   Retornos: RELATORIO_SUCESSO; _PARAMETRO (nada escrito); _ESCRITA (alguma
   escrita ou o fflush falhou: documento incompleto); _MEMORIA; _ENTRADAS;
   _CAMINHOS (listados != contados). Nao fecha o arquivo (ver 5_).

   Complexidade (S = soma dos tamanhos de ids e descricoes, P caminhos de
   comprimentos L_i, l = maior id): O(V + S) para codificacao, tabela e
   SVG; MAIS a enumeracao da Fase 6 (validacao O(V+E) + DFS que revisita
   um vertice por prefixo e percorre toda a sua lista de sucessores,
   inclusive arestas nao criticas: <= O(V + E + soma_i (L_i + graus do
   caminho i))); MAIS a escrita dos caminhos O(soma_i L_i * l). P pode ser
   exponencial em V: o custo acompanha o tamanho da saida (ARQUITETURA 4.9). */

/* ProcessarCaminho: "<li>A &rarr; C &rarr; E</li>" */
int escreverCaminhoHTML(pVertice const *caminho, int quantidade, void *contexto){
    pSaidaHTML saida = (pSaidaHTML) contexto;
    int i;
    if (saida == NULL || caminho == NULL || quantidade <= 0)
        return CPM_CAMINHO_ERRO;
    escreverHTML(saida, "<li>");
    for (i = 0; i < quantidade; i++){
        if (i > 0)
            escreverHTML(saida, " &rarr; ");
        escreverTextoHTML(saida, ((pTarefa) caminho[i]->id)->id);
    }
    escreverHTML(saida, "</li>\n");
    incrementarContagemCaminhos(&saida->numero);
    if (saida->erro || ferror(saida->arquivo))
        return CPM_CAMINHO_ERRO;
    return CPM_CAMINHO_CONTINUAR;
}

/* escreve uma ContagemCaminhos (exata, ou "mais de ULLONG_MAX") */
void escreverContagemHTML(pSaidaHTML saida, const ContagemCaminhos *c){
    if (c->overflow)
        escreverFormatoHTML(saida, "mais de %llu (excede o limite represent&aacute;vel)", ULLONG_MAX);
    else
        escreverFormatoHTML(saida, "%llu", c->quantidade);
}

/* 1 se algum id ou descricao nao for UTF-8 valido (documento em modo Latin-1) */
int projetoLatin1HTML(const OrdemRelatorio *ordem){
    int i;
    for (i = 0; i < ordem->quantidade; i++){
        pTarefa t = (pTarefa) ordem->vertices[i]->id;
        if (!textoUTF8Valido(t->id) || !textoUTF8Valido(t->descricao))
            return 1;
    }
    return 0;
}

#define CSS_RELATORIO_HTML \
"body{font-family:\"Segoe UI\",Roboto,Helvetica,Arial,sans-serif;color:#1f2328;background:#fff;" \
"max-width:1280px;margin:24px auto;padding:0 16px;line-height:1.45}\n" \
"h1{font-size:1.6em;margin:0 0 2px}\n" \
"h2{font-size:1.2em;margin:30px 0 10px;padding-bottom:4px;border-bottom:1px solid #d0d7de}\n" \
".sub,.nota{color:#59636e;font-size:.9em}\n" \
".sub{margin:0 0 8px}\n" \
".cards{display:flex;flex-wrap:wrap;gap:10px}\n" \
".card{border:1px solid #d0d7de;border-radius:6px;padding:8px 16px;min-width:130px}\n" \
".card span{display:block;color:#59636e;font-size:.82em}\n" \
".card b{font-size:1.4em;font-variant-numeric:tabular-nums}\n" \
".card.c b{color:#b42318}\n" \
"table{border-collapse:collapse;font-size:.9em}\n" \
"th,td{border:1px solid #d0d7de;padding:3px 9px;text-align:right;font-variant-numeric:tabular-nums}\n" \
"th{background:#f6f8fa}\n" \
"td.t,td.d,th.t,th.d{text-align:left}\n" \
"td.t{font-weight:600;word-break:break-all}\n" \
"tr.c td{background:#fdf0ef}\n" \
"tr.c td.t,td.s{color:#b42318}\n" \
".gantt{overflow-x:auto;border:1px solid #d0d7de;border-radius:6px;margin:8px 0;background:#fff}\n" \
".gantt svg{display:block}\n" \
"svg text{font-family:\"Segoe UI\",Roboto,Helvetica,Arial,sans-serif;font-size:12px;fill:#1f2328}\n" \
"svg text.e{fill:#59636e;font-size:11px;text-anchor:middle}\n" \
"svg line.g{stroke:#e1e4e8;stroke-width:1}\n" \
"svg .c{fill:#d92d20}\n" \
"svg .n{fill:#2f6fb2}\n" \
"svg .f{fill:#eceff3;stroke:#8c959f;stroke-width:1;stroke-dasharray:4 2}\n" \
".legenda{display:flex;flex-wrap:wrap;gap:18px;align-items:center;font-size:.9em}\n" \
".legenda svg{vertical-align:middle;margin-right:6px}\n" \
".aviso{background:#fff8c5;border:1px solid #d4a72c;border-radius:6px;padding:8px 12px}\n" \
"ol.caminhos{font-family:Consolas,\"Courier New\",monospace;font-size:.9em}\n" \
"ol.caminhos li{margin:2px 0}\n"

int gerarRelatorioHTML(FILE *arquivo, pDProjeto projeto, const ResultadoOrdenacao *ordenacao,
                       const ResultadoCPM *cpm, const OrdemRelatorio *ordem,
                       const ContagemCaminhos *contagem, const char *titulo,
                       pContagemCaminhos listados){

    SaidaHTML saida;
    ContagemCaminhos enumerados;
    int criticas, i, alargadas, codigo;
    long long T;

    iniciarContagemCaminhos(listados);
    if (arquivo == NULL || ordenacao == NULL || contagem == NULL ||
        conferirOrdemRelatorio(projeto, cpm, ordem) != RELATORIO_SUCESSO)
        return RELATORIO_ERRO_PARAMETRO;

    saida.arquivo = arquivo;
    saida.erro    = 0;
    saida.latin1  = projetoLatin1HTML(ordem);
    iniciarContagemCaminhos(&saida.numero);
    criticas = contarTarefasCriticas(cpm);
    T = cpm->duracaoTotal;

    /* cabecalho */
    escreverHTML(&saida, "<!DOCTYPE html>\n<html lang=\"pt-BR\">\n<head>\n<meta charset=\"utf-8\">\n"
                         "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
                         "<title>Relat&oacute;rio CPM");
    if (titulo != NULL){
        escreverHTML(&saida, " - ");
        escreverTextoHTML(&saida, titulo);
    }
    escreverHTML(&saida, "</title>\n<style>\n" CSS_RELATORIO_HTML "</style>\n</head>\n<body>\n"
                         "<h1>Relat&oacute;rio do projeto &ndash; Caminho Cr&iacute;tico (CPM)</h1>\n");
    if (titulo != NULL){
        escreverHTML(&saida, "<p class=\"sub\">Arquivo: ");
        escreverTextoHTML(&saida, titulo);
        escreverHTML(&saida, "</p>\n");
    }
    if (saida.latin1)
        escreverHTML(&saida, "<p class=\"nota\">Textos do arquivo lidos como Latin-1/Windows-1252 "
                             "(n&atilde;o s&atilde;o UTF-8 v&aacute;lido).</p>\n");

    /* resumo */
    escreverFormatoHTML(&saida, "<h2>Resumo</h2>\n<div class=\"cards\">\n"
                                "<div class=\"card\"><span>Dura&ccedil;&atilde;o total</span><b>%lld</b> unidades de tempo</div>\n"
                                "<div class=\"card\"><span>Tarefas</span><b>%d</b></div>\n"
                                "<div class=\"card\"><span>Depend&ecirc;ncias</span><b>%d</b></div>\n"
                                "<div class=\"card c\"><span>Tarefas cr&iacute;ticas</span><b>%d</b></div>\n"
                                "<div class=\"card\"><span>Tarefas n&atilde;o cr&iacute;ticas</span><b>%d</b></div>\n"
                                "<div class=\"card c\"><span>Caminhos cr&iacute;ticos</span><b>",
                        T, quantidadeTarefas(projeto), quantidadeDependencias(projeto),
                        criticas, cpm->quantidadeTarefas - criticas);
    escreverContagemHTML(&saida, contagem);
    escreverHTML(&saida, "</b></div>\n</div>\n");

    /* tabela */
    escreverHTML(&saida, "<h2>Tarefas</h2>\n<p class=\"nota\">Ordenadas pelo in&iacute;cio mais cedo (ES) "
                         "crescente; empates pela ordem topol&oacute;gica. Tarefa cr&iacute;tica = folga zero.</p>\n"
                         "<table>\n<thead><tr><th class=\"t\">Tarefa</th><th class=\"d\">Descri&ccedil;&atilde;o</th>"
                         "<th>Dura&ccedil;&atilde;o</th><th>ES</th><th>EF</th><th>LS</th><th>LF</th><th>Folga</th>"
                         "<th>Cr&iacute;tica</th></tr></thead>\n<tbody>\n");
    for (i = 0; i < ordem->quantidade && !saida.erro; i++){
        pVertice v = ordem->vertices[i];
        pTarefa  t = (pTarefa) v->id;
        const TemposTarefa *tp = &cpm->tempos[v->indice];
        escreverHTML(&saida, tp->folga == 0 ? "<tr class=\"c\"><td class=\"t\">" : "<tr><td class=\"t\">");
        escreverTextoHTML(&saida, t->id);
        escreverHTML(&saida, "</td><td class=\"d\">");
        escreverTextoHTML(&saida, t->descricao);
        escreverFormatoHTML(&saida, "</td><td>%d</td><td>%lld</td><td>%lld</td><td>%lld</td><td>%lld</td>"
                                    "<td>%lld</td><td%s</td></tr>\n",
                            t->duracao, tp->ES, tp->EF, tp->LS, tp->LF, tp->folga,
                            tp->folga == 0 ? " class=\"s\">Sim" : ">N&atilde;o");
    }
    escreverHTML(&saida, "</tbody>\n</table>\n");

    /* Gantt */
    escreverHTML(&saida, "<h2>Diagrama de Gantt</h2>\n<div class=\"legenda\">"
                         "<span><svg width=\"26\" height=\"14\"><rect class=\"c\" x=\"0\" y=\"0\" width=\"26\" height=\"14\"/></svg>Tarefa cr&iacute;tica</span>"
                         "<span><svg width=\"26\" height=\"14\"><rect class=\"n\" x=\"0\" y=\"0\" width=\"26\" height=\"14\"/></svg>Tarefa n&atilde;o cr&iacute;tica</span>"
                         "<span><svg width=\"26\" height=\"14\"><rect class=\"f\" x=\"0.5\" y=\"0.5\" width=\"25\" height=\"13\"/></svg>Folga total (EF at&eacute; LF)</span>"
                         "<span><svg width=\"16\" height=\"16\"><polygon class=\"c\" points=\"8,1 15,8 8,15 1,8\"/></svg>Dura&ccedil;&atilde;o zero (marco)</span>"
                         "</div>\n");
    if (T > 0)
        escreverFormatoHTML(&saida, "<p class=\"nota\">Escala proporcional: %d px para %lld unidades de tempo; "
                                    "barras no intervalo [ES, EF).</p>\n", GANTT_SVG_LARGURA, T);
    else
        escreverHTML(&saida, "<p class=\"nota\">Dura&ccedil;&atilde;o total zero: todas as tarefas s&atilde;o marcos no instante 0.</p>\n");
    alargadas = gerarGanttSVG(&saida, cpm, ordem);
    if (alargadas > 0)
        escreverFormatoHTML(&saida, "<p class=\"nota\">Representa&ccedil;&atilde;o aproximada: %d barra(s) menor(es) que "
                                    "2 px foram desenhadas com 2 px; os valores exatos est&atilde;o na tabela.</p>\n",
                            alargadas);
    escreverHTML(&saida, "<p class=\"nota\">A folga mostrada &eacute; a folga <b>total</b> de cada tarefa: quanto ela "
                         "pode atrasar sozinha sem mudar o prazo. Tarefas do mesmo caminho dividem essa folga; "
                         "n&atilde;o &eacute; poss&iacute;vel usar todas ao mesmo tempo.</p>\n");

    /* caminhos criticos: contagem antes, depois a lista incremental */
    escreverHTML(&saida, "<h2>Caminhos cr&iacute;ticos</h2>\n<p>Total de caminhos cr&iacute;ticos: <b>");
    escreverContagemHTML(&saida, contagem);
    escreverFormatoHTML(&saida, "</b>. Dura&ccedil;&atilde;o de cada caminho: <b>%lld</b>.</p>\n", T);
    if (contagem->overflow || contagem->quantidade >= RELATORIO_AVISO_CAMINHOS)
        escreverHTML(&saida, "<p class=\"aviso\">A quantidade de caminhos cr&iacute;ticos &eacute; muito grande: todos s&atilde;o "
                             "listados abaixo e o arquivo pode ficar muito extenso.</p>\n");
    escreverHTML(&saida, "<ol class=\"caminhos\">\n");
    if (saida.erro)
        return RELATORIO_ERRO_ESCRITA;

    codigo = codigoCaminhosRelatorio(enumerarCaminhosCriticos(projeto, ordenacao, cpm, escreverCaminhoHTML,
                                                              &saida, &enumerados));
    if (listados != NULL)
        *listados = saida.numero;
    if (saida.erro)
        return RELATORIO_ERRO_ESCRITA;
    if (codigo != RELATORIO_SUCESSO)
        return codigo;
    if (!caminhosConferemRelatorio(contagem, &saida.numero))
        return RELATORIO_ERRO_CAMINHOS;

    escreverHTML(&saida, "</ol>\n<p class=\"nota\">Fim do relat&oacute;rio.</p>\n</body>\n</html>\n");
    if (saida.erro || fflush(arquivo) == EOF || ferror(arquivo))
        return RELATORIO_ERRO_ESCRITA;
    return RELATORIO_SUCESSO;
}

#endif
