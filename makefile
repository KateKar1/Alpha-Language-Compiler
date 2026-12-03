calc: parser.c parser.h lex.yy.c symTableHash.c quads.c target.c
	gcc -g -o calc lex.yy.c parser.c symTableHash.c quads.c target.c

avm: avm.c
	gcc -g -o avm avm.c -lm

parser.c parser.h: parser.y
	bison --yacc --defines --output=parser.c parser.y

lex.yy.c: al.l parser.h
	flex --outfile=lex.yy.c al.l

clean:
	rm -f lex.yy.c parser.c parser.h calc avm quads.txt target.txt program.abc loaded_target.txt