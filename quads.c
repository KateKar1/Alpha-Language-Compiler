#include "quad.h"
#include "SymTable.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

extern int yylineno;

unsigned int programVarOffset = 0;
unsigned int functionLocalOffset = 0;
unsigned int formalArgOffset = 0;
unsigned int scopeSpaceCounter = 1;


extern unsigned int currQuad;
unsigned int currQuad = 0;
extern struct expr* newexpr (enum expr_t t);
extern SymTable_t OSymTable;
extern char* hiddenvar;
extern int counter;

struct quad* quads_table = NULL;
unsigned int total = 0;


void expand (void) {
    assert(total==currQuad);
    struct quad* p= (struct quad*) malloc (NEW_SIZE);
    if(quads_table) {
        memcpy(p, quads_table, CURR_SIZE);    
        free(quads_table);
    }
    quads_table=p;
    total+=EXPAND_SIZE;

}

void emit(enum iopcode op, struct expr* arg1,  struct expr* arg2, struct expr* result, unsigned int label, unsigned int line){
    if(currQuad==total){
        expand();
    }

    struct quad* p = quads_table + currQuad++;
    p->op = op;
    p->arg1=arg1;
    p->arg2=arg2;
    p->result=result;
    p->label=label;
    p->line=line;
}


struct expr* emit_iftableitem(struct expr* e) {
    if (e == NULL) {
        return NULL;
    }

    if (e->type != tableitem_e) {
        return e;
    }

    struct expr* result = newexpr(var_e);
    result->sym = new_temp(OSymTable);

    emit(tablegetelem, e, e->index, result, 0, yylineno);

    return result;
}


struct expr* newexpr (enum expr_t t){
   
    struct expr * e = (struct expr *) malloc(sizeof(struct expr));
    
    memset(e, 0, sizeof(struct expr)); 
    e->type = t; 
     return e;
}
struct expr* newexpr_conststring (char * s){
    struct expr * e = newexpr(conststring_e);
    e->strConst = strdup(s);
    return e;
}

struct expr* newexpr_constnum (double d){
    struct expr * e = newexpr(constnum_e);
    e->numConst = d;
    return e;
}

struct expr* newexpr_constbool (bool b){
    struct expr * e = newexpr(constbool_e);
    e->boolConst = b;
    return e;
}

struct expr* lvalue_expr(struct Nodes* sym) {
    if (sym == NULL) {
        return NULL;
    }

    struct expr* e = NULL;

    if (sym->type == USERFUNC) {
        e = newexpr(programfunc_e);
    } else if (sym->type == LIBFUNC) {
        e = newexpr(libraryfunc_e);
    } else {
        e = newexpr(var_e);
    }

    e->sym = sym;
    return e;
}

bool check_types(struct expr* e1,struct expr* e2){
    if(e1->type == e2->type){
        return true;
    }else{
        return false;
    }
}

struct expr* member_item(struct expr* lvalue, char* name) {
    lvalue = emit_iftableitem(lvalue);

    struct expr* item = newexpr(tableitem_e);
    item->sym = lvalue->sym;
    item->index = newexpr_conststring(name);

    return item;
}

struct expr* fix_elist(struct expr* head) {
    struct expr *reversed = NULL;
    struct expr *current = head;

    while (current != NULL) {
        struct expr *next = current->next;  
        current->next = reversed;           
        reversed = current;                 
        current = next;                    
    }

    return reversed;  
}

void patch_label(int i, int x) {
    assert(i >= 0 && i < currQuad);
    quads_table[i].label = x;
}

int nextQuad(){
    return (currQuad);
}


void print_argument(FILE *f, struct expr* arg) {
    if (arg == NULL) {
        fprintf(f, "                  ");
        return;
    }

    switch (arg->type) {
        case var_e:
            if (arg->sym != NULL && arg->sym->value.var != NULL) {
                fprintf(f, "%-18s", arg->sym->value.var->name);
            } else {
                fprintf(f, "                  ");
            }
            break;
        case constnum_e:
            fprintf(f, "%-18.2f", arg->numConst);
            break;
        case conststring_e:
            char buffer[256];
            snprintf(buffer, sizeof(buffer), "\"%s\"", arg->strConst);
            fprintf(f, "%-18s", buffer);
            break;
        case boolexpr_e:
             if (arg->sym != NULL && arg->sym->value.var != NULL) {
                 fprintf(f, "%-18s", arg->sym->value.var->name);
            } else {
                fprintf(f, "%-18s", arg->boolConst ? "true" : "false");
         }
            break;
        case arithexpr_e:
        case assignexpr_e:
            if (arg->sym != NULL && arg->sym->value.var != NULL) {
                fprintf(f, "%-18s", arg->sym->value.var->name);
            } else {
                fprintf(f, "                  ");
            }
            break;
        case tableitem_e:
            if (arg->sym != NULL && arg->sym->value.var != NULL) {
                fprintf(f, "%-18s", arg->sym->value.var->name);
            } else {
                fprintf(f, "                  ");
            }
            break;
        case nil_e:
            fprintf(f, "%-18s", "nil");
            break;
        case constbool_e:
            fprintf(f, "%-18s", arg->boolConst ? "true" : "false");
            break;
        case programfunc_e:
            if (arg->sym != NULL && arg->sym->value.func != NULL) {
                fprintf(f, "%-18s", arg->sym->value.func->name);
            } else {
                fprintf(f, "                  ");
            }
            break;
        case libraryfunc_e:
            if (arg->sym != NULL && arg->sym->value.func != NULL) {
                fprintf(f, "%-18s", arg->sym->value.func->name);
            } else {
                fprintf(f, "                  ");
            }
            break;
        case newtable_e:
            if (arg->sym != NULL && arg->sym->value.var != NULL) {
                fprintf(f, "%-18s", arg->sym->value.var->name);
            } else {
                fprintf(f, "%-18s", "newtable");
            }
            break;
        default:
            break;
    }
}
 

