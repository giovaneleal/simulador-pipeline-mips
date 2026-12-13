CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude -g
# CFLAGS = -Wall -Wextra -Werror -std=c99 -Iinclude -g # versao mais rigida, tp a do trabalho de pc1

# executa ao executar 'make'
all: simulador

simulador: build/main.o build/interpretador.o build/pipeline.o build/relatorio.o
	$(CC) $(CFLAGS) build/main.o build/interpretador.o build/pipeline.o build/relatorio.o -o simulador

build/main.o: src/main.c include/structs.h include/interpretador.h include/pipeline.h include/relatorio.h
	mkdir -p build
	$(CC) $(CFLAGS) -c src/main.c -o build/main.o

build/interpretador.o: src/interpretador.c include/structs.h include/interpretador.h
	mkdir -p build
	$(CC) $(CFLAGS) -c src/interpretador.c -o build/interpretador.o

build/pipeline.o: src/pipeline.c include/structs.h include/pipeline.h
	mkdir -p build
	$(CC) $(CFLAGS) -c src/pipeline.c -o build/pipeline.o

build/relatorio.o: src/relatorio.c include/structs.h include/relatorio.h
	mkdir -p build
	$(CC) $(CFLAGS) -c src/relatorio.c -o build/relatorio.o

# executa o simulador integrado no arquivo oficial via "make run'
run: simulador
	./simulador tests/casos/programa_teste_pipeline_mips.asm

# p Tiago: compila e testa só o interpretador com 'make test-interpretador'
test-interpretador: build/interpretador.o tests/test_interpretador.c
	$(CC) $(CFLAGS) build/interpretador.o tests/test_interpretador.c -o build/test_interpretador
	./build/test_interpretador

# eu: compilar e testar só o pipeline (com dados_teste.h) via 'make test-pipeline'
test-pipeline: build/pipeline.o tests/test_pipeline.c
	$(CC) $(CFLAGS) build/pipeline.o tests/test_pipeline.c -o build/test_pipeline
	./build/test_pipeline

# p Bella: compila e testa so o relatorio (usa dados_teste.h) com 'make test-relatorio'
test-relatorio: build/relatorio.o tests/test_relatorio.c
	$(CC) $(CFLAGS) build/relatorio.o tests/test_relatorio.c -o build/test_relatorio
	./build/test_relatorio

clean:
	rm -rf build simulador simulador.exe relatorio_simulacao.txt

.PHONY: all run test-interpretador test-pipeline test-relatorio clean