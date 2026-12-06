#ifndef GRAVAR_RELATORIO_HTML_H
#define GRAVAR_RELATORIO_HTML_H

/* CRIADO (Projeto CPM, Fase 7): grava o relatorio HTML num arquivo sem
   deixar um documento parcial com aparencia de final e sem destruir o
   arquivo de entrada.

   POLITICA
   1. o destino (e o temporario "<destino>.tmp") nao pode ser o arquivo de
      entrada: RELATORIO_ERRO_MESMO_ARQUIVO, nada e aberto nem alterado;
   2. o HTML e escrito em "<destino>.tmp", criado com abertura EXCLUSIVA
      (fopen "wbx", C11): se esse arquivo ja existir (de outro programa ou
      de uma execucao interrompida), devolve RELATORIO_ERRO_TEMPORARIO_EXISTE
      sem abrir, truncar nem remover nada; o usuario o remove ou escolhe outro
      nome (Fase 9B, achado A1). Cada escrita, o fflush, o ferror e o fclose
      sao conferidos;
   3. em QUALQUER falha posterior a criacao, o temporario (criado por esta
      chamada) e removido e o destino NAO e tocado (um
      relatorio anterior com o mesmo nome continua como estava);
   4. so depois de tudo escrito e fechado o temporario substitui o destino
      (rename). Arquivo HTML existente: e SUBSTITUIDO, mas somente por um
      relatorio completo. No Windows, rename nao substitui um arquivo
      existente: usa-se MoveFileExA(..., MOVEFILE_REPLACE_EXISTING), que
      substitui numa unica operacao; se falhar (ex.: outro processo usando
      o temporario ou o destino), o destino NAO e tocado, o temporario e
      removido (se possivel) e o erro e informado (Fase 9B, S1: antes o
      destino era removido e um 2o rename podia falhar, perdendo o
      relatorio anterior).
   Se o temporario proprio nao puder ser removido (em uso por outro
   processo), ele permanece; o chamador pode verificar sua existencia.
   Sem infraestrutura de arquivos: so fopen/fclose/remove/rename da
   biblioteca padrao (+ MoveFileExA no Windows) + a identificacao abaixo.

   IDENTIFICACAO DO MESMO ARQUIVO (mesmoArquivoRelatorio)
   Compara a IDENTIDADE dos arquivos, nao o texto dos caminhos:
   - Windows: numero de serie do volume + indice do arquivo
     (GetFileInformationByHandle). Reconhece caminhos relativos e
     absolutos, maiusculas/minusculas, "." e "..", barras "/" e "\",
     nomes curtos 8.3, links simbolicos e links fisicos (hard links);
   - outros sistemas: st_dev + st_ino de stat() (mesmas garantias POSIX).
   Se um dos arquivos nao existe (ou nao pode ser aberto para consulta),
   devolve 0: um destino inexistente nao pode ser a entrada, que existe.
   Limite: caminhos em unidades de rede que nao fornecem indice de arquivo
   podem nao ser identificados. */

#include <errno.h>

#ifdef _WIN32
#include <windows.h>

/* 1 e preenche a identidade se o arquivo existe; 0 caso contrario */
int identidadeArquivoRelatorio(const char *caminho, unsigned long identidade[3]){
    BY_HANDLE_FILE_INFORMATION info;
    int ok;
    HANDLE h = CreateFileA(caminho, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    ok = GetFileInformationByHandle(h, &info) != 0;
    CloseHandle(h);
    if (!ok)
        return 0;
    identidade[0] = info.dwVolumeSerialNumber;
    identidade[1] = info.nFileIndexHigh;
    identidade[2] = info.nFileIndexLow;
    return 1;
}

int mesmoArquivoRelatorio(const char *a, const char *b){
    unsigned long ia[3], ib[3];
    if (a == NULL || b == NULL || !identidadeArquivoRelatorio(a, ia) || !identidadeArquivoRelatorio(b, ib))
        return 0;
    return ia[0] == ib[0] && ia[1] == ib[1] && ia[2] == ib[2];
}

#else
#include <sys/stat.h>

int mesmoArquivoRelatorio(const char *a, const char *b){
    struct stat sa, sb;
    if (a == NULL || b == NULL || stat(a, &sa) != 0 || stat(b, &sb) != 0)
        return 0;
    return sa.st_dev == sb.st_dev && sa.st_ino == sb.st_ino;
}
#endif

/* ---------------------------------------------------------------------
   int gravarRelatorioHTML(destino, entrada, projeto, ordenacao, cpm, ordem,
                           contagem, listados)
   entrada: caminho do arquivo do projeto (protegido; tambem usado como
   titulo do relatorio; pode ser NULL). Retornos: os de gerarRelatorioHTML
   e ainda _MESMO_ARQUIVO, _TEMPORARIO_EXISTE ("<destino>.tmp" ja existe;
   nada alterado), _ABERTURA (temporario nao pode ser criado:
   diretorio inexistente, sem permissao...), _ESCRITA (inclusive fclose ou
   rename/MoveFileExA) e _MEMORIA (nome do temporario). */
int gravarRelatorioHTML(const char *destino, const char *entrada, pDProjeto projeto,
                        const ResultadoOrdenacao *ordenacao, const ResultadoCPM *cpm,
                        const OrdemRelatorio *ordem, const ContagemCaminhos *contagem,
                        pContagemCaminhos listados){

    char  *temporario;
    FILE  *arquivo;
    size_t n;
    int    codigo;

    iniciarContagemCaminhos(listados);
    if (destino == NULL || destino[0] == '\0')
        return RELATORIO_ERRO_PARAMETRO;

    n = strlen(destino);
    temporario = (char *) malloc(n + 5);
    if (temporario == NULL)
        return RELATORIO_ERRO_MEMORIA;
    memcpy(temporario, destino, n);
    memcpy(temporario + n, ".tmp", 5);

    if (entrada != NULL && (mesmoArquivoRelatorio(destino, entrada) || mesmoArquivoRelatorio(temporario, entrada))){
        free(temporario);
        return RELATORIO_ERRO_MESMO_ARQUIVO;
    }

    errno = 0;
    arquivo = fopen(temporario, "wbx");                /* exclusivo: nunca sobrescreve (A1) */
    if (arquivo == NULL){
        codigo = (errno == EEXIST) ? RELATORIO_ERRO_TEMPORARIO_EXISTE : RELATORIO_ERRO_ABERTURA;
        free(temporario);
        return codigo;
    }
    codigo = gerarRelatorioHTML(arquivo, projeto, ordenacao, cpm, ordem, contagem, entrada, listados);
    if (fclose(arquivo) != 0 && codigo == RELATORIO_SUCESSO)
        codigo = RELATORIO_ERRO_ESCRITA;

#ifdef _WIN32                                          /* substitui numa unica operacao (S1) */
    if (codigo == RELATORIO_SUCESSO && !MoveFileExA(temporario, destino, MOVEFILE_REPLACE_EXISTING))
#else                                                  /* POSIX: rename ja substitui */
    if (codigo == RELATORIO_SUCESSO && rename(temporario, destino) != 0)
#endif
        codigo = RELATORIO_ERRO_ESCRITA;
    if (codigo != RELATORIO_SUCESSO)
        remove(temporario);                            /* so o criado por esta chamada */
    free(temporario);
    return codigo;
}

#endif
