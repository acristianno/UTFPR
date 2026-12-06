/* Testes da tabela hash generica (Bibliotecas/Hash) - Fase 2.
   As infos sao textos (identificadores), como serao os ids das tarefas. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../Apoio/ContadorMemoria.h"   /* antes das bibliotecas */
#include "../Apoio/Verificacao.h"
#include "../../Bibliotecas/Hash/TabelaHash.h"

/* ---- funcoes do "usuario" da tabela ---- */
int comparaTexto(void *a, void *b){ return strcmp((char *) a, (char *) b); }
unsigned long hashTexto(void *a){ return hashString((char *) a); }
unsigned long hashConstante(void *a){ (void) a; return 7; }   /* tudo colide */

char *copiarTexto(const char *s){
    char *c = malloc(strlen(s) + 1);
    if (c != NULL) strcpy(c, s);
    return c;
}
long textosLiberados = 0;
void liberaTexto(void *p){ textosLiberados++; free(p); }

/* invariantes: soma dos baldes == quantidade, cada info esta no balde
   correto e o fator de carga respeita o limite (quando o crescimento nao falhou) */
int tabelaConsistente(pDTabelaHash t){
    int i, soma = 0;
    for (i = 0; i < t->tamanho; i++){
        pDLista b = t->baldes[i];
        if (b == NULL) continue;
        if (b->quantidade == 0) return 0;          /* balde vazio deveria ser NULL */
        pNoh atual = b->primeiro, ultimo = NULL;
        int n = 0;
        while (atual != NULL){
            if (calcularIndiceHash(t, atual->info) != i) return 0;
            ultimo = atual; atual = atual->prox; n++;
        }
        if (n != b->quantidade || b->ultimo != ultimo) return 0;
        soma += n;
    }
    return soma == t->quantidade;
}

char nomes[2000][12];

