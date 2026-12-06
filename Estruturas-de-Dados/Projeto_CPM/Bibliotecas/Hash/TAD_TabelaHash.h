#ifndef TABELA_HASH_TAD_H
#define TABELA_HASH_TAD_H
/* CRIADO (Projeto CPM): tabela hash generica com encadeamento separado.
   Cada balde e uma lista do Cap3 (TAD_ListaLinear).

   Propriedade dos ponteiros:
   - a tabela e dona do vetor de baldes, dos descritores das listas-balde e
     dos nohs dessas listas;
   - a tabela NAO e dona das infos: guarda apenas referencias. Use
     destruirTabelaHash quando as infos pertencem a outra estrutura e
     destruirTabelaHashInfo quando a tabela for a unica dona delas.

   Complexidade: busca, inclusao e exclusao O(1) ESPERADO, supondo que a
   funcao hash espalhe bem as chaves e com fator de carga <= 3/4. No pior caso
   (todas as chaves no mesmo balde) as operacoes sao O(n). */

/*------------------------------------------*/
/* tipos de dados                           */
/*------------------------------------------*/
typedef struct dTabelaHash  DTabelaHash;
typedef DTabelaHash*        pDTabelaHash;

/* recebe a info e devolve o seu valor de hash (antes do modulo) */
typedef unsigned long (*FuncaoHash)(void *);

/* codigos de retorno de incluirInfoHash */
#define HASH_SUCESSO        1
#define HASH_JA_EXISTE      0
#define HASH_ERRO_MEMORIA  -1

/* tamanho usado quando o tamanho inicial informado for invalido (<= 0) */
#define HASH_TAMANHO_PADRAO      17
/* fator de carga maximo = NUMERADOR / DENOMINADOR (3/4) */
#define HASH_CARGA_NUMERADOR      3
#define HASH_CARGA_DENOMINADOR    4

/*------------------------------------------*/
/* operacoes                                */
/*------------------------------------------*/
pDTabelaHash criarTabelaHash        (int, FuncaoHash, FuncaoComparacao);
int          calcularIndiceHash     (pDTabelaHash, void *);

int          incluirInfoHash        (pDTabelaHash, void *);
void*        excluirInfoHash        (pDTabelaHash, void *);
void*        buscarInfoHash         (pDTabelaHash, void *);

int          redimensionarTabelaHash(pDTabelaHash, int);

void         destruirTabelaHash     (pDTabelaHash);
void         destruirTabelaHashInfo (pDTabelaHash, FuncaoLiberacao);

/* funcao auxiliar para chaves textuais (djb2) */
unsigned long hashString            (const char *);

#endif
