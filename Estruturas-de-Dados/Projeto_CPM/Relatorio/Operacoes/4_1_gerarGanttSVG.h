#ifndef GERAR_GANTT_SVG_H
#define GERAR_GANTT_SVG_H

/* CRIADO (Projeto CPM, Fase 7 - RF5): Gantt grafico em SVG embutido no
   HTML (D71, D73, D75). Sem JavaScript nem recursos externos.

   Geometria (pixels inteiros; T = duracao total):
   - area da escala: GANTT_SVG_LARGURA (1000) px, a partir de x = 180
     (coluna dos ids); x(t) = 180 + floor(t * 1000 / T), calculado por
     escalarTempoRelatorio (exato, sem overflow, sem double). T = 0: todos
     os tempos em x = 180;
   - linha i: y = 36 + 24*i; barras com 14 px de altura (y+5 .. y+19);
   - tarefa com duracao > 0: retangulo de x(ES) a x(EF), vermelho
     (#d92d20, critica) ou azul (#2f6fb2, nao critica). Largura minima de
     2 px: uma tarefa muito curta em relacao a T nunca desaparece (a
     quantidade de barras alargadas e informada: representacao aproximada);
   - folga > 0: retangulo cinza com contorno tracejado de x(EF) a x(LF)
     (folga TOTAL), largura minima 2 px;
   - duracao zero (D74): losango de 7 px de raio centrado em x(ES), mesma
     cor (critica/nao critica), seguido da folga, se houver;
   - eixo: marcas em multiplos de um passo redondo (1, 2 ou 5 x 10^k,
     no maximo 11 marcas) e no fim T, com os valores exatos;
   - id cortado em 22 caracteres na figura; <title> (dica do navegador) com
     id, descricao e os tempos exatos.
   Blocos (projetos grandes): no maximo GANTT_SVG_TAREFAS_POR_BLOCO (500)
   tarefas por <svg>, todos com a MESMA escala e o proprio eixo; nenhuma
   tarefa e omitida (altura de cada bloco <= 36 + 24*500 + 12 px, longe dos
   limites dos navegadores). Complexidade O(V) + tamanho da saida.

   Devolve o numero de barras alargadas (>= 0) ou -1 em erro de escrita. */

#define SVG_X0       180     /* inicio da escala (depois da coluna de ids) */
#define SVG_TOPO      36     /* altura do eixo */
#define SVG_LINHA     24     /* altura de cada tarefa */
#define SVG_MARGEM    40     /* margem direita (rotulo final, losangos em T) */

int xGanttSVG(long long t, long long T){
    return SVG_X0 + escalarTempoRelatorio(t, T, GANTT_SVG_LARGURA, 0);
}

/* passo "redondo" do eixo: o menor de 1, 2, 5 x 10^k que seja >= T/10
   (no maximo 11 marcas). Sem overflow: base*10 <= alvo <= T/10. */
long long passoEixoGanttSVG(long long T){
    long long alvo = T / 10 + (T % 10 != 0), base = 1;
    if (alvo < 1)
        alvo = 1;
    while (base <= alvo / 10)
        base *= 10;
    if (base >= alvo)     return base;
    if (2 * base >= alvo) return 2 * base;
    if (5 * base >= alvo) return 5 * base;
    return 10 * base;
}

/* linha vertical em x(t) e, se rotulo, o valor exato de t */
void marcaEixoGanttSVG(pSaidaHTML saida, long long t, long long T, int altura, int rotulo){
    int x = xGanttSVG(t, T);
    escreverFormatoHTML(saida, "<line class=\"g\" x1=\"%d\" y1=\"24\" x2=\"%d\" y2=\"%d\"/>", x, x, altura - 6);
    if (rotulo)
        escreverFormatoHTML(saida, "<text class=\"e\" x=\"%d\" y=\"16\">%lld</text>", x, t);
    escreverHTML(saida, "\n");
}

/* eixo de um bloco: marcas em 0, p, 2p, ... <= T (p = passo redondo) e
   SEMPRE no fim T. Se a ultima marca redonda ficar a menos de 90 px de T,
   ela perde o rotulo (fica so a linha) para os numeros nao se sobreporem.
   T = 0: so "0". Valores exatos; posicoes por xGanttSVG. */