ScopeSpace get_curr_space(void) {
    if (scopeSpaceCounter == 1) return programvar;
    else if (scopeSpaceCounter % 2 == 0) return formalarg;
    else return functionlocal;
}

unsigned int get_curr_offset(void) {
    switch (get_curr_space()) {
        case programvar: return programVarOffset;
        case functionlocal: return functionLocalOffset;
        case formalarg: return formalArgOffset;
        default: assert(0);
    }
}

void inc_curr_offset(void) {
    switch (get_curr_space()) {
        case programvar: programVarOffset++; break;
        case functionlocal: functionLocalOffset++; break;
        case formalarg: formalArgOffset++; break;
        default: assert(0);
    }
}

void enter_space(void) { 
    scopeSpaceCounter++; 
}

void exit_space(void) { 
    assert(scopeSpaceCounter > 1); 
    scopeSpaceCounter--; 
}

void reset_formal_offset(void) { 
    formalArgOffset = 0; 
}

void reset_local_offset(void) { 
    functionLocalOffset = 0; 
}

void print_quads() {
    FILE *f;
    f = fopen("quads.txt", "w");
    if (f == NULL) {
        fprintf(stderr, "Error opening file for writing\n");
        return;
    }

    fprintf(f, "quad#    opcode              arg1              arg2              result            label\n--------------------------------------------------------------------------------------------------\n");

    for (int i = 0; i < currQuad; i++) {
        
        fprintf(f, "%-9d", i + 1);

        // Printing opcode
        switch (quads_table[i].op) {
            case and :
                fprintf(f, "and");
                 fprintf(f, "                 ");
                break;
            case or: 
                fprintf(f, "or");
                 fprintf(f, "                  ");
                break;
            case not: 
                fprintf(f, "not");
                fprintf(f, "                 ");
                break;
            case add:
                fprintf(f, "add");
                fprintf(f, "                 ");
                break;
            case assign:
                fprintf(f, "assign");
                fprintf(f, "              ");
                break;
            case sub:
                fprintf(f, "sub");
                fprintf(f, "                 ");
                break;
            case mul:
                fprintf(f, "mul");
                fprintf(f, "                 ");
                break;
            case divis:
                fprintf(f, "divis");
                fprintf(f, "               ");
                break;
            case mod:
                fprintf(f, "mod");
                fprintf(f, "                 ");
                break;
            case uminus:
                fprintf(f, "uminus");
                fprintf(f, "              ");
                break;
            case if_eq:
                fprintf(f, "if_eq");
                fprintf(f, "               ");
                break;
            case if_noteq:
                fprintf(f, "if_noteq");
                fprintf(f, "            ");
                break;
            case if_lesseq:
                fprintf(f, "if_lesseq");
                fprintf(f, "           ");
                break;
            case if_greatereq:
                fprintf(f, "if_greatereq");
                fprintf(f, "        ");
                break;
            case if_less:
                fprintf(f, "if_less");
                fprintf(f, "             ");
                break;
            case if_greater:
                fprintf(f, "if_greater");
                fprintf(f, "          ");
                break;
            case jump:
                fprintf(f, "jump");
                fprintf(f, "                ");
                break;
            case call:
                fprintf(f, "call");
                fprintf(f, "                ");
                break;
            case tablecreate:
                fprintf(f, "tablecreate");
                fprintf(f, "         ");
                break;
            case ret:
                fprintf(f, "ret");
                fprintf(f, "                 ");
                break;
            case getretval:
                fprintf(f, "getretval");
                fprintf(f, "           ");
                break;
            case funcstart:
                fprintf(f, "funcstart");
                fprintf(f, "           ");
                break;
            case funcend:
                fprintf(f, "funcend");
                fprintf(f, "             ");
                break;
            case tablegetelem:
                fprintf(f, "tablegetelem");
                fprintf(f, "        ");
                break;
            case tablesetelem:
                fprintf(f, "tablesetelem");
                fprintf(f, "        ");
                break;
            case param:
                fprintf(f, "param");
                fprintf(f, "               ");
                break;
            default:
                break;
        }

        // Printing arguments and result
        
        print_argument(f, quads_table[i].arg1);
        
        print_argument(f, quads_table[i].arg2);
      
        print_argument(f, quads_table[i].result);
        
        if(quads_table[i].label != 0) fprintf(f, "%-18u", quads_table[i].label);

        fprintf(f, "\n");
    }

    fclose(f);
} 