#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "SymTable.h"
#include "quad.h"

// we chose a prime number as the symtable size, in order to reduce collisions.
#define SYMTABLE_HASH_SIZE 509
// a number used to distribute string bits evenly.
#define HASH_MULTIPLIER 65599 

struct Nodes *ScopeList;
extern int maxscope;    //the deepest nested level reached.
extern int funcflag;    //funcflag > 0, if we are currently inside a function body.
extern int scope;       //the current nesting lvl
extern int yylineno;    //Line number 
//static char hidden_var[64];
static int counter = 0;

struct stack* top_s= NULL;
struct stack* top_i = NULL;
struct stack* breakcount = NULL;
struct stack* breaklabel = NULL;
struct stack* contcount = NULL;
struct stack* contlabel = NULL;
struct stack* retcount = NULL;
struct stack* retlabel = NULL;
unsigned int break_ = 0;
unsigned int cont = 0;
unsigned int ret_ = 0;
  

//SYMTABLE: We created an array of pointers (buckets).
//Each bucket has a linked list to handle collisions.
struct SymTable {
    unsigned int length;
    struct Nodes *table[SYMTABLE_HASH_SIZE];
};

//Hash Function
// Converts string -> int index, by iterating through the characters and applying a multiplier.
typedef struct SymTable *SymTable_t;
extern SymTable_t  OSymTable;
 //SymTable_t symtable;
static unsigned int SymTable_hash(const char *yytext) {
    size_t ui;
    unsigned int uiHash = 0U;
    for (ui = 0U; yytext[ui] != '\0'; ui++)
        uiHash = uiHash * HASH_MULTIPLIER + yytext[ui];
    return uiHash % SYMTABLE_HASH_SIZE;
}

//Puts the library functions in the SymTable at Scope 0.
void initializeLibraryFunction(SymTable_t oSymTable) {
    insert_hash(oSymTable, "print", LIBFUNC,0, 0,0);
    insert_hash(oSymTable, "input", LIBFUNC, 0, 0,0);
    insert_hash(oSymTable, "objectmemberkeys", LIBFUNC, 0, 0,0);
    insert_hash(oSymTable, "objecttotalmembers", LIBFUNC, 0, 0,0);
    insert_hash(oSymTable, "objectcopy", LIBFUNC, 0, 0,0);
    insert_hash(oSymTable, "totalarguments", LIBFUNC, 0, 0,0);
    insert_hash(oSymTable, "argument", LIBFUNC,0, 0,0);
    insert_hash(oSymTable, "strtonum", LIBFUNC,0, 0,0);
    insert_hash(oSymTable, "typeof", LIBFUNC,0, 0,0);
    insert_hash(oSymTable, "sqrt", LIBFUNC,0, 0,0);
    insert_hash(oSymTable, "cos", LIBFUNC,0, 0,0);
    insert_hash(oSymTable, "sin", LIBFUNC,0, 0,0);
}

//SYMTABLE CONSTRUCTOR
SymTable_t makeNew_symtable(void) {
    SymTable_t oSymTable = malloc(sizeof(struct SymTable));
    if (oSymTable == NULL) {
        printf("Malloc Failure\n");
        exit(-1);
    }

    for (int i = 0; i < SYMTABLE_HASH_SIZE; i++)
        oSymTable->table[i] = 0;

    oSymTable->length = 0;
    initializeLibraryFunction(oSymTable);

    return oSymTable;
}

//This is a helper struct to store data for sorted printing.
typedef struct CorrectOrder{
   const char *name;
    enum SymType type;
    int line;
    int scope;
    int offset;
}CorrectOrder;

//This function decides the order of symbols.
int compare(const void *a, const void *b) {
   const CorrectOrder *symA = (CorrectOrder *)a;
    const CorrectOrder *symB = (CorrectOrder *)b;

    //Step 1: Sort by line number
    if (symA->line != symB->line)
        return symA->line - symB->line;

    //Step 2: Sort by name.
    //This happens only if two symbols are on the same line.
    return strcmp(symA->name, symB->name);
}

