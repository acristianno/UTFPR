#ifndef HASH_STRING_H
#define HASH_STRING_H

/* ---------------------------
   Funcao hash djb2 (Daniel J. Bernstein) para textos: h = h * 33 + c.
   Simples e com boa distribuicao para identificadores curtos como "A",
   "T123". Serve de base para a FuncaoHash de quem usa a tabela, por exemplo:

     unsigned long hashVertice(void *v){
         return hashString(((pTarefa)((pVertice) v)->id)->id);
     }                                                             */
unsigned long hashString(const char *texto){

    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char) *texto++) != 0)
        h = h * 33 + (unsigned long) c;
    return h;
}

#endif
