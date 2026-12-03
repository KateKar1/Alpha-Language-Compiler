# Alpha Language Compiler

This project was developed as part of a Compiler Design course at the University of Crete.

The aim was to implement a compiler for the Alpha programming language and a custom virtual machine.

## Features

- Lexical analysis
- Syntax analysis
- Symbol table management
- Intermediate code generation
- Target code generation
- Alpha Virtual Machine (AVM)

## Technologies

- C
- Flex
- Bison
- GCC
- Makefile

## Build and Run

```bash
make calc
./calc {test you want to conduct}

make avm
./avm program.abc
```

To delete generated output files:

```bash
make clean
```

Alternatively, the original manual compilation commands are:

```bash
bison --yacc --defines --output=parser.c parser.y
flex --outfile=lex.yy.c al.l
gcc -o calc lex.yy.c parser.c symTableHash.c
./calc {test you want to conduct}
```

## Contributors

- Maria Sentona
- Katerina Karintzi

```
✩｡:*•.─────  ❁ ❁  ─────.•*:｡✩

░░░░░░░░░░░░░░░░░░░░░▄▀░░▌
░░░░░░░░░░░░░░░░░░░▄▀▐░░░▌
░░░░░░░░░░░░░░░░▄▀▀▒▐▒░░░▌
░░░░░▄▀▀▄░░░▄▄▀▀▒▒▒▒▌▒░░░▌
░░░░▐▒░░░▀▄▀▒▒▒▒▒▒▒▒▒▒▒▒▒█
░░░░▌▒░░░░▒▀▄▒▒▒▒▒▒▒▒▒▒▒▒▀▄
░░░░▐▒░░░░░▒▒▒▒▒▒▒▒▌▒▐▒▒▒▒▒▀▄
░░░░▌▀▄░░░▒▒▒▒▒▒▒▒▐▒▌▒▌▒▄▄▒▒▐
░░░▌▌▒▒▀▒▒▒▒▒▒▒▒▒▐▒▒▒▒▒█▄█▌▒▌
░▄▀▒▐▒▒▒▒▒▒▒▒▒▒▒▄▀█▌▒▒▒▒▀▀▒▐░░░▄
▀▒▒▒▒▌▒▒▒▒▒▒▄▒▐███▌▄▒▒▒▒▒▒▄▀▀▀▀
▒▒▒▒▒▐▒▒▒▒▄▀▒▒▒▀▀▀▒▒▒▒▄█▀░░▒▌▀▀▄▄
▒▒▒▒▒▒█▒▄▄▀▒▒▒▒▒▒▒▒▒▒░░▐▒▀▄▀▄░░░░▀
▒▒▒▒▒▒▒█▒▒▒▒▒▒▒▒▒▄▒▒▒▒▄▀▒▒▒▌░░▀▄
▒▒▒▒▒▒▒▒▀▄▒▒▒▒▒▒▒▒▀▀▀▀▒▒▒▄▀

✩｡:*•.─────  ❁ ❁  ─────.•*:｡✩
```
