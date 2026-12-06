#ifndef STRUCTS_TABELA_HASH_H
#define STRUCTS_TABELA_HASH_H

/* ------------------------------- */
struct dTabelaHash{
   int               tamanho;     /* numero de baldes */
   int               quantidade;  /* numero de infos armazenadas */
   pDLista          *baldes;      /* vetor de listas; NULL = balde ainda vazio */
   FuncaoHash        fh;          /* usada em todas as operacoes da tabela */
   FuncaoComparacao  fc;          /* retorna 0 quando as infos sao iguais */
};

/* Observacao: diferente da lista, a tabela guarda fh e fc no descritor.
   A funcao hash precisa ser sempre a mesma para a tabela funcionar, por isso
   ela nao e passada a cada chamada. Os baldes sao criados sob demanda. */

#endif
