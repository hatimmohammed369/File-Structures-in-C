compile: main.c header.h
	gcc -g main.c -o main

.PHONY: compile

run: compile
	./main

clean:
	-rm -f main

cleanall: clean
	-rm data/*