void print_symtable(SymTable_t oSymTable, int maxscope) {
    printf("max scope = %d\n", maxscope);

    for (int i = 0; i <= maxscope; ++i) {
        printf("----------- Scope #%d -----------\n", i);

        CorrectOrder symbols[1024];
        int count = 0;

        for (int j = 0; j < SYMTABLE_HASH_SIZE; j++) {
            struct Nodes *current = oSymTable->table[j];

            while (current != NULL) {
                if ((current->type == LIBFUNC || current->type == USERFUNC) &&
                    current->value.func != NULL &&
                    current->value.func->scope == i) {

                    symbols[count].name = current->value.func->name;
                    symbols[count].type = current->type;
                    symbols[count].line = current->value.func->line;
                    symbols[count].scope = current->value.func->scope;
                    symbols[count].offset = 0;
                    count++;

                    }

                else if ((current->type == FORMAL || current->type == GLOB || current->type == LOC) &&
                         current->value.var != NULL &&
                         current->value.var->scope == i) {

                    symbols[count].name = current->value.var->name;
                    symbols[count].type = current->type;
                    symbols[count].line = current->value.var->line;
                    symbols[count].scope = current->value.var->scope;
                    symbols[count].offset = current->value.var->offset;
                    count++;
                }
                current = current->next;
            }
        }
        qsort(symbols, count, sizeof(CorrectOrder), compare);
        for (int k = 0; k < count; k++) {
            printf("\"%s\"", symbols[k].name);
            switch (symbols[k].type) {
                        case LIBFUNC: printf(" [library function]"); break;
                        case USERFUNC: printf(" [user function]"); break;
                        case FORMAL: printf(" [formal argument]"); break;
                        case GLOB:   printf(" [global variable]"); break;
                        case LOC:    printf(" [local variable]"); break;
                        default: break;
                    }

                    printf(" (line %d) (scope %d) (offset %d)\n", symbols[k].line, symbols[k].scope, symbols[k].offset);
                }

               
            }
        }
        
    

//INSERT FUNCTION:
//1. HASHES THE NAME TO FIND THE CORRECT BUCKET.
//2. ALLOCATES MEM FOR NODE AND VAR OR FUNC STRUCT.
//3. SAVES THE NAME FROM YYTEXT.
//4. PUTS THE NEW NODE TO THE LINKED LIST
struct Nodes* insert_hash(SymTable_t oSymTable, char *yytext, enum SymType type, int yylineno, int scope,int offset) {
    unsigned int hash;
    hash = SymTable_hash(yytext);
    struct Nodes *tempNode = (struct Nodes*) malloc (sizeof(struct Nodes));
    if (tempNode == NULL) {
        printf("Malloc Failure\n");
        return NULL;
    }
    tempNode->next = NULL;
    tempNode->isActive = true;
    tempNode->addr = 0;

    if (type == LIBFUNC || type == USERFUNC) {
        Function *func = (Function *) malloc (sizeof(Function));
        if (func == NULL) {
            printf("Malloc Failure\n");
            free(tempNode);
            return NULL;
        }

        func->line = yylineno;
        func->name = strdup(yytext);
        func->scope = scope;
        func->argcounter = 0;
       
        func->addr = 0;
        func->total_locals = 0;
        
        tempNode->value.func = func;
        tempNode->type = type;
        tempNode->isActive = true;
    } else {
        Variable *var = (Variable *) malloc (sizeof(Variable));
        if (var == NULL) {
            printf("Malloc Failure\n");
            free(tempNode);
            return NULL;
        }

        var->line = yylineno;
        var->name = strdup(yytext);
        var->scope = scope;
        var->offset = offset;
        var->space= get_curr_space();
        tempNode->value.var = var;
        tempNode->type = type;
        tempNode->isActive = true;
    }

    tempNode->next = oSymTable->table[hash];
    oSymTable->table[hash] = tempNode;
    oSymTable->length++;

    return tempNode;
}

//LOOKUP FUNCTION

struct Nodes* lookup(SymTable_t oSymTable, const char* name, int scope) {
    if (!oSymTable || !name) return NULL;
    
    unsigned int hash = SymTable_hash(name);
    struct Nodes* current = oSymTable->table[hash];

    while (current != NULL) {
        
       const char* currName = (current->type == USERFUNC || current->type == LIBFUNC) 
                          ? current->value.func->name : current->value.var->name;
        int currScope = (current->type == USERFUNC || current->type == LIBFUNC) 
                          ? current->value.func->scope : current->value.var->scope;

        
        if (strcmp(currName, name) == 0 && currScope == scope && current->isActive) {
            return current; 
        }
        current = current->next;
    }
    return NULL; 
}

