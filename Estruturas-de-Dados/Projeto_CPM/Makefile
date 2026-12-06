# Projeto CPM - Makefile
#
# Uso (Git Bash ou outro shell POSIX):
#   mingw32-make                      compila build/ProjetoApp (padrao)
#   mingw32-make app                  compila build/ProjetoApp
#   mingw32-make gerador              compila build/GeradorProjeto
#   mingw32-make projetos             gera build/projeto_1000.txt ... build/projeto_100000.txt
#                                     (3 dependencias por tarefa, semente 1)
#   mingw32-make desempenho-cpm       mede Kahn e CPM (validacao, ida, volta, folgas), 1k a
#                                     100k tarefas, mediana de 5 repeticoes (benchmark)
#   mingw32-make clean                remove build/
#
# Compilador configuravel (nao depende de caminho fixo):
#   - com o gcc no PATH:   mingw32-make
#   - ou explicitamente:   mingw32-make CC="C:/Program Files/CodeBlocks/MinGW/bin/gcc.exe"
#
# As bibliotecas e os modulos sao header-only: cada programa e uma
# unica unidade de traducao.

ifeq ($(origin CC),default)
CC = gcc
endif

CSTD    = -std=c11
AVISOS  = -Wall -Wextra -Wpedantic

CFLAGS_DESEMPENHO = $(CSTD) $(AVISOS) -O2

BUILD = build
ifeq ($(OS),Windows_NT)
EXE = .exe
else
EXE =
endif

BIBLIOTECAS = $(wildcard Bibliotecas/*/*.h Bibliotecas/*/*/*.h)
PROJETO     = $(wildcard Projeto/*.h Projeto/*/*.h)
CPM         = $(wildcard CPM/*.h CPM/*/*.h)
RELATORIO   = $(wildcard Relatorio/*.h Relatorio/*/*.h)
SIMULACAO   = $(wildcard Simulacao/*.h Simulacao/*/*.h)

APP         = $(BUILD)/ProjetoApp$(EXE)
GERADOR     = $(BUILD)/GeradorProjeto$(EXE)
DESEMP_CPM  = $(BUILD)/desempenhoCPM$(EXE)
TAMANHOS    = 1000 10000 50000 100000
PROJ_GERADOS = $(addprefix $(BUILD)/projeto_,$(addsuffix .txt,$(TAMANHOS)))

.PHONY: all app gerador projetos desempenho-cpm clean

all: app

app: $(APP)

gerador: $(GERADOR)

projetos: $(PROJ_GERADOS)

$(APP): ProjetoApp.c $(BIBLIOTECAS) $(PROJETO) $(CPM) $(RELATORIO) $(SIMULACAO) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(GERADOR): Ferramentas/GeradorProjeto.c | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMP_CPM): Ferramentas/desempenhoCPM.c $(BIBLIOTECAS) $(PROJETO) $(CPM) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

# projetos gerados (semente fixa: o mesmo arquivo a cada execucao)
$(BUILD)/projeto_%.txt: $(GERADOR)
	./$(GERADOR) $* $@

desempenho-cpm: $(DESEMP_CPM) $(APP) $(PROJ_GERADOS)
	./$(DESEMP_CPM) $(TAMANHOS)
	./$(APP) $(BUILD)/projeto_100000.txt --resumo

clean:
	rm -rf $(BUILD)
