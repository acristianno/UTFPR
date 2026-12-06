#ifndef LER_PROJETO_H
#define LER_PROJETO_H

/* CRIADO (Projeto CPM, Fase 3): RF1 - leitura do arquivo de entrada.

   Formato (uma tarefa por linha, 4 campos separados por ';'):
       id ; descricao ; duracao ; dependencias (separadas por virgula)
   Linhas vazias e linhas cujo primeiro caractere nao branco e '#' sao
   ignoradas. Espacos nas bordas de cada campo sao removidos.

   Duas passadas, para aceitar dependencias de tarefas declaradas depois:
   1a) le o arquivo uma unica vez: valida os campos, cadastra cada tarefa
       (vertice; id duplicado detectado pela tabela hash) e guarda o texto
       do campo de dependencias numa lista temporaria (com a linha);
   2a) percorre a lista temporaria e cria as arestas dep -> tarefa; cada
       dependencia e localizada pela tabela hash (O(1) esperado).
   A lista temporaria evita reler e revalidar o arquivo; custa memoria
   proporcional ao texto das dependencias e e liberada ao final.

   Complexidade (analise do codigo): O(tamanho do arquivo + V + E) esperado.

   Em qualquer erro, tudo o que foi alocado e liberado, o arquivo e fechado
   e a funcao devolve NULL (nunca um projeto parcial). */

/* --------------------------- */
/* item da lista temporaria da 2a passada (uma alocacao: texto embutido) */
typedef struct dependenciasPendentes{
    pTarefa tarefa;            /* referencia (a tarefa pertence ao grafo) */
    int     linha;
    char    texto[];           /* campo de dependencias, ja aparado */
} DependenciasPendentes;
typedef DependenciasPendentes* pDependenciasPendentes;

/* FuncaoLiberacao dos itens pendentes. Uma funcao (e nao o nome "free"
   direto) para que o free passe pela macro do verificador de memoria. */
void liberarDependenciasPendentes(void *info){
    free(info);
}

/* relogio de alta resolucao (C11), em segundos */
/* so informativo: se o relogio falhar devolve 0 e a leitura segue igual */
double relogioProjeto(void){
    struct timespec ts = {0, 0};
    if (timespec_get(&ts, TIME_UTC) == 0)
        return 0.0;
    return (double) ts.tv_sec + (double) ts.tv_nsec / 1e9;
}

/* --------------------------- */
void definirResultadoLeitura(pResultadoLeitura r, int codigo, int linha,
                             const char *formato, ...){
    r->codigo = codigo;
    r->linha  = linha;
    int n = 0;
    if (linha > 0)
        n = snprintf(r->mensagem, sizeof r->mensagem, "Linha %d: ", linha);
    va_list argumentos;
    va_start(argumentos, formato);
    vsnprintf(r->mensagem + n, sizeof r->mensagem - n, formato, argumentos);
    va_end(argumentos);
}

/* --------------------------- */
/* valida e cadastra a tarefa de uma linha ja sem comentario/linha vazia.
   Retorna PROJETO_SUCESSO ou um codigo de erro (resultado preenchido). */