struct Nodes* lookup_visible(SymTable_t oSymTable, const char* name, int currentScope) {
    for (int s = currentScope; s >= 0; s--) {
        struct Nodes* res = lookup(oSymTable, name, s);
        if (res && res->isActive) {
            return res; 
        }
    }
    return NULL;
}
struct Nodes* insert_var_offset(
    SymTable_t oSymTable,
    char* name,
    enum SymType type,
    int line,
    int scope
) {
    unsigned int off = get_curr_offset();
    struct Nodes* sym = insert_hash(oSymTable, name, type, line, scope, off);

    if (sym != NULL && (type == GLOB || type == LOC || type == FORMAL)) {
        inc_curr_offset();
    }

    return sym;
}
// Check if the declaration is valid and either accept it or throw error
struct Nodes* handle_declaration(SymTable_t oSymTable, char* name, int scope, int line, enum SymType type) {
    //check if the name shadows a library function
    struct Nodes* lib = lookup(oSymTable, name, 0); 
    if (lib && lib->type == LIBFUNC) {
        printf("\033[1;31mError: Line %d: '%s' shadows a library function\033[0m\n", line, name);
        return NULL;
    }
    //check if the symbol already exists in this scope and is active
    struct Nodes* existing = lookup(oSymTable, name, scope);
    if (existing && existing->isActive) {
       
        if (existing->type != type) {
             printf("\033[1;31mError: Line %d: Symbol '%s' redeclared as different type\033[0m\n", line, name);
        } else {
             printf("\033[1;31mError: Line %d: '%s' already declared in this scope\033[0m\n", line, name);
        }
        return NULL;
    }
  
        if (type == USERFUNC) {
        return insert_hash(oSymTable, name, type, line, scope, 0);
    }

    return insert_var_offset(oSymTable, name, type, line, scope);
}



// Checking if a symbol is used without being declared or if it does not follow scope rules.
struct Nodes* handle_usage(SymTable_t oSymTable, char* name, int scope, int line) {
    struct Nodes* symbol = lookup_visible(oSymTable, name, scope); //Search for the symbol in all visible scopes
    //if the symbol is not found we create it
    if (!symbol) {
        enum SymType newType = (scope == 0) ? GLOB : LOC;
        return insert_var_offset(oSymTable, name, newType, line, scope);
        
    }

    int symbolScope; 
    enum SymType symbolType;
   // we get the scope  and type of the symbol (function or variable)
    if (symbol->type == USERFUNC || symbol->type == LIBFUNC) {
        symbolScope = symbol->value.func->scope;
        symbolType  = symbol->type;
    } else {
        symbolScope = symbol->value.var->scope;
        symbolType  = symbol->type;
    }

    return symbol;
}
// looking for a specific global identifier 
struct Nodes* handle_global_access(SymTable_t oSymTable, char* name, int line) {
    struct Nodes* res = lookup(oSymTable, name, 0); // only look in the global scope
    if (!res || !res->isActive) { // if not found or not active, print error
        printf("\033[1;31mError: Line %d: Global identifier '%s' not found\033[0m\n", line, name);
        return NULL;
    }
    return res;
}

// Makes all the symbols in the scope inactive at the end of the scope
void hide(SymTable_t oSymTable, int scope) {
    struct Nodes *current;
    
    for (int i = 0; i < SYMTABLE_HASH_SIZE; i++) { // Iterate through each bucket
        current = oSymTable->table[i];

        while (current != NULL) { // Iterate through the linked list in each bucket
            //if the variable is in the current scope and is active we make it inactive
            if ((current->type == LOC || current->type == GLOB || current->type == FORMAL) &&
                current->value.var != NULL &&
                current->value.var->scope == scope) {
                current->isActive = false;
            }
            //if the function is in the current scope and is active we make it inactive
            else if ((current->type == USERFUNC || current->type == LIBFUNC) &&
                     current->value.func != NULL &&
                     current->value.func->scope == scope) {
                current->isActive = false;
            }

            current = current->next;
        }
    }

    printf("Symbols hidden in scope %d.\n", scope);
}


// returns the active Symtable node with its name and scope 
struct Nodes * return_OSymTableNode(char * yytext, int scope){ 

    unsigned int SymTablePos;
    SymTablePos = SymTable_hash(yytext); // find the bucket that corresponds to the name
    struct Nodes * curr = OSymTable->table[SymTablePos]; //first node
    
   while (curr != NULL){
    // check if the current node matches the name, scope, and is active.
    // check for variables
    if ((curr->type == LOC ||curr->type == GLOB || curr->type == FORMAL)&&
        curr->value.var != NULL &&
        strcmp(curr->value.var->name, yytext) ==0 &&
        curr->value.var->scope == scope && curr->isActive) {
            return curr;
        }
    // check for functions
   if ((curr->type == USERFUNC || curr->type == LIBFUNC) &&
        curr->value.func != NULL &&
        strcmp(curr->value.func->name, yytext) ==0 &&
        curr->value.func->scope == scope && curr->isActive) {
            return curr;
        }
    curr = curr->next;
    
   }
    return NULL; // found no matches
}

struct Nodes * new_temp(SymTable_t oSymTable){
    char name[64];
    
    sprintf(name,"_t%d",counter);
    counter++;
    return insert_var_offset(oSymTable, name, (scope == 0) ? GLOB : LOC, yylineno, scope);
}
