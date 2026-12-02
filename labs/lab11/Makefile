all: main


main: y.tab.c lex.yy.c main.c data.c env.c eval.c bop.c data.h env.h eval.h bop.h
	gcc -o main y.tab.c lex.yy.c main.c data.c env.c eval.c bop.c

lex.yy.c: token.l y.tab.h data.h env.h eval.h
	flex token.l

y.tab.c: parse.y data.h env.h eval.h bop.h
	bison -y -d parse.y

y.tab.h: parse.y data.h env.h eval.h bop.h
	bison -y -d parse.y

clean:
	rm -f main y.tab.* lex.yy.* *.zip

zip: Makefile main.c token.l parse.y data.c env.c eval.c bop.c data.h env.h eval.h bop.h
	zip bop.zip Makefile main.c token.l parse.y data.c env.c eval.c bop.c data.h env.h eval.h bop.h
