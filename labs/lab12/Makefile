all: main

main: y.tab.c lex.yy.c main.c data.c env.c tab.c cgen.c data.h env.h tab.h cgen.h
	gcc -o main y.tab.c lex.yy.c main.c data.c env.c tab.c cgen.c

lex.yy.c: token.l y.tab.h data.h
	flex token.l

y.tab.c y.tab.h: parse.y data.h tab.h cgen.h
	bison -y -d parse.y

clean:
	rm -f main y.tab.* lex.yy.* *.zip

zip: Makefile main.c token.l parse.y data.c env.c tab.c cgen.c data.h env.h tab.h cgen.h
	zip codegen.zip Makefile main.c token.l parse.y data.c env.c tab.c cgen.c data.h env.h tab.h cgen.h
