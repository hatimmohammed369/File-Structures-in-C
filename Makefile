CC = gcc
FLAGS = -g
HEADERS = *.h
EXECUTABLE = main

main: main.o common.o
	$(CC) $(FLAGS) -o $(EXECUTABLE) $^ $(HEADERS)

main.o: main.c
	$(CC) $(FLAGS) -o $@ -c $<

common.o: common.c
	$(CC) $(FLAGS) -o $@ -c $<

run: compile
	./main

clean:
	-rm -f main

cleanall: clean
	-rm data/*
