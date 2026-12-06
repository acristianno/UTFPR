# Projeto CPM - Makefile
#
# Uso (Git Bash ou outro shell POSIX):
#   mingw32-make                      compila o programa e executa todos os testes
#   mingw32-make app                  compila build/ProjetoApp
#   mingw32-make testes               apenas compila os testes
#   mingw32-make desempenho           compila (-O2) e executa a medicao do grafo (Fase 2)
#   mingw32-make desempenho-leitura   gera projetos de 1k a 100k tarefas e mede o
#                                     carregamento (Fase 3)
#   mingw32-make desempenho-ordenacao mede a ordenacao topologica e a identificacao
#                                     de ciclos, 1k a 100k vertices (Fase 4)
#   mingw32-make desempenho-cpm       mede o CPM (validacao, ida, volta, folgas), 1k a
#                                     100k tarefas, separado do carregamento e do Kahn (Fase 5)
#   mingw32-make desempenho-caminhos  mede a contagem (DP) e a enumeracao (DFS) dos caminhos
#                                     criticos: projetos 1k a 100k, escadas 2^k, cadeia 100k (Fase 6)
#   mingw32-make desempenho-relatorio mede a ordenacao por ES (Heap: preparar, construir, extrair) e
#                                     a geracao do relatorio em texto, do Gantt e do HTML/SVG (Fase 7)
#   mingw32-make desempenho-simulacao mede a simulacao de atrasos (validacao, recalculo do CPM,
#                                     comparacoes, contagens, simulacao completa, apresentacao) (Fase 8)
#   mingw32-make clean                remove build/
#
# Compilador configuravel (nao depende de caminho fixo):
#   - com o gcc no PATH:   mingw32-make
#   - ou explicitamente:   mingw32-make CC="C:/Program Files/CodeBlocks/MinGW/bin/gcc.exe"
#
# As bibliotecas e o modulo Projeto sao header-only: cada programa e uma
# unica unidade de traducao.

ifeq ($(origin CC),default)
CC = gcc
endif

CSTD    = -std=c11
AVISOS  = -Wall -Wextra -Wpedantic

# testes funcionais SEM otimizacao: a destruicao de 1.000.000 de nohs nao pode
# depender do compilador eliminar recursao
CFLAGS_TESTE      = $(CSTD) $(AVISOS) -O0 -g
CFLAGS_DESEMPENHO = $(CSTD) $(AVISOS) -O2

BUILD = build
ifeq ($(OS),Windows_NT)
EXE = .exe
else
EXE =
endif

BIBLIOTECAS = $(wildcard Bibliotecas/*/*.h Bibliotecas/*/*/*.h)
PROJETO     = $(wildcard Projeto/*.h Projeto/*/*.h)
APOIO       = $(wildcard Testes/Apoio/*.h)
CPM         = $(wildcard CPM/*.h CPM/*/*.h)
RELATORIO   = $(wildcard Relatorio/*.h Relatorio/*/*.h)
SIMULACAO   = $(wildcard Simulacao/*.h Simulacao/*/*.h)

TESTES      = testeAssinaturas testeLista testeFilaPilha testeHash testeGrafo testeProjeto \
              testeOrdenacaoTopologica testeCPM testeCaminhosCriticos testeHeap testeRelatorio \
              testeSimulacao
PROGS_TESTE = $(addprefix $(BUILD)/,$(addsuffix $(EXE),$(TESTES)))

APP         = $(BUILD)/ProjetoApp$(EXE)
DESEMPENHO  = $(BUILD)/desempenhoGrafo$(EXE)
GERADOR     = $(BUILD)/GeradorProjeto$(EXE)
DESEMP_LEIT = $(BUILD)/desempenhoLeitura$(EXE)
DESEMP_ORD  = $(BUILD)/desempenhoOrdenacao$(EXE)
DESEMP_CPM  = $(BUILD)/desempenhoCPM$(EXE)
DESEMP_CAM  = $(BUILD)/desempenhoCaminhosCriticos$(EXE)
DESEMP_REL  = $(BUILD)/desempenhoRelatorio$(EXE)
DESEMP_SIM  = $(BUILD)/desempenhoSimulacao$(EXE)
TAMANHOS    = 1000 10000 50000 100000
PROJ_GERADOS = $(addprefix $(BUILD)/projeto_,$(addsuffix .txt,$(TAMANHOS)))

