#ifndef SYMTABLE_H
#define SYMTABLE_H
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

enum SymType {
    LIBFUNC,
    USERFUNC,
    FORMAL,
    GLOB,
    LOC
};

typedef enum scopespace{
    programvar,
    functionlocal,
    formalarg
} ScopeSpace;

typedef struct Variable{
    const char *name;
    unsigned int scope;
    unsigned int line;
    unsigned int offset;
    ScopeSpace space;
} Variable;

typedef struct Function{
    const char *name;
    unsigned int scope;
    unsigned int line;
    unsigned int argcounter;
    unsigned int addr;
    unsigned int total_locals;
} Function;

typedef struct Nodes{
    bool isActive;
    union {
        Variable *var;
        Function *func;
    } value;
    int addr;
    enum SymType type;
    struct Nodes * next;
}Nodes;


struct stack{
 int node;
 char *name;
struct stack *next;
};

extern unsigned int break_;
extern unsigned int cont;
extern unsigned int ret_ ;

typedef struct SymTable *SymTable_t;

SymTable_t makeNew_symtable(void); 

struct Nodes* lookup(SymTable_t oSymTable, const char* name, int scope);
struct Nodes* lookup_visible(SymTable_t oSymTable, const char* name, int currentScope);
struct Nodes* handle_usage(SymTable_t oSymTable, char* name, int scope, int line);
struct Nodes* handle_declaration(SymTable_t oSymTable, char* name, int scope, int line, enum SymType type);
struct Nodes* handle_global_access(SymTable_t oSymTable, char* name, int line);
void print_symtable(SymTable_t OSymTable,int maxscope);
struct Nodes* insert_hash(SymTable_t OSymTable,  char *yytext,enum SymType type,int yylineno,int scope,int offset);

void hide(SymTable_t oSymTable, int scope);
void initializeLibraryFunction(SymTable_t OSymTable);
struct Nodes * return_OSymTableNode(char * yytext, int scope);
struct Nodes* new_temp(SymTable_t oSymTable);
int pop(char *type );
char * pop_string();
void push(int value,char * string, char *type);

#endif // SYMTABLE_H

