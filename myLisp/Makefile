all: mylisp

mylisp: y.tab.c lex.yy.c main.c data.c check.c eval.c data.h check.h eval.h main.h
	gcc -o mylisp y.tab.c lex.yy.c main.c data.c check.c eval.c

y.tab.c y.tab.h: parse.y data.h main.h
	bison -y -d parse.y

lex.yy.c: token.l y.tab.h data.h
	flex token.l

clean:
	rm -f mylisp mylisp.exe y.tab.* lex.yy.c *.zip

zip: clean
	zip -r mylisp.zip Makefile README.txt main.c data.c check.c eval.c data.h check.h eval.h main.h token.l parse.y grammar tests