void eixoGanttSVG(pSaidaHTML saida, long long T, int altura){
    long long passo, t, ultimo;
    marcaEixoGanttSVG(saida, 0, T, altura, 1);
    if (T <= 0)
        return;
    passo  = passoEixoGanttSVG(T);
    ultimo = (T / passo) * passo;               /* maior multiplo de passo <= T */
    for (t = passo; t <= ultimo; t += passo){   /* t + passo < 2^63: T < 2^62 */
        int rotulo = (t == T) || xGanttSVG(T, T) - xGanttSVG(t, T) >= 90;
        marcaEixoGanttSVG(saida, t, T, altura, rotulo);
    }
    if (ultimo < T)
        marcaEixoGanttSVG(saida, T, T, altura, 1);
}

int gerarGanttSVG(pSaidaHTML saida, const ResultadoCPM *cpm, const OrdemRelatorio *ordem){

    long long T = cpm->duracaoTotal;
    int largura = SVG_X0 + GANTT_SVG_LARGURA + SVG_MARGEM, alargadas = 0, i, inicioBloco;

    for (inicioBloco = 0; inicioBloco < ordem->quantidade || inicioBloco == 0; inicioBloco += GANTT_SVG_TAREFAS_POR_BLOCO){
        int fimBloco = inicioBloco + GANTT_SVG_TAREFAS_POR_BLOCO;
        if (fimBloco > ordem->quantidade)
            fimBloco = ordem->quantidade;
        int altura = SVG_TOPO + SVG_LINHA * (fimBloco - inicioBloco) + 12;

        if (ordem->quantidade > GANTT_SVG_TAREFAS_POR_BLOCO)
            escreverFormatoHTML(saida, "<p class=\"nota\">Tarefas %d a %d de %d (mesma escala).</p>\n",
                                inicioBloco + 1, fimBloco, ordem->quantidade);
        escreverFormatoHTML(saida, "<div class=\"gantt\"><svg xmlns=\"http://www.w3.org/2000/svg\" "
                                   "width=\"%d\" height=\"%d\" viewBox=\"0 0 %d %d\" role=\"img\" "
                                   "aria-label=\"Diagrama de Gantt\">\n", largura, altura, largura, altura);
        eixoGanttSVG(saida, T, altura);

        for (i = inicioBloco; i < fimBloco && !saida->erro; i++){
            pVertice v = ordem->vertices[i];
            pTarefa  t = (pTarefa) v->id;
            const TemposTarefa *tp = &cpm->tempos[v->indice];
            const char *classe = tp->folga == 0 ? "c" : "n";
            int y = SVG_TOPO + SVG_LINHA * (i - inicioBloco), x0, x1, fimBarra;

            escreverHTML(saida, "<g><title>");
            escreverTextoHTML(saida, t->id);
            escreverHTML(saida, " - ");
            escreverTextoHTML(saida, t->descricao);
            escreverFormatoHTML(saida, ": ES %lld, EF %lld, LS %lld, LF %lld, folga %lld%s</title>"
                                       "<text class=\"i\" x=\"6\" y=\"%d\">",
                                tp->ES, tp->EF, tp->LS, tp->LF, tp->folga,
                                tp->folga == 0 ? " (critica)" : "", y + 16);
            escreverTextoHTMLLimite(saida, t->id, 22);
            escreverHTML(saida, "</text>");

            x0 = xGanttSVG(tp->ES, T);
            if (tp->EF > tp->ES){
                x1 = xGanttSVG(tp->EF, T);
                if (x1 - x0 < 2){
                    x1 = x0 + 2;
                    alargadas++;
                }
                escreverFormatoHTML(saida, "<rect class=\"%s\" x=\"%d\" y=\"%d\" width=\"%d\" height=\"14\"/>",
                                    classe, x0, y + 5, x1 - x0);
                fimBarra = x1;
            } else {
                escreverFormatoHTML(saida, "<polygon class=\"%s\" points=\"%d,%d %d,%d %d,%d %d,%d\"/>",
                                    classe, x0, y + 5, x0 + 7, y + 12, x0, y + 19, x0 - 7, y + 12);
                fimBarra = x0;
            }
            if (tp->folga > 0){
                int xf = xGanttSVG(tp->LF, T);
                if (xf - fimBarra < 2)
                    xf = fimBarra + 2;
                escreverFormatoHTML(saida, "<rect class=\"f\" x=\"%d\" y=\"%d\" width=\"%d\" height=\"14\"/>",
                                    fimBarra, y + 5, xf - fimBarra);
            }
            escreverHTML(saida, "</g>\n");
        }
        escreverHTML(saida, "</svg></div>\n");
        if (ordem->quantidade == 0)
            break;
    }
    return saida->erro ? -1 : alargadas;
}

#endif
