#ifndef TEXTO_LEITURA_H
#define TEXTO_LEITURA_H

/* CRIADO (Projeto CPM, Fase 3): funcoes auxiliares de texto usadas por
   lerProjeto. Trabalham com bytes: textos em UTF-8 ou Latin-1 (acentos)
   passam sem alteracao. */

/* --------------------------- */
/* Le uma linha de qualquer comprimento (sem truncar).
   *texto e *capacidade formam um buffer reaproveitado entre as chamadas
   (comece com *texto = NULL; quem chama libera *texto no final).
   Remove o '\n' e um '\r' final (arquivos LF e CRLF).
   Retorna 1 (linha lida), 0 (fim do arquivo), -1 (sem memoria),
   -2 (erro de leitura do arquivo) ou -3 (byte nulo na linha: arquivo
   binario ou em UTF-16, por exemplo).
   Le byte a byte (getc) para poder detectar o byte nulo, que fgets + strlen
   nao distinguem do fim da string. */
int lerLinhaArquivo(FILE *arquivo, char **texto, size_t *capacidade){

    size_t usados = 0;
    int    c;

    if (*texto == NULL){
        *capacidade = 256;
        *texto = malloc(*capacidade);
        if (*texto == NULL)
            return -1;
    }

    while ((c = getc(arquivo)) != EOF && c != '\n'){
        if (c == '\0')
            return -3;
        if (usados + 1 >= *capacidade){
            /* buffer cheio: dobra (malloc + copia, para ser contado pelo
               verificador de memoria dos testes) */
            if (*capacidade > (size_t) INT_MAX / 2)
                return -1;
            char *maior = malloc(*capacidade * 2);
            if (maior == NULL)
                return -1;
            memcpy(maior, *texto, usados);
            free(*texto);
            *texto = maior;
            *capacidade *= 2;
        }
        (*texto)[usados++] = (char) c;
    }

    if (c == EOF){
        if (ferror(arquivo))
            return -2;
        if (usados == 0)
            return 0;                  /* fim do arquivo */
    }                                  /* senao: ultima linha sem '\n' */

    if (usados > 0 && (*texto)[usados - 1] == '\r')
        usados--;
    (*texto)[usados] = '\0';
    return 1;
}

/* --------------------------- */
int ehEspacoBranco(char c){
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

/* --------------------------- */
/* remove espacos do inicio e do fim, NO PROPRIO texto; retorna o novo inicio */
char* apararTexto(char *texto){
    while (ehEspacoBranco(*texto))
        texto++;
    char *fim = texto + strlen(texto);
    while (fim > texto && ehEspacoBranco(fim[-1]))
        fim--;
    *fim = '\0';
    return texto;
}

/* --------------------------- */
/* id valido: nao vazio e sem espacos, virgulas, ';' ou caracteres de
   controle (a virgula separa dependencias). Bytes >= 128 sao aceitos. */
int idTarefaValido(const char *id){
    if (*id == '\0')
        return 0;
    for ( ; *id != '\0'; id++){
        unsigned char c = (unsigned char) *id;
        if (c <= ' ' || c == 127 || c == ',' || c == ';')
            return 0;
    }
    return 1;
}

/* --------------------------- */
/* Converte a duracao validando o texto INTEIRO (sem atoi/sscanf):
   [+|-]digitos, sem espacos internos, sem casas decimais.
   Retorna PROJETO_SUCESSO (valor em *duracao), PROJETO_ERRO_DURACAO_INVALIDA
   (vazia ou nao numerica), PROJETO_ERRO_DURACAO_NEGATIVA ou
   PROJETO_ERRO_DURACAO_EXCEDIDA (> INT_MAX). "-0" vale 0. */
int converterDuracao(const char *texto, int *duracao){

    int negativo = 0;
    const char *p = texto;

    if (*p == '+' || *p == '-'){
        negativo = (*p == '-');
        p++;
    }
    if (*p == '\0')
        return PROJETO_ERRO_DURACAO_INVALIDA;

    const char *c;
    for (c = p; *c != '\0'; c++)
        if (*c < '0' || *c > '9')
            return PROJETO_ERRO_DURACAO_INVALIDA;

    long long valor = 0;
    int excedeu = 0;
    for (c = p; *c != '\0'; c++){
        valor = valor * 10 + (*c - '0');
        if (valor > INT_MAX){
            excedeu = 1;           /* continua so para saber o sinal */
            valor = (long long) INT_MAX + 1;
        }
    }

    if (negativo && valor != 0)
        return PROJETO_ERRO_DURACAO_NEGATIVA;
    if (excedeu)
        return PROJETO_ERRO_DURACAO_EXCEDIDA;
    *duracao = (int) valor;
    return PROJETO_SUCESSO;
}

#endif