int processarLinhaTarefa(pDProjeto projeto, pDLista pendentes, char *linha,
                         int numeroLinha, pResultadoLeitura r){

    /* separa os campos no proprio buffer */
    char *campos[4];
    int quantidadeCampos = 1;
    char *p;
    campos[0] = linha;
    for (p = linha; *p != '\0'; p++){
        if (*p == ';'){
            if (quantidadeCampos < 4)
                campos[quantidadeCampos] = p + 1;
            quantidadeCampos++;
            *p = '\0';
        }
    }
    if (quantidadeCampos != 4){
        definirResultadoLeitura(r, PROJETO_ERRO_CAMPOS, numeroLinha,
            "esperados 4 campos separados por ';' (id ; descricao ; duracao ; "
            "dependencias), encontrados %d", quantidadeCampos);
        return r->codigo;
    }

    char *id        = apararTexto(campos[0]);
    char *descricao = apararTexto(campos[1]);
    char *duracao   = apararTexto(campos[2]);
    char *deps      = apararTexto(campos[3]);

    if (*id == '\0'){
        definirResultadoLeitura(r, PROJETO_ERRO_ID_VAZIO, numeroLinha,
                                "id da tarefa vazio");
        return r->codigo;
    }
    if (!idTarefaValido(id)){
        definirResultadoLeitura(r, PROJETO_ERRO_ID_INVALIDO, numeroLinha,
            "id '%s' invalido (nao pode conter espacos, virgulas ou "
            "caracteres de controle)", id);
        return r->codigo;
    }
    if (*descricao == '\0'){
        definirResultadoLeitura(r, PROJETO_ERRO_DESCRICAO_VAZIA, numeroLinha,
                                "descricao da tarefa '%s' vazia", id);
        return r->codigo;
    }

    int valor = 0;
    int codigo = converterDuracao(duracao, &valor);
    if (codigo != PROJETO_SUCESSO){
        if (codigo == PROJETO_ERRO_DURACAO_NEGATIVA)
            definirResultadoLeitura(r, codigo, numeroLinha,
                "duracao '%s' da tarefa '%s' e negativa", duracao, id);
        else if (codigo == PROJETO_ERRO_DURACAO_EXCEDIDA)
            definirResultadoLeitura(r, codigo, numeroLinha,
                "duracao '%s' da tarefa '%s' excede o maximo (%d)", duracao, id, INT_MAX);
        else if (*duracao == '\0')
            definirResultadoLeitura(r, codigo, numeroLinha,
                "duracao da tarefa '%s' vazia", id);
        else
            definirResultadoLeitura(r, codigo, numeroLinha,
                "duracao '%s' da tarefa '%s' nao e um numero inteiro", duracao, id);
        return codigo;
    }

    codigo = incluirTarefa(projeto, id, descricao, valor);
    if (codigo == PROJETO_ERRO_ID_DUPLICADO){
        definirResultadoLeitura(r, codigo, numeroLinha,
                                "id '%s' duplicado (ja declarado antes)", id);
        return codigo;
    }
    if (codigo != PROJETO_SUCESSO){
        definirResultadoLeitura(r, PROJETO_ERRO_MEMORIA, numeroLinha,
                                "memoria insuficiente");
        return PROJETO_ERRO_MEMORIA;
    }

    if (*deps == '\0')
        return PROJETO_SUCESSO;          /* sem dependencias: nada a guardar */

    size_t tamanho = strlen(deps);
    pDependenciasPendentes pendente = malloc(sizeof(DependenciasPendentes) + tamanho + 1);
    if (pendente == NULL || !incluirInfo(pendentes, pendente)){
        free(pendente);
        definirResultadoLeitura(r, PROJETO_ERRO_MEMORIA, numeroLinha,
                                "memoria insuficiente");
        return PROJETO_ERRO_MEMORIA;
    }
    pendente->tarefa = buscarTarefa(projeto, id);   /* O(1) esperado */
    pendente->linha  = numeroLinha;
    memcpy(pendente->texto, deps, tamanho + 1);
    return PROJETO_SUCESSO;
}

/* --------------------------- */
/* 1a passada: le todas as linhas e cadastra as tarefas */
int primeiraPassadaProjeto(FILE *arquivo, pDProjeto projeto, pDLista pendentes,
                           pResultadoLeitura r){

    char  *buffer = NULL;
    size_t capacidade = 0;
    int    numeroLinha = 0;
    int    lida = 0;
    int    codigo = PROJETO_SUCESSO;

    while (codigo == PROJETO_SUCESSO &&
           (lida = lerLinhaArquivo(arquivo, &buffer, &capacidade)) == 1){
        numeroLinha++;
        char *linha = buffer;
        /* marca de ordem de bytes UTF-8 (Bloco de Notas do Windows) */
        if (numeroLinha == 1 && (unsigned char) linha[0] == 0xEF &&
            (unsigned char) linha[1] == 0xBB && (unsigned char) linha[2] == 0xBF)
            linha += 3;
        linha = apararTexto(linha);
        if (*linha == '\0' || *linha == '#')
            continue;
        codigo = processarLinhaTarefa(projeto, pendentes, linha, numeroLinha, r);
    }
    r->linhasLidas = numeroLinha;

    if (codigo == PROJETO_SUCESSO && lida == -1){
        definirResultadoLeitura(r, PROJETO_ERRO_MEMORIA, numeroLinha + 1,
                                "memoria insuficiente para ler a linha");
        codigo = PROJETO_ERRO_MEMORIA;
    }
    else if (codigo == PROJETO_SUCESSO && lida == -2){
        definirResultadoLeitura(r, PROJETO_ERRO_ARQUIVO, numeroLinha + 1,
                                "erro de leitura do arquivo");
        codigo = PROJETO_ERRO_ARQUIVO;
    }
    else if (codigo == PROJETO_SUCESSO && lida == -3){
        definirResultadoLeitura(r, PROJETO_ERRO_ARQUIVO_INVALIDO, numeroLinha + 1,
            "byte nulo (0x00) encontrado: arquivo binario ou em codificacao nao "
            "suportada (ex.: UTF-16); salve-o como texto UTF-8 ou ANSI");
        codigo = PROJETO_ERRO_ARQUIVO_INVALIDO;
    }
    free(buffer);
    return codigo;
}

