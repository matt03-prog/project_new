# La compilazione richiede soltanto il C e la libreria matematica.
CC = gcc
CFLAGS = -std=c11 -O3 -march=native -flto -Wall -Wextra -Iinclude
LDLIBS = -lm
PYTHON = python3

# Tutti i file del programma, tranne main.c che viene aggiunto al link finale.
OBJS = build/geometry.o build/LBM.o build/fields.o build/linalg.o \
       build/simulation.o build/paraview.o build/initialization.o build/diagnostic.o

.PHONY: all run plots test submit debug clean
all: simulazione

simulazione: build/main.o $(OBJS)
	$(CC) $(CFLAGS) $^ $(LDLIBS) -o $@

# Per ogni .o cerca il corrispondente .c nelle tre cartelle.
vpath %.c source input tests
build/%.o: %.c | build
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p build

# I parametri vengono letti a ogni esecuzione, anche se il C non è cambiato.
run: simulazione
	./simulazione

plots:
	$(PYTHON) tests/diagnostic.py

build/test_geometry: build/test_geometry.o build/geometry.o
	$(CC) $(CFLAGS) $^ $(LDLIBS) -o $@

build/test_fields: build/test_fields.o $(OBJS)
	$(CC) $(CFLAGS) $^ $(LDLIBS) -o $@

test: build/test_geometry build/test_fields
	./build/test_geometry
	./build/test_fields

submit: simulazione
	mkdir -p logs
	sbatch job.slurm

debug:
	$(MAKE) clean
	$(MAKE) CFLAGS="-std=c11 -O0 -g -Wall -Wextra -Iinclude" all

clean:
	rm -f build/*.o build/*.d build/test_geometry build/test_fields simulazione

-include $(wildcard build/*.d)
