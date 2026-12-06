#ifndef HEAP_TAD_H
#define HEAP_TAD_H
/* CRIADO (Projeto CPM, Fase 7): Heap Binario MINIMO generico, representado
   por vetor. Algoritmos do material da disciplina (apresentacao de Heaps):
   - propriedade de heap (p. 8): valor(pai(n)) <= valor(n);
   - representacao por vetor com raiz no indice 0 (p. 10):
       filho esquerdo = 2i + 1, filho direito = 2i + 2, pai = (i - 1) / 2;
   - extracao do minimo com sift-down / peneirar para baixo (p. 13);
   - construcao linear build-heap (p. 15): peneirarAbaixo em cada no
     interno, do ultimo (n/2 - 1) ate a raiz -> O(n).
   - empates: o heap NAO e estavel; quem precisa de ordem deterministica
     usa uma chave composta na funcao de comparacao (p. 6).
   Nao ha insercao (sift-up, p. 11): todos os elementos ja estao
   disponiveis quando o heap e construido, e o projeto nao precisa inserir.

   O heap NAO conhece tarefas, vertices, ES nem CPM: guarda void* e compara
   pela FuncaoComparacao recebida, que devolve < 0, 0 ou > 0 (a < b, a == b,
   a > b), como no Cap3.

   PROPRIEDADE DA MEMORIA
   - descritor (DHeap): alocado por criarHeap, liberado por destruirHeap;
   - VETOR de elementos: pertence a QUEM CHAMA. construirHeap NAO copia o
     vetor: o heap passa a trabalhar sobre ele (reorganizando suas posicoes
     enquanto constroi e extrai). Enquanto o heap estiver em uso, o chamador
     nao deve alterar nem liberar o vetor. O vetor continua sempre sendo uma
     permutacao dos MESMOS ponteiros: cada extracao guarda o minimo na
     posicao que sai do heap (como no heapsort), entao, depois de esvaziar,
     o vetor fica em ordem nao crescente. destruirHeap NAO libera o vetor;
   - ELEMENTOS apontados pelo vetor: pertencem a quem chama; o heap nunca
     os copia nem os libera (destruirHeap nao toca neles);
   - nenhuma alocacao por elemento: a unica alocacao e o descritor.
   - falha de alocacao: criarHeap devolve NULL e nada fica alocado.

   COMPLEXIDADE (n = quantidade de elementos)
   - criarHeap, heapVazio, destruirHeap: O(1);
   - peneirarAbaixo: O(log n) (desce no maximo a altura da arvore);
   - construirHeap: O(n) (p. 15: a soma das alturas dos nos e O(n));
   - extrairMinimo: O(log n);
   - n extracoes sucessivas (heapsort): O(n log n).
   Sem recursao. A aritmetica dos indices nao transborda: so se calcula
   2i + 1 quando i < n/2 (logo 2i + 1 <= n - 1) e 2i + 2 = esquerdo + 1 <= n. */

/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
typedef struct dHeap  DHeap;
typedef DHeap*        pDHeap;

/* mesmo tipo do Cap3/Cap6 (typedef identico e valido em C11): < 0, 0, > 0 */
typedef int (*FuncaoComparacao)(void *, void *);

/* codigos de retorno de construirHeap */
#define HEAP_SUCESSO           1
#define HEAP_ERRO_PARAMETRO   -1   /* heap/vetor NULL, quantidade < 0 ou elemento NULL */

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/
pDHeap criarHeap      (FuncaoComparacao);              /* NULL se faltar memoria ou fc NULL */
int    construirHeap  (pDHeap, void **elementos, int quantidade); /* build-heap O(n) sobre o vetor */
void   peneirarAbaixo (pDHeap, int indice);            /* sift-down a partir de indice */
void*  extrairMinimo  (pDHeap);                        /* menor elemento; NULL se vazio */
int    heapVazio      (pDHeap);                        /* 1 = vazio (ou NULL), 0 = nao */
void   destruirHeap   (pDHeap);                        /* so o descritor; aceita NULL */

#endif
