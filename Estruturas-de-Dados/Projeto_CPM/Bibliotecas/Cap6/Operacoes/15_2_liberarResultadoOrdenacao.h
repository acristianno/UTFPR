#ifndef LIBERAR_RESULTADO_ORDENACAO_H
#define LIBERAR_RESULTADO_ORDENACAO_H

/* CRIADO (Projeto CPM, Fase 4): libera os vetores de um ResultadoOrdenacao.

   Propriedade: os VETORES ordem e ciclo pertencem ao resultado; os VERTICES
   para os quais eles apontam continuam pertencendo ao grafo e NAO sao
   liberados aqui. A struct ResultadoOrdenacao em si pertence a quem a
   declarou (normalmente uma variavel local) e tambem nao e liberada.

   Depois da chamada o resultado fica vazio (ponteiros NULL, quantidades 0),
   entao chamar de novo e seguro. Aceita NULL. O(1). */
void liberarResultadoOrdenacao(pResultadoOrdenacao resultado){

    if (resultado == NULL)
        return;
    free(resultado->ordem);
    free(resultado->ciclo);
    resultado->ordem              = NULL;
    resultado->quantidadeOrdenada = 0;
    resultado->ciclo              = NULL;
    resultado->quantidadeCiclo    = 0;
}

#endif
