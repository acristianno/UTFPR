#ifndef ESCALAR_TEMPO_RELATORIO_H
#define ESCALAR_TEMPO_RELATORIO_H

/* CRIADO (Projeto CPM, Fase 7 - RF5): conversao EXATA entre tempo e
   posicao grafica (coluna do Gantt em texto ou pixel do SVG), D72.

   Os tempos chegam a INT_MAX * V (ex.: 214.748.364.700.000), entao
   t * largura pode passar de LLONG_MAX: a multiplicacao direta e proibida.
   Tambem nao se usa double (53 bits de mantissa: arredondaria tempos acima
   de 2^53 e a mesma borda poderia cair em colunas diferentes).

   multiplicarDividirRelatorio(a, b, c) = floor(a * b / c) (ou o teto),
   com 0 <= a <= c, b >= 0, c > 0, calculado pelo metodo de Horner sobre os
   bits de b, mantendo  valor = q * c + resto  com 0 <= resto < c:
     - dobrar: q = 2q, resto = 2resto; se resto >= c: resto -= c, q++;
     - somar a (bit 1): resto += a;   se resto >= c: resto -= c, q++.
   Como resto < c <= LLONG_MAX e a <= c, 2*resto e resto + a ficam abaixo
   de 2^64 (unsigned long long): nenhuma conta transborda. O resultado e
   <= b. Custo: no maximo 63 iteracoes, independente de a, b e c (nunca
   proporcional a duracao total). */
long long multiplicarDividirRelatorio(long long a, long long b, long long c, int arredondarCima){

    unsigned long long q = 0, resto = 0, ua, uc;
    int bit;

    if (c <= 0 || a <= 0 || b <= 0)
        return 0;
    if (a >= c)
        return b;
    ua = (unsigned long long) a;
    uc = (unsigned long long) c;
    for (bit = 62; bit >= 0; bit--){
        q <<= 1;
        resto <<= 1;
        if (resto >= uc){ resto -= uc; q++; }
        if (((unsigned long long) b >> bit) & 1ULL){
            resto += ua;
            if (resto >= uc){ resto -= uc; q++; }
        }
    }
    if (arredondarCima && resto > 0)
        q++;
    return (long long) q;
}

/* posicao do tempo t (0 <= t <= total) numa escala de "largura" posicoes
   para o intervalo [0, total]: floor (ou teto) de t * largura / total.
   total <= 0 (projeto de duracao zero) ou t <= 0 -> 0; t >= total -> largura. */
int escalarTempoRelatorio(long long t, long long total, int largura, int arredondarCima){
    if (largura <= 0)
        return 0;
    return (int) multiplicarDividirRelatorio(t, largura, total, arredondarCima);
}

#endif
