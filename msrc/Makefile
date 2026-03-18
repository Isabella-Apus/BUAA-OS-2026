include makefile.inc

COMMON_FILE = main.c post_calc.c common.h

run: casegen ver1 ver2
# TODO: fill the remaining commands
	./casegen $(CASE_NUM) $(INPUT_FILE)
	./ver1 $(INPUT_FILE)
	./ver2 $(INPUT_FILE)

# TIPS: casegen, instead of casegen.c , is one of the dependencies, why?
all: casegen ver1 ver2 # TODO: fill the remaining dependency

ver1: $(COMMON_FILE) calc1.c # TODO: fill the remaining dependency
	gcc $(COMMON_FILE) calc1.c -o ver1
# TODO: fill the remaining commands

ver2: $(COMMON_FILE) calc2.c
	gcc $(COMMON_FILE) calc2.c -o ver2
# TODO: fill the remaining dependency
# TODO: fill the remaining commands

casegen: casegen.c 
	gcc casegen.c -o casegen

clean:
	rm -f casegen
	rm -f ver1
	rm -f ver2
	rm -f *.txt
# TODO: fill the clean command

# TODO: setup PHONY rules
.PHONY: clean run