/* --------------------------- */
/* 2a passada: cria as arestas a partir da lista temporaria */
int segundaPassadaProjeto(pDProjeto projeto, pDLista pendentes,
                          pResultadoLeitura r, FILE *avisos){

    pNoh atual;
    for (atual = pendentes->primeiro; atual != NULL; atual = atual->prox){
        pDependenciasPendentes pendente = (pDependenciasPendentes) atual->info;
        char *inicio = pendente->texto;
        int   fimDoCampo = 0;

        while (!fimDoCampo){
            char *virgula = strchr(inicio, ',');
            if (virgula == NULL) fimDoCampo = 1;
            else                 *virgula = '\0';

            char *dep = apararTexto(inicio);
            if (*dep == '\0'){
                definirResultadoLeitura(r, PROJETO_ERRO_DEPENDENCIA_VAZIA, pendente->linha,
                    "lista de dependencias da tarefa '%s' tem um item vazio "
                    "(virgula sobrando)", pendente->tarefa->id);
                return r->codigo;
            }

            int codigo = incluirDependencia(projeto, dep, pendente->tarefa->id);
            if (codigo == PROJETO_AVISO_DEPENDENCIA_REPETIDA){
                r->avisos++;
                if (avisos != NULL)
                    fprintf(avisos, "Aviso (linha %d): dependencia '%s' repetida na "
                            "tarefa '%s'; ignorada\n", pendente->linha, dep,
                            pendente->tarefa->id);
            }
            else if (codigo == PROJETO_ERRO_TAREFA_INEXISTENTE){
                definirResultadoLeitura(r, PROJETO_ERRO_DEPENDENCIA_INEXISTENTE,
                    pendente->linha, "tarefa '%s' depende de '%s', que nao existe",
                    pendente->tarefa->id, dep);
                return r->codigo;
            }
            else if (codigo != PROJETO_SUCESSO){
                definirResultadoLeitura(r, PROJETO_ERRO_MEMORIA, pendente->linha,
                                        "memoria insuficiente");
                return PROJETO_ERRO_MEMORIA;
            }
            if (!fimDoCampo)
                inicio = virgula + 1;
        }
    }
    return PROJETO_SUCESSO;
}

/* --------------------------- */
pDProjeto lerProjeto(const char *caminho, pResultadoLeitura resultado, FILE *avisos){

    ResultadoLeitura local;
    pResultadoLeitura r = (resultado != NULL) ? resultado : &local;
    r->codigo = PROJETO_SUCESSO;
    r->linha  = 0;
    r->mensagem[0] = '\0';
    r->linhasLidas = 0;
    r->avisos = 0;
    r->segundosTarefas = 0;
    r->segundosDependencias = 0;

    double t0 = relogioProjeto();

    /* "rb": o '\r' dos arquivos CRLF e tratado por lerLinhaArquivo, igual
       em Windows e Linux */
    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL){
        definirResultadoLeitura(r, PROJETO_ERRO_ARQUIVO, 0,
                                "nao foi possivel abrir o arquivo '%s'", caminho);
        return NULL;
    }

    pDProjeto projeto  = criarProjeto();
    pDLista   pendentes = criarLista();
    int codigo;

    if (projeto == NULL || pendentes == NULL){
        definirResultadoLeitura(r, PROJETO_ERRO_MEMORIA, 0, "memoria insuficiente");
        codigo = PROJETO_ERRO_MEMORIA;
    }
    else
        codigo = primeiraPassadaProjeto(arquivo, projeto, pendentes, r);
    fclose(arquivo);

    if (codigo == PROJETO_SUCESSO && quantidadeTarefas(projeto) == 0){
        definirResultadoLeitura(r, PROJETO_ERRO_ARQUIVO_VAZIO, 0,
            "o arquivo '%s' nao contem nenhuma tarefa", caminho);
        codigo = PROJETO_ERRO_ARQUIVO_VAZIO;
    }

    double t1 = relogioProjeto();
    r->segundosTarefas = t1 - t0;

    if (codigo == PROJETO_SUCESSO){
        codigo = segundaPassadaProjeto(projeto, pendentes, r, avisos);
        r->segundosDependencias = relogioProjeto() - t1;
    }

    /* a lista temporaria e dona dos itens pendentes */
    if (pendentes != NULL){
        destruirListaInfo(pendentes, liberarDependenciasPendentes);
        free(pendentes);
    }

    if (codigo != PROJETO_SUCESSO){
        destruirProjeto(projeto);         /* aceita NULL */
        return NULL;
    }
    r->codigo = PROJETO_SUCESSO;
    return projeto;
}

#endif