.PHONY: all app testes executar-testes desempenho desempenho-leitura desempenho-ordenacao desempenho-cpm desempenho-caminhos desempenho-relatorio desempenho-simulacao clean

all: app executar-testes

app: $(APP)

testes: $(PROGS_TESTE)

$(BUILD)/%$(EXE): Testes/Unitarios/%.c $(BIBLIOTECAS) $(PROJETO) $(CPM) $(RELATORIO) $(SIMULACAO) $(APOIO) | $(BUILD)
	"$(CC)" $(CFLAGS_TESTE) $< -o $@

$(APP): ProjetoApp.c $(BIBLIOTECAS) $(PROJETO) $(CPM) $(RELATORIO) $(SIMULACAO) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMPENHO): Ferramentas/desempenhoGrafo.c $(BIBLIOTECAS) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(GERADOR): Ferramentas/GeradorProjeto.c | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMP_LEIT): Ferramentas/desempenhoLeitura.c $(BIBLIOTECAS) $(PROJETO) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMP_ORD): Ferramentas/desempenhoOrdenacao.c $(BIBLIOTECAS) $(PROJETO) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMP_CPM): Ferramentas/desempenhoCPM.c $(BIBLIOTECAS) $(PROJETO) $(CPM) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMP_CAM): Ferramentas/desempenhoCaminhosCriticos.c $(BIBLIOTECAS) $(PROJETO) $(CPM) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMP_REL): Ferramentas/desempenhoRelatorio.c $(BIBLIOTECAS) $(PROJETO) $(CPM) $(RELATORIO) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(DESEMP_SIM): Ferramentas/desempenhoSimulacao.c $(BIBLIOTECAS) $(PROJETO) $(CPM) $(SIMULACAO) | $(BUILD)
	"$(CC)" $(CFLAGS_DESEMPENHO) $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

# testeOrdenacaoTopologica, testeCPM, testeCaminhosCriticos, testeRelatorio e testeSimulacao
# executam o ProjetoApp; varios leem o projeto de 100.000 tarefas (testeSimulacao: 1k a 100k)
executar-testes: testes $(APP) $(PROJ_GERADOS)
	@for t in $(TESTES); do ./$(BUILD)/$$t$(EXE) || exit 1; done

desempenho: $(DESEMPENHO)
	./$(DESEMPENHO)

# projetos gerados (semente fixa: o mesmo arquivo a cada execucao)
$(BUILD)/projeto_%.txt: $(GERADOR)
	./$(GERADOR) $* $@

desempenho-leitura: $(DESEMP_LEIT) $(APP) $(PROJ_GERADOS)
	./$(DESEMP_LEIT) $(PROJ_GERADOS)
	./$(APP) $(BUILD)/projeto_100000.txt --resumo

desempenho-ordenacao: $(DESEMP_ORD) $(APP) $(PROJ_GERADOS)
	./$(DESEMP_ORD) $(TAMANHOS)
	./$(APP) $(BUILD)/projeto_100000.txt --resumo

desempenho-cpm: $(DESEMP_CPM) $(APP) $(PROJ_GERADOS)
	./$(DESEMP_CPM) $(TAMANHOS)
	./$(APP) $(BUILD)/projeto_100000.txt --resumo

desempenho-caminhos: $(DESEMP_CAM) $(APP) $(PROJ_GERADOS)
	./$(DESEMP_CAM) $(TAMANHOS)
	./$(APP) $(BUILD)/projeto_100000.txt --resumo

desempenho-relatorio: $(DESEMP_REL) $(APP) $(PROJ_GERADOS)
	./$(DESEMP_REL) $(TAMANHOS)

desempenho-simulacao: $(DESEMP_SIM) $(APP) $(PROJ_GERADOS)
	./$(DESEMP_SIM) $(TAMANHOS)

clean:
	rm -rf $(BUILD)
