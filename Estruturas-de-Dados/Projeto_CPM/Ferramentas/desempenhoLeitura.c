/* Medicao preliminar do carregamento de projetos (Fase 3, RF1).
   NAO substitui o benchmark final do CPM (Fase 9).

   Uso: desempenhoLeitura <arquivo1> [arquivo2 ...]
        (arquivos criados por GeradorProjeto; ver "mingw32-make desempenho-leitura")

   Para cada arquivo mede SEPARADAMENTE (nenhuma impressao de tarefas):
   - 1a passada: leitura do arquivo + validacao + cadastro das tarefas;
   - 2a passada: processamento das dependencias (arestas);
   - total do lerProjeto (inclui abrir o arquivo e liberar a lista temporaria);
   - destruirProjeto.
   Cada coluna e o MENOR valor entre REPETICOES execucoes. */
#include "../Projeto/Projeto.h"

#define REPETICOES 5

int main(int argc, char *argv[]){

    if (argc < 2){
        fprintf(stderr, "Uso: %s <arquivo1> [arquivo2 ...]\n", argv[0]);
        return 2;
    }

    printf("Carregamento de projetos (menor de %d repeticoes, segundos)\n\n", REPETICOES);
    printf("%9s %9s %11s %13s %11s %11s %11s\n",
           "tarefas", "deps", "1a passada", "2a passada", "total", "destruir", "us/(V+E)");

    int a;
    for (a = 1; a < argc; a++){
        double melhorT = 1e30, melhorD = 1e30, melhorTotal = 1e30, melhorDestr = 1e30;
        int v = 0, e = 0, r;
        for (r = 0; r < REPETICOES; r++){
            ResultadoLeitura res;
            double t0 = relogioProjeto();
            pDProjeto p = lerProjeto(argv[a], &res, NULL);
            double t1 = relogioProjeto();
            if (p == NULL){
                fprintf(stderr, "%s: %s\n", argv[a], res.mensagem);
                return 1;
            }
            v = quantidadeTarefas(p);
            e = quantidadeDependencias(p);
            double t2 = relogioProjeto();
            destruirProjeto(p);
            double t3 = relogioProjeto();

            if (res.segundosTarefas      < melhorT)     melhorT     = res.segundosTarefas;
            if (res.segundosDependencias < melhorD)     melhorD     = res.segundosDependencias;
            if (t1 - t0                  < melhorTotal) melhorTotal = t1 - t0;
            if (t3 - t2                  < melhorDestr) melhorDestr = t3 - t2;
        }
        printf("%9d %9d %11.4f %13.4f %11.4f %11.4f %11.3f\n", v, e, melhorT, melhorD,
               melhorTotal, melhorDestr, melhorTotal * 1e6 / (double) (v + e));
    }
    return 0;
}
