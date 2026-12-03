#ifndef QUAD_H
#define QUAD_H
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "SymTable.h"

struct expr;
enum iopcode;
enum expr_t;
struct quad;

#define EXPAND_SIZE 1024
#define CURR_SIZE (total*sizeof(struct quad))
#define NEW_SIZE (EXPAND_SIZE*sizeof(struct quad) +CURR_SIZE)

void patch_label(int i, int x);

extern struct Nodes* new_temp(SymTable_t oSymTable);

void expand();
struct expr* member_item(struct expr* value,char * name);
void emit(enum iopcode op,struct expr* arg1,struct expr* arg2,struct expr* result, unsigned int label, unsigned int line);
struct expr* emit_iftableitem(struct expr* e);
bool check_types(struct expr* e1,struct expr* e2);
enum symbol_t {var_s, programfunc_s, libraryfunc_s};
extern struct quad* quads_table;

extern unsigned int currQuad;
enum scopespace_t currscopespace(void);
void incurrscopeoffset(void);
void enterscopespace(void);
void exitscopespace(void);
struct expr* newexpr (enum expr_t t);
struct expr* newexpr_conststring (char * s);
struct expr* newexpr_constnum (double d);
struct expr* newexpr_constbool (bool b);
struct expr* lvalue_expr(struct Nodes* sym);
struct expr* fix_elist(struct expr* head);
int nextQuad();
void newtempname();
void resettemp();
void resettempname();
void print_quads(void);

struct symbol {
    enum symbol_t type;
    char* name;
    unsigned int scope;
    unsigned int line;
    unsigned int offset;
    struct symbol* next;
};
enum iopcode{
    assign,      add,          sub,
    mul,         divis,        mod,
    uminus,      and,          or,
    not,         if_eq,        if_noteq,
    if_lesseq,   if_greatereq,  if_less, 
    if_greater,  call,         param,
    ret,         getretval,    funcstart,
    funcend,     tablecreate,
    tablegetelem, tablesetelem, jump
};

enum expr_t{
    var_e,
    tableitem_e,

    programfunc_e,
    libraryfunc_e,

    arithexpr_e,
    boolexpr_e,
    assignexpr_e,
    newtable_e,

    constnum_e,
    constbool_e,
    conststring_e,

    nil_e,
};

struct quad{
    enum iopcode op;
    struct expr* result;
    struct expr* arg1;
    struct expr* arg2;
    unsigned int label;
    unsigned int line;
    unsigned int taddress;
};

struct expr{
    enum expr_t   type;
    struct Nodes*  sym;
    struct expr*    index;
    double   numConst;
    char*    strConst;
    bool boolConst;
    struct expr* next ;
};

ScopeSpace get_curr_space(void);
unsigned int get_curr_offset(void);
void inc_curr_offset(void);
void enter_space(void);
void exit_space(void);
void reset_formal_offset(void);
void reset_local_offset(void);

#endif
