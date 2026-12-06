#ifndef ESCAPE_HTML_H
#define ESCAPE_HTML_H

/* CRIADO (Projeto CPM, Fase 7): escrita SEGURA de textos do projeto (ids,
   descricoes, nome do arquivo) dentro do HTML e do SVG (texto e valores de
   atributos entre aspas).

   ESCAPE:   &  -> &amp;    <  -> &lt;    >  -> &gt;    "  -> &quot;    '  -> &#39;

   CODIFICACAO. O leitor (Fase 3, inalterado) preserva os bytes do arquivo,
   que pode estar em UTF-8 ou em Latin-1/Windows-1252. O documento gerado
   declara SEMPRE <meta charset="utf-8"> e e SEMPRE UTF-8 valido:
   - modo UTF-8 (todos os ids e descricoes sao UTF-8 valido): sequencias
     validas sao copiadas como estao;
   - modo Latin-1 (algum texto NAO e UTF-8 valido - um arquivo tem uma so
     codificacao, entao a decisao vale para o documento inteiro): cada
     byte >= 0x80 e lido como Latin-1, com a faixa 0x80-0x9F interpretada
     como Windows-1252 (como fazem os navegadores), e escrito como
     referencia numerica &#xHHHH; (o documento continua ASCII).
   - em modo UTF-8, um byte que nao inicia sequencia valida (ex.: no nome do
     arquivo) tambem e convertido como no modo Latin-1: nunca se escreve
     UTF-8 invalido.
   CONTROLE: tabulacao, LF e CR viram espaco; os demais caracteres de
   controle (0x00-0x1F, 0x7F e U+0080-U+009F) viram U+FFFD (proibidos em
   HTML). Byte nulo nao ocorre (o leitor recusa e o texto termina nele).

   Falhas de escrita marcam saida->erro = 1; depois disso nada mais e
   escrito (as funcoes devolvem 0). */

/* tamanho (1..4) da sequencia UTF-8 VALIDA que comeca em s, ou 0.
   Estrito: sem formas longas, sem substitutos (U+D800-U+DFFF), <= U+10FFFF.
   *codigo recebe o ponto de codigo. */
int sequenciaUTF8(const unsigned char *s, unsigned long *codigo){
    unsigned char b = s[0];
    if (b < 0x80){ *codigo = b; return 1; }
    if (b >= 0xC2 && b <= 0xDF){
        if ((s[1] & 0xC0) != 0x80) return 0;
        *codigo = ((unsigned long) (b & 0x1F) << 6) | (s[1] & 0x3F);
        return 2;
    }
    if (b >= 0xE0 && b <= 0xEF){
        unsigned char min = (b == 0xE0) ? 0xA0 : 0x80, max = (b == 0xED) ? 0x9F : 0xBF;
        if (s[1] < min || s[1] > max || (s[2] & 0xC0) != 0x80) return 0;
        *codigo = ((unsigned long) (b & 0x0F) << 12) | ((unsigned long) (s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        return 3;
    }
    if (b >= 0xF0 && b <= 0xF4){
        unsigned char min = (b == 0xF0) ? 0x90 : 0x80, max = (b == 0xF4) ? 0x8F : 0xBF;
        if (s[1] < min || s[1] > max || (s[2] & 0xC0) != 0x80 || (s[3] & 0xC0) != 0x80) return 0;
        *codigo = ((unsigned long) (b & 0x07) << 18) | ((unsigned long) (s[1] & 0x3F) << 12) |
                  ((unsigned long) (s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        return 4;
    }
    return 0;
}

/* 1 se o texto inteiro for UTF-8 valido (NULL conta como valido) */
int textoUTF8Valido(const char *texto){
    const unsigned char *s = (const unsigned char *) texto;
    unsigned long codigo;
    int n;
    if (texto == NULL)
        return 1;
    while (*s != '\0'){
        n = sequenciaUTF8(s, &codigo);
        if (n == 0)
            return 0;
        s += n;
    }
    return 1;
}

/* ponto de codigo de um byte 0x80-0xFF lido como Latin-1/Windows-1252
   (0 = indefinido no Windows-1252: vira U+FFFD) */
unsigned long codigoLatin1(unsigned char b){
    static const unsigned short cp1252[32] = {
        0x20AC, 0, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
        0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0,
        0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
        0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178 };
    if (b >= 0x80 && b <= 0x9F)
        return cp1252[b - 0x80] != 0 ? cp1252[b - 0x80] : 0xFFFD;
    return b;
}

/* escrita conferida de um trecho literal (ja seguro) */
int escreverHTML(pSaidaHTML saida, const char *literal){
    if (saida->erro)
        return 0;
    if (fputs(literal, saida->arquivo) == EOF){
        saida->erro = 1;
        return 0;
    }
    return 1;
}

int escreverFormatoHTML(pSaidaHTML saida, const char *formato, ...){
    va_list args;
    int n;
    if (saida->erro)
        return 0;
    va_start(args, formato);
    n = vfprintf(saida->arquivo, formato, args);
    va_end(args);
    if (n < 0){
        saida->erro = 1;
        return 0;
    }
    return 1;
}

/* escreve um texto escapado. limite > 0: no maximo "limite" caracteres
   (pontos de codigo), seguidos de reticencias se o texto for maior. */
int escreverTextoHTMLLimite(pSaidaHTML saida, const char *texto, int limite){

    const unsigned char *s = (const unsigned char *) texto;
    unsigned long codigo;
    int n, caracteres = 0, r = 1;
    char ref[16];

    if (saida->erro || texto == NULL)
        return saida->erro ? 0 : 1;

    while (*s != '\0' && r){
        if (limite > 0 && caracteres == limite){
            return escreverHTML(saida, "&#8230;");
        }
        n = (saida->latin1 || *s < 0x80) ? 0 : sequenciaUTF8(s, &codigo);
        if (*s < 0x80){
            switch (*s){
                case '&':  r = escreverHTML(saida, "&amp;");  break;
                case '<':  r = escreverHTML(saida, "&lt;");   break;
                case '>':  r = escreverHTML(saida, "&gt;");   break;
                case '"':  r = escreverHTML(saida, "&quot;"); break;
                case '\'': r = escreverHTML(saida, "&#39;");  break;
                case '\t': case '\n': case '\r':
                           r = escreverHTML(saida, " ");      break;
                default:
                    if (*s < 0x20 || *s == 0x7F)
                        r = escreverHTML(saida, "&#xFFFD;");
                    else if (fputc(*s, saida->arquivo) == EOF){
                        saida->erro = 1;
                        r = 0;
                    }
            }
            s++;
        } else if (n > 0){                       /* UTF-8 valido */
            if (codigo >= 0x80 && codigo <= 0x9F)
                r = escreverHTML(saida, "&#xFFFD;");       /* controle C1 */
            else if (fwrite(s, 1, (size_t) n, saida->arquivo) != (size_t) n){
                saida->erro = 1;
                r = 0;
            }
            s += n;
        } else {                                 /* Latin-1 / Windows-1252 */
            snprintf(ref, sizeof ref, "&#x%lX;", codigoLatin1(*s));
            r = escreverHTML(saida, ref);
            s++;
        }
        caracteres++;
    }
    return r && !saida->erro;
}

int escreverTextoHTML(pSaidaHTML saida, const char *texto){
    return escreverTextoHTMLLimite(saida, texto, 0);
}

#endif
