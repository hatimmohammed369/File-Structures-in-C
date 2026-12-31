CC = gcc
FLAGS = -g
HEADERS = *.h
EXECUTABLE = main

main: main.o common.o fixed.o fixed_menu.o variable.o variable_menu.o
	$(CC) $(FLAGS) -o $(EXECUTABLE) $^ $(HEADERS)

main.o: main.c
	$(CC) $(FLAGS) -o $@ -c $<

common.o: common.c
	$(CC) $(FLAGS) -o $@ -c $<

fixed.o: fixed.c
	$(CC) $(FLAGS) -o $@ -c $<

fixed_menu.o: fixed_menu.c
	$(CC) $(FLAGS) -o $@ -c $<

variable.o: variable.c
	$(CC) $(FLAGS) -o $@ -c $<

variable_menu.o: variable_menu.c
	$(CC) $(FLAGS) -o $@ -c $<

run: compile
	./main

clean:
	-rm -f $(EXECUTABLE) *.o

cleanall: clean
	-rm -rf data/* *.dat
