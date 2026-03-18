include makefile.inc

COMMON_FILE = main.c post_calc.c common.h

run: casegen ver1 ver2
# TODO: fill the remaining commands
	./casegen $(CASE_NUM) $(INPUT_FILE)

# TIPS: casegen, instead of casegen.c , is one of the dependencies, why?
all: casegen # TODO: fill the remaining dependency

ver1: $(COMMON_FILE) # TODO: fill the remaining dependency
# TODO: fill the remaining commands

ver2: # TODO: fill the remaining dependency
# TODO: fill the remaining commands

casegen: casegen.c 
	gcc casegen.c -o casegen

clean:
# TODO: fill the clean command

# TODO: setup PHONY rules