int main(void){
    int i, ok;
    pDTabelaHash t;

    printf("Teste da tabela hash (Hash)\n");
    for (i = 0; i < 2000; i++) sprintf(nomes[i], "id%d", i);

    secao("criacao, parametros invalidos e destruicao da tabela vazia");
    VERIFICA(criarTabelaHash(10, NULL, comparaTexto) == NULL, "fh NULL -> NULL");
    VERIFICA(criarTabelaHash(10, hashTexto, NULL) == NULL, "fc NULL -> NULL");
    t = criarTabelaHash(0, hashTexto, comparaTexto);
    VERIFICA(t != NULL && t->tamanho == HASH_TAMANHO_PADRAO && t->quantidade == 0, "tamanho padrao");
    VERIFICA(buscarInfoHash(t, "x") == NULL, "busca em tabela vazia");
    destruirTabelaHash(t);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");

    secao("inclusao, busca de existentes e inexistentes, redimensionamento");
    t = criarTabelaHash(1, hashTexto, comparaTexto);   /* comeca com 1 balde */
    ok = 1;
    for (i = 0; i < 1000; i++)
        if (incluirInfoHash(t, nomes[i]) != HASH_SUCESSO) ok = 0;
    VERIFICA(ok, "1000 inclusoes com sucesso");
    VERIFICA(t->quantidade == 1000, "quantidade == 1000");
    VERIFICA(t->tamanho > 1000, "tabela cresceu (redimensionamento automatico)");
    VERIFICA((long long) t->quantidade * 4 <= (long long) t->tamanho * 3, "fator de carga <= 3/4");
    VERIFICA(tabelaConsistente(t), "invariantes apos varios redimensionamentos");
    ok = 1;
    for (i = 0; i < 1000; i++){
        char chave[12];
        sprintf(chave, "id%d", i);              /* outra copia do mesmo texto */
        if (buscarInfoHash(t, chave) != nomes[i]) ok = 0;
    }
    VERIFICA(ok, "busca por conteudo devolve o ponteiro armazenado");
    VERIFICA(buscarInfoHash(t, "id1000") == NULL && buscarInfoHash(t, "") == NULL &&
             buscarInfoHash(t, "ID1") == NULL, "inexistentes retornam NULL");

    secao("identificadores duplicados");
    {
        char copia[12] = "id42";
        int  tam = t->tamanho;
        VERIFICA(incluirInfoHash(t, copia) == HASH_JA_EXISTE, "duplicado retorna HASH_JA_EXISTE");
        VERIFICA(t->quantidade == 1000 && t->tamanho == tam, "nada muda com duplicado");
        VERIFICA(buscarInfoHash(t, "id42") == nomes[42], "continua o ponteiro original");
    }

    secao("exclusao");
    ok = 1;
    for (i = 0; i < 1000; i += 2)
        if (excluirInfoHash(t, nomes[i]) != nomes[i]) ok = 0;
    VERIFICA(ok, "excluirInfoHash devolve a referencia armazenada");
    VERIFICA(t->quantidade == 500, "quantidade == 500");
    ok = 1;
    for (i = 0; i < 1000; i++)
        if ((buscarInfoHash(t, nomes[i]) != NULL) != (i % 2 == 1)) ok = 0;
    VERIFICA(ok, "pares removidos, impares presentes");
    VERIFICA(excluirInfoHash(t, "nao existe") == NULL, "excluir inexistente retorna NULL");
    VERIFICA(tabelaConsistente(t), "invariantes apos exclusoes");
    VERIFICA(redimensionarTabelaHash(t, 3) == 1 && t->tamanho == 3 && tabelaConsistente(t),
             "redimensionar para tamanho menor mantem tudo");
    ok = 1;
    for (i = 1; i < 1000; i += 2) if (buscarInfoHash(t, nomes[i]) != nomes[i]) ok = 0;
    VERIFICA(ok, "todos os 500 encontrados apos reduzir");
    destruirTabelaHash(t);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");

    secao("colisoes forcadas (funcao hash constante)");
    t = criarTabelaHash(4, hashConstante, comparaTexto);
    for (i = 0; i < 300; i++) incluirInfoHash(t, nomes[i]);
    VERIFICA(t->quantidade == 300, "300 incluidos no mesmo balde");
    VERIFICA(t->baldes[7 % t->tamanho]->quantidade == 300, "todos no mesmo balde");
    ok = 1;
    for (i = 0; i < 300; i++) if (buscarInfoHash(t, nomes[i]) != nomes[i]) ok = 0;
    VERIFICA(ok, "todos encontrados apesar das colisoes");
    VERIFICA(incluirInfoHash(t, "id5") == HASH_JA_EXISTE, "duplicado detectado no balde cheio");
    VERIFICA(buscarInfoHash(t, "id300") == NULL, "inexistente nao encontrado");
    VERIFICA(tabelaConsistente(t), "invariantes");
    destruirTabelaHash(t);
    VERIFICA(memVivos == 0, "nenhum bloco vivo");

    secao("propriedade das infos (destruirTabelaHash x destruirTabelaHashInfo)");
    t = criarTabelaHash(8, hashTexto, comparaTexto);
    for (i = 0; i < 100; i++) incluirInfoHash(t, copiarTexto(nomes[i]));
    long antes = memVivos;
    destruirTabelaHashInfo(t, liberaTexto);
    VERIFICA(textosLiberados == 100, "destruirTabelaHashInfo libera as 100 infos");
    VERIFICA(memVivos == 0 && antes > 100, "e toda a estrutura");
    {
        char *dono[10];
        t = criarTabelaHash(8, hashTexto, comparaTexto);
        for (i = 0; i < 10; i++){ dono[i] = copiarTexto(nomes[i]); incluirInfoHash(t, dono[i]); }
        destruirTabelaHash(t);
        VERIFICA(memVivos == 10, "destruirTabelaHash NAO libera as infos (10 vivas)");
        for (i = 0; i < 10; i++) free(dono[i]);
        VERIFICA(memVivos == 0 && memErros == 0, "infos liberadas uma unica vez pelo dono");
    }

    secao("falhas de alocacao em todas as posicoes possiveis");
    {
        long k, total;
        int sempreConsistente = 1, semVazamento = 1, todasEncontradas = 1;
        /* execucao sem falha para saber quantas alocacoes o cenario faz */
        memIniciarCenario(0);
        t = criarTabelaHash(1, hashTexto, comparaTexto);
        for (i = 0; i < 60; i++) incluirInfoHash(t, nomes[i]);
        destruirTabelaHash(t);
        total = memContador;
        for (k = 1; k <= total; k++){
            memIniciarCenario(k);
            t = criarTabelaHash(1, hashTexto, comparaTexto);
            if (t != NULL){
                int incluidas = 0, j;
                char *sucesso[60];
                for (i = 0; i < 60; i++)
                    if (incluirInfoHash(t, nomes[i]) == HASH_SUCESSO) sucesso[incluidas++] = nomes[i];
                if (!tabelaConsistente(t) || t->quantidade != incluidas) sempreConsistente = 0;
                for (j = 0; j < incluidas; j++)
                    if (buscarInfoHash(t, sucesso[j]) != sucesso[j]) todasEncontradas = 0;
                destruirTabelaHash(t);
            }
            if (memVivos != 0) semVazamento = 0;
        }
        memIniciarCenario(0);
        printf("    cenario com %ld alocacoes; cada uma delas foi forcada a falhar\n", total);
        VERIFICA(sempreConsistente, "tabela consistente apos qualquer falha (inclusive no redimensionamento)");
        VERIFICA(todasEncontradas, "toda inclusao bem-sucedida continua encontravel");
        VERIFICA(semVazamento, "nenhum vazamento em nenhum cenario de falha");
    }

    secao("distribuicao com 100.000 identificadores \"T0\"..\"T99999\"");
    {
        static char ids[100000][8];
        int maior = 0, usados = 0;
        t = criarTabelaHash(0, hashTexto, comparaTexto);
        for (i = 0; i < 100000; i++){ sprintf(ids[i], "T%d", i); incluirInfoHash(t, ids[i]); }
        for (i = 0; i < t->tamanho; i++){
            if (t->baldes[i] == NULL) continue;
            usados++;
            if (t->baldes[i]->quantidade > maior) maior = t->baldes[i]->quantidade;
        }
        printf("    baldes: %d | carga: %.3f | baldes ocupados: %d | media por balde ocupado: %.2f | maior balde: %d\n",
               t->tamanho, (double) t->quantidade / t->tamanho, usados,
               (double) t->quantidade / usados, maior);
        VERIFICA(t->quantidade == 100000 && tabelaConsistente(t), "100.000 incluidos e consistentes");
        VERIFICA(maior <= 16, "nenhum balde degenerado (maior balde pequeno)");
        destruirTabelaHash(t);
    }

    secao("verificador de memoria");
    VERIFICA(memErros == 0, "nenhum free invalido ou duplicado");
    VERIFICA(memVivos == 0, "nenhum vazamento ao final");
    printf("    alocacoes: %ld, liberacoes: %ld, falhas simuladas: %ld\n",
           memAlocacoes, memLiberacoes, memFalhasGeradas);

    memLiberarTabela();
    return resumoTestes("testeHash");
}
