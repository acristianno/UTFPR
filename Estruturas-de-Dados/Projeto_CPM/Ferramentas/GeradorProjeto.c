/* Gerador de projetos aciclicos para testes de carga (Fase 3; reaproveitado
   no benchmark final da Fase 9).

   Uso: GeradorProjeto <quantidade> <arquivo> [dependenciasPorTarefa] [semente]
        padrao: 3 dependencias por tarefa, semente 1

   - ids textuais distintos "T1".."TN";
   - a tarefa Ti depende de ate k tarefas Tj com j < i, sorteadas sem
     repeticao: o grafo e aciclico por construcao e E ~ k * N;
   - duracoes sorteadas entre 0 e 10;
   - as linhas sao gravadas em ordem EMBARALHADA, de modo que muitas
     dependencias aparecem antes da tarefa referida (exercita as duas passadas);
   - mesma semente => mesmo arquivo (gerador xorshift proprio, portavel).
   Custo: O(N * k^2) com k pequeno (verificacao de repetidas), memoria O(N * k). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned long long estado = 88172645463325252ULL;
unsigned long long sorteio(void){
    estado ^= estado << 13;
    estado ^= estado >> 7;
    estado ^= estado << 17;
    return estado;
}

int main(int argc, char *argv[]){

    if (argc < 3 || argc > 5){
        fprintf(stderr, "Uso: %s <quantidade> <arquivo> [dependenciasPorTarefa] [semente]\n",
                argv[0]);
        return 2;
    }
    long n = strtol(argv[1], NULL, 10);
    int  k = (argc >= 4) ? atoi(argv[3]) : 3;
    unsigned long long semente = (argc >= 5) ? strtoull(argv[4], NULL, 10) : 1;
    if (n < 1 || n > 50000000L || k < 0 || k > 50){
        fprintf(stderr, "parametros invalidos (1 <= quantidade, 0 <= dependencias <= 50)\n");
        return 2;
    }
    estado ^= semente * 0x9E3779B97F4A7C15ULL;
    if (estado == 0) estado = 1;

    long *ordem = malloc((size_t) n * sizeof(long));
    long *preds = malloc((size_t) n * (size_t) (k > 0 ? k : 1) * sizeof(long));
    int  *nPreds = malloc((size_t) n * sizeof(int));
    if (ordem == NULL || preds == NULL || nPreds == NULL){
        fprintf(stderr, "memoria insuficiente\n");
        return 3;
    }

    long i, j;
    long totalArestas = 0;
    for (i = 0; i < n; i++){
        long *p = preds + i * k;
        nPreds[i] = 0;
        int tentativas = (i < k) ? (int) i : k;   /* nao ha mais que i anteriores */
        while (nPreds[i] < tentativas){
            long u = (long) (sorteio() % (unsigned long long) i);
            int repetida = 0, q;
            for (q = 0; q < nPreds[i]; q++) if (p[q] == u) repetida = 1;
            if (!repetida) p[nPreds[i]++] = u;
        }
        totalArestas += nPreds[i];
    }

    /* embaralhamento de Fisher-Yates da ordem de declaracao */
    for (i = 0; i < n; i++) ordem[i] = i;
    for (i = n - 1; i > 0; i--){
        j = (long) (sorteio() % (unsigned long long) (i + 1));
        long t = ordem[i]; ordem[i] = ordem[j]; ordem[j] = t;
    }

    FILE *f = fopen(argv[2], "wb");
    if (f == NULL){
        fprintf(stderr, "nao foi possivel criar '%s'\n", argv[2]);
        return 1;
    }
    fprintf(f, "# projeto gerado: %ld tarefas, %ld dependencias (aciclico)\n", n, totalArestas);
    fprintf(f, "# id ; descricao ; duracao ; dependencias\n");
    for (i = 0; i < n; i++){
        long t = ordem[i];
        int q;
        fprintf(f, "T%ld ; Tarefa gerada %ld ; %d ;", t + 1, t + 1, (int) (sorteio() % 11));
        for (q = 0; q < nPreds[t]; q++)
            fprintf(f, "%sT%ld", q == 0 ? " " : ",", preds[t * k + q] + 1);
        fputc('\n', f);
    }
    fclose(f);
    printf("%s: %ld tarefas, %ld dependencias\n", argv[2], n, totalArestas);

    free(ordem); free(preds); free(nPreds);
    return 0;
}
