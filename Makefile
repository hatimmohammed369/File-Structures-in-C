FIXED_RECORDS_FILE=fixed_length_records.dat
VARIABLE_RECORDS_FILE=variable_length_records.dat

compile:
	gcc -g assignment.c -o ./main

.PHONY: compile

run: compile
	./main

clean:
	-rm main

cleanall: clean
	-rm $(FIXED_RECORDS_FILE) $(VARIABLE_RECORDS_FILE)
