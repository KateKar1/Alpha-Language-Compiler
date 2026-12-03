%{
    #include <stdio.h>
    #include <stdlib.h>
    #include "SymTable.h"
    #include <string.h>
    #include <stdbool.h>
    #include "quad.h"
    #include "target.h"
    extern int yylineno;
    extern char * yytext;
        int yylex(void);
    int maxscope = 0;
    extern FILE *yyin;
    FILE * input_file; 

    int yyerror (char *yaccProvidedMessage) {
        fprintf (stderr, "\033[1;31m%s at line %d  \033[0m\n", yaccProvidedMessage,yylineno);
        return 1;
    }

    SymTable_t  OSymTable;
    int yyparse(void);
    int num_functions = 0; // Counter for unique function names 
    int scope=0;
        int max_scope = 0; 
    int counter = 0;
    bool funcarg = false; 
    int funcflag = 0;  // tracking if we are inside a function
    int loopflag = 0;  // tracking if we are inside a loop
    char fun_name[20]; // Assuming function names are at most 20 characters long

    void update_max_scope(){
        if(scope>maxscope)
            maxscope = scope;
    }

    struct retstack {
        int node;
        struct retstack* next;
        
    };

    struct retstack* returnlabel = NULL;
    struct retstack* returncountstack = NULL;//  to keep track of return statement counts used for nested functions


//STRUCTS FOR CONTINUE AND BREAK

struct lstack {
    int quad;
    struct lstack* next;
};

struct lstack* br_stack = NULL;
struct lstack* cont_stack = NULL;
struct lstack* br_counter_stack = NULL; 
struct lstack* cont_counter_stack = NULL;
struct lstack* loopflag_stack = NULL;

int br_counter = 0;
int cont_counter = 0;

void push_loop_node(struct lstack** stack, int quad_num) {
    struct lstack* new_node = malloc(sizeof(struct lstack));
    new_node->quad = quad_num;
    new_node->next = *stack;
    *stack = new_node;
}

int pop_loop_node(struct lstack** stack) {
    if (*stack == NULL) return -1;
    int q = (*stack)->quad;
    struct lstack* temp = *stack;
    *stack = (*stack)->next;
    free(temp);
    return q;
}

 int return_counter = 0; 

 void push_ret_counter( struct retstack **top, int value){
    struct retstack* new_node = malloc(sizeof(struct retstack));
    new_node->node = value;
    new_node->next = *top;
    *top = new_node;
 }

 int pop_ret_counter(struct retstack **top){
    if(*top == NULL){
        return 0; 
    }

    int value = (*top)->node;
    struct retstack* temp = *top;
    *top = (*top)->next;
    free(temp);
    return value;
 }

void push_retlabel(int quad){
    push_ret_counter(&returnlabel, quad);
    
}

int pop_retlabel(){
    return pop_ret_counter(&returnlabel);
}


int check_lvalue_legality(struct expr* e){
 if (e &&(e->type == programfunc_e || e->type == libraryfunc_e)) {
            printf("\033[1;31mError: Line %d: function used as l-value\033[0m\n",
                   yylineno);
            return 1;
        }
    return 0;

}

%}

%union{ // types of values that can be returned by the lexer and used in the parser
char * stringValue;
int intValue;
double doubleValue;
struct expr* exprValue;
}


%start program
%token IF ELSE WHILE FOR FUNCTION RETURN BREAK CONTINUE AND OR NOT LOCALID
%token TRUE FALSE NIL COMMA EQUALOP UNEQUALOP ASSIGNOP MINOP DIVOP PLUSOP 
%token PLUSOP2 MINOP2 LESSOP GREATEROP GREATEREQUALOP LESSEQUALOP MULOP
%token MODOP DOT2 DOT CURLYOPEN CURLYCLOSE BRACKETOPEN BRACKETCLOSE
%token PAROPEN PARCLOSE SEMICOLON

%token <stringValue> STRING 

%token COLON COLON2

%token <stringValue>ID
%token <intValue>INT
%token <doubleValue> REAL


%right ASSIGNOP
%left OR
%left AND
%nonassoc EQUALOP UNEQUALOP 
%nonassoc GREATEROP GREATEREQUALOP LESSOP LESSEQUALOP 
%left PLUSOP MINOP 
%left MULOP DIVOP MODOP
%right NOT PLUSOP2 MINOP2 UMINUS
%left DOT DOT2
%left BRACKETOPEN BRACKETCLOSE
%left PAROPEN PARCLOSE
%nonassoc ELSE
%type <exprValue> expr term assignexpr call callsuffix normcall methodcall elist optional_elist 
%type <exprValue> objectdef indexed indexedelem const primary lvalue member funcdef funcprefix 
%type <exprValue> ifprefix elseprefix whileprefix whilecondition forprefix M N

%%

program : /* empty */
        | program stmt { printf("program -> program stmt\n"); }
        ;

stmt
    :
     expr SEMICOLON {
        printf("expr SEMICOLON->stmt\n");
    }
    | ifstmt {
        printf("ifstm->stmt\n");
    }
    | whilestmt {
        printf("whilestm->stmt\n");
    }
    | forstmt {
        printf("forstm->stmt\n");
    }
    | returnstmt {
        printf("returnstmt->stmt\n");
    }
    | BREAK SEMICOLON {
        if (loopflag == 0) {
            printf("\033[1;31mError: Line %d: 'break' statement not within a loop\033[0m\n", yylineno);
        }else{
        push_loop_node(&br_stack, nextQuad());
        br_counter++;
        emit(jump, NULL, NULL, NULL, 0, yylineno);
       
        }
        printf("break SEMICOLON->stmt\n");
    }
    | CONTINUE SEMICOLON {
        if (loopflag == 0) {
            printf("\033[1;31mError: Line %d: 'continue' statement not within a loop\033[0m\n", yylineno);
        }else{
        push_loop_node(&cont_stack, nextQuad());
        cont_counter++;
        emit(jump, NULL, NULL, NULL, 0, yylineno);
        }
        printf("continue SEMICOLON->stmt\n");
    }
    | block {
        printf("block->stmt\n");
    }
    | funcdef {
        printf("funcdef->stmt\n");
    }
    | SEMICOLON {
        printf("SEMICOLON->stmt\n");
    }
    ; 

expr : assignexpr   { $$ = $1; printf("assignexpr->expr\n");}  
    | expr PLUSOP expr {
    $$ = newexpr(arithexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(add, $1, $3, $$, 0, yylineno);
     printf("expr PLUSOP expr->expr\n");
     }
    | expr MINOP expr  {
    $$ = newexpr(arithexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(sub, $1, $3, $$, 0, yylineno);
    printf("expr MINOP expr->expr\n");
    }
    | expr MULOP expr  {
    $$ = newexpr(arithexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(mul, $1, $3, $$, 0, yylineno);
    printf("expr MULOP expr->expr\n");
    }
    | expr DIVOP expr  {
    $$ = newexpr(arithexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(divis, $1, $3, $$, 0, yylineno);
    printf("expr DIVOP expr->expr\n");
    }
    | expr MODOP expr  {
    $$ = newexpr(arithexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(mod, $1, $3, $$, 0, yylineno);
    printf("expr MODOP expr->expr\n");
    }
    | expr GREATEROP expr  {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(if_greater, $1, $3,NULL,nextQuad() + 4, yylineno);
    emit(assign, newexpr_constbool(false), NULL, $$, 0, yylineno);
    emit(jump, NULL, NULL, NULL, nextQuad() + 3, yylineno);
    emit(assign, newexpr_constbool(true), NULL, $$, 0, yylineno);
    
    printf("expr GREATEROP expr->expr\n");
    }   
    | expr GREATEREQUALOP expr {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(if_greatereq, $1, $3,NULL,nextQuad() + 4, yylineno);
    emit(assign, newexpr_constbool(false), NULL, $$, 0, yylineno);
    emit(jump, NULL, NULL, NULL, nextQuad() + 3, yylineno);
    emit(assign, newexpr_constbool(true), NULL, $$, 0, yylineno);

    printf("expr GREATEREQUALOP expr->expr\n");
    }
    | expr LESSOP expr {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(if_less, $1, $3,NULL,nextQuad() + 4, yylineno);
    emit(assign, newexpr_constbool(false), NULL, $$, 0, yylineno);
    emit(jump, NULL, NULL, NULL, nextQuad() + 3, yylineno);
    emit(assign, newexpr_constbool(true), NULL, $$, 0, yylineno);

    printf("expr LESSOP expr->expr\n");
    }
    | expr LESSEQUALOP expr    {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(if_lesseq, $1, $3,NULL,nextQuad() + 4, yylineno);
    emit(assign, newexpr_constbool(false), NULL, $$, 0, yylineno);
    emit(jump, NULL, NULL, NULL, nextQuad() + 3, yylineno);
    emit(assign, newexpr_constbool(true), NULL, $$, 0, yylineno);

    printf("expr LESSEQUALOP expr->expr\n");
    }
    | expr EQUALOP expr    {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(if_eq, $1, $3,NULL,nextQuad() + 4, yylineno);
    emit(assign, newexpr_constbool(false), NULL, $$, 0, yylineno);
    emit(jump, NULL, NULL, NULL, nextQuad() + 3, yylineno);
    emit(assign, newexpr_constbool(true), NULL, $$, 0, yylineno);
    printf("expr EQUALOP expr->expr\n");
    }
    | expr UNEQUALOP expr  {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(if_noteq, $1, $3,NULL,nextQuad() + 4, yylineno);
    emit(assign, newexpr_constbool(false), NULL, $$, 0, yylineno);
    emit(jump, NULL, NULL, NULL, nextQuad() + 3, yylineno);
    emit(assign, newexpr_constbool(true), NULL, $$, 0, yylineno);
    printf("expr UNEQUALOP expr->expr\n");
    }
    | expr AND expr    {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(and, $1, $3, $$, 0, yylineno);
    printf("expr and expr->expr\n");
    }
    | expr OR expr {
    $$ = newexpr(boolexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(or, $1, $3, $$, 0, yylineno);
    printf("expr or expr->expr\n");
    }
    | term  {
    $$ = $1; 
    printf("term->expr\n");}
    ;

term : PAROPEN expr PARCLOSE    { $$ = $2; printf("PAROPEN expr PARCLOSE->term\n");}
    | MINOP expr %prec UMINUS  {
    $$=newexpr(arithexpr_e);
    $$->sym = new_temp(OSymTable);
    emit(uminus, $2, NULL, $$, 0, yylineno );
    printf("MINOP expr->term\n");
    }
    | NOT expr {
     $$ = newexpr(boolexpr_e);
     $$->sym = new_temp(OSymTable);
     emit(not, $2, NULL, $$, 0, yylineno);
     printf("not expr->term\n");
     }
    | PLUSOP2 lvalue   {
         if(check_lvalue_legality($2)){
            $$ = $2; 
           
        }else{
    struct expr* one = newexpr_constnum(1);
    if ($2 && $2->type == tableitem_e) {
        struct expr* table_elem = emit_iftableitem($2);
        emit(add, table_elem , one, table_elem  , 0, yylineno);
        emit(tablesetelem, $2, $2->index, table_elem , 0, yylineno);
        $$ = table_elem;
    }else{
        emit (add, $2, one, $2, 0, yylineno);
        $$ = newexpr(assignexpr_e);
        $$->sym = new_temp(OSymTable);
        emit(assign, $2, NULL, $$, 0, yylineno);
    }
        }
     printf("PLUSOP2 lvalue->term\n");
     }
    | lvalue PLUSOP2  {
         
        if(check_lvalue_legality($1)){
            $$ = $1; 
           
        }else{
    struct expr* one = newexpr_constnum(1);
    if ($1 && $1->type == tableitem_e) {
        struct expr* table_elem = emit_iftableitem($1);
        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);
        emit(assign, table_elem, NULL, $$, 0, yylineno);
        emit(add, table_elem , one, table_elem, 0, yylineno);
        emit(tablesetelem, $1, $1->index, table_elem, 0, yylineno);
        }else{
        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);
        emit(assign, $1, NULL, $$, 0, yylineno);
        emit(add, $1, one, $1, 0, yylineno);
        }
        }
     printf("lvalue PLUSOP2->term\n");
     }  
    | MINOP2 lvalue    { 
         if(check_lvalue_legality($2)){
            $$ = $2;
        }else{
    struct expr* one = newexpr_constnum(1);
    if ($2 && $2->type == tableitem_e) {
        struct expr* table_elem = emit_iftableitem($2);
        emit(sub, table_elem, one, table_elem, 0, yylineno);
        emit(tablesetelem, $2, $2->index, table_elem, 0, yylineno);
        $$ = table_elem;
       }else{
        emit(sub, $2, one, $2, 0, yylineno);
        $$ = newexpr(assignexpr_e);
        $$->sym = new_temp(OSymTable);
        emit(assign, $2, NULL, $$, 0, yylineno);
       }
        }
    printf("MINOP2 lvalue->term\n");
    }
    | lvalue MINOP2    {
         if(check_lvalue_legality($1)){
            $$ = $1;
        }else{
    struct expr* one = newexpr_constnum(1);
    if ($1 && $1->type == tableitem_e) {
        struct expr* table_elem = emit_iftableitem($1);
        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);
        emit(assign, table_elem, NULL, $$, 0, yylineno);
        emit(sub, table_elem, one, table_elem, 0, yylineno);
        emit(tablesetelem, $1, $1->index, table_elem, 0, yylineno);
        }else{
        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);
        emit(assign, $1, NULL, $$, 0, yylineno);
        emit(sub, $1, one, $1, 0, yylineno);
        }
        }
     printf("lvalue MINOP2->term\n");
     }
    | primary  { $$ = $1; printf("primary->term\n");}
    ;

assignexpr
    : lvalue ASSIGNOP expr {
        if ($1 && ($1->type == programfunc_e || $1->type == libraryfunc_e)) {
            printf("\033[1;31mError: Line %d: function used as l-value\033[0m\n",
                   yylineno);
        }

       else if ($1 && $1->type == tableitem_e) {
            emit(tablesetelem, $1, $1->index, $3, 0, yylineno);

            $$ = newexpr(assignexpr_e);
            $$->sym = new_temp(OSymTable);
             emit(assign, $3, NULL, $$, 0, yylineno);

        } else {
            emit(assign, $3, NULL, $1, 0, yylineno);

            $$ = newexpr(assignexpr_e);
            $$->sym = new_temp(OSymTable);

            emit(assign, $1, NULL, $$, 0, yylineno);
        }

        printf("lvalue ASSIGNOP expr->assignexpr\n");
    }
    ;

primary
    : lvalue {
        $$ = emit_iftableitem($1);
        printf("lvalue->primary\n");
    }
    | call {
        $$ = $1;
        printf("call->primary\n");
    }
    | objectdef {
        $$ = $1;
        printf("objectdef->primary\n");
    }
    | PAROPEN funcdef PARCLOSE {
        $$ = $2;
        printf("PAROPEN funcdef PARCLOSE->primary\n");
    }
    | const {
        $$ = $1;
        printf("const->primary\n");
    }
    ;

lvalue
    : ID {
        struct Nodes* res = handle_usage(OSymTable, $1, scope, yylineno);
        $$ = lvalue_expr(res);

        printf("ID->lvalue\n");
    }
    | LOCALID ID {
        struct Nodes* res = lookup(OSymTable, $2, scope);

        if (res == NULL) {
            res = handle_declaration(OSymTable, $2, scope, yylineno,
                                     (scope == 0) ? GLOB : LOC);
        }

        $$ = lvalue_expr(res);

        printf("LOCAL ID->lvalue\n");
    }
    | COLON2 ID {
        struct Nodes* res = handle_global_access(OSymTable, $2, yylineno);
        $$ = lvalue_expr(res);

        printf("COLON2 ID->lvalue\n");
    }
    | member {
        $$ = $1;
        printf("member->lvalue\n");
    }
    ;
member
    : lvalue DOT ID {
        $$ = member_item($1, $3);
        printf("lvalue DOT ID->member\n");
    }
    | lvalue BRACKETOPEN expr BRACKETCLOSE {
        struct expr* table = emit_iftableitem($1);

        $$ = newexpr(tableitem_e);
        $$->sym = table->sym;
        $$->index = $3;

        printf("lvalue BRACKETOPEN expr BRACKETCLOSE->member\n");
    }
    | call DOT ID {
        $$ = member_item($1, $3);
        printf("call DOT ID->member\n");
    }
    | call BRACKETOPEN expr BRACKETCLOSE {
        struct expr* table = emit_iftableitem($1);

        $$ = newexpr(tableitem_e);
        $$->sym = table->sym;
        $$->index = $3;

        printf("call BRACKETOPEN expr BRACKETCLOSE->member\n");
    }
    ;
call
    : lvalue callsuffix {
        struct expr* func;
        struct expr* args;
        if($2 && $2->type == tableitem_e){
            func = emit_iftableitem(member_item($1, $2->strConst));
            $1->next = $2->next;
            args = fix_elist($1);
        }else{
            func = emit_iftableitem($1);
            args = $2;
        }

        while (args != NULL) {
            emit(param, args, NULL, NULL, 0, yylineno);
            args = args->next;
        }
        emit (call, func, NULL, NULL, 0, yylineno);
        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);
        emit(getretval, NULL, NULL, $$, 0, yylineno);
        printf("lvalue callsuffix->call\n");
    }
    /* |lvalue normcall {
        struct expr* func = emit_iftableitem($1);
        struct expr* args = $2;

        while (args != NULL) {
            emit(param, args, NULL, NULL, 0, yylineno);
            args = args->next;
        }

        emit(call, func, NULL, NULL, 0, yylineno);

        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);

        emit(getretval, NULL, NULL, $$, 0, yylineno);

        printf("lvalue normcall->call\n");
    } */
    | call PAROPEN PARCLOSE {
        emit(call, $1, NULL, NULL, 0, yylineno);

        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);

        emit(getretval, NULL, NULL, $$, 0, yylineno);

        printf("call PAROPEN PARCLOSE->call\n");
    }
    | call PAROPEN elist PARCLOSE {
        struct expr* args = $3;

        while (args != NULL) {
            emit(param, args, NULL, NULL, 0, yylineno);
            args = args->next;
        }

        emit(call, $1, NULL, NULL, 0, yylineno);

        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);

        emit(getretval, NULL, NULL, $$, 0, yylineno);

        printf("call PAROPEN elist PARCLOSE->call\n");
    }
    | PAROPEN funcdef PARCLOSE PAROPEN elist PARCLOSE {
        struct expr* args = $5;

        while (args != NULL) {
            emit(param, args, NULL, NULL, 0, yylineno);
            args = args->next;
        }

        emit(call, $2, NULL, NULL, 0, yylineno);

        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);

        emit(getretval, NULL, NULL, $$, 0, yylineno);

        printf("PAROPEN funcdef PARCLOSE PAROPEN elist PARCLOSE->call\n");
    }
    | PAROPEN funcdef PARCLOSE PAROPEN PARCLOSE {
        emit(call, $2, NULL, NULL, 0, yylineno);

        $$ = newexpr(var_e);
        $$->sym = new_temp(OSymTable);

        emit(getretval, NULL, NULL, $$, 0, yylineno);

        printf("PAROPEN funcdef PARCLOSE PAROPEN PARCLOSE->call\n");
    }
    ;

callsuffix
    : normcall {
        $$ = $1;
        printf("normcall->callsuffix\n");
    }
    | methodcall {
        $$ = $1;
        printf("methodcall->callsuffix\n");
    }
    ;

normcall
    : PAROPEN elist PARCLOSE {
        $$ = $2;
        printf("PAROPEN elist PARCLOSE->normcall\n");
    }
    | PAROPEN PARCLOSE {
        $$ = NULL;
        printf("PAROPEN PARCLOSE->normcall\n");
    }
    ;
methodcall
    : DOT2 ID PAROPEN elist PARCLOSE {
        $$ = newexpr(tableitem_e);
        $$->strConst = strdup($2);
        $$->next = $4;
        printf("DOT2 ID PAROPEN elist PARCLOSE->methodcall\n");
    }
    | DOT2 ID PAROPEN PARCLOSE {
        $$ = newexpr(tableitem_e);
        $$->strConst = strdup($2);
        $$->next = NULL;
        printf("DOT2 ID PAROPEN PARCLOSE->methodcall\n");
    }
    ;

elist
    : expr {
        $$ = $1;
        printf("elist->elist\n");
    }
    | elist COMMA expr {
        $3->next = $1;
        $$ = $3;
        printf("elist COMMA expr->elist\n");
    }
    ;

optional_elist : /* empty */ {$$ = NULL;}
    | elist {$$ =$1;}
    ;

objectdef
    : BRACKETOPEN elist BRACKETCLOSE {
        struct expr* table = newexpr(newtable_e);
        table->sym = new_temp(OSymTable);

        emit(tablecreate, NULL, NULL, table, 0, yylineno);

        struct expr* list = fix_elist($2);
        int i = 0;

        while (list != NULL) {
            emit(tablesetelem,
                 table,
                 newexpr_constnum(i),
                 list,
                 0,
                 yylineno);

            list = list->next;
            i++;
        }

        $$ = table;

        printf("BRACKETOPEN elist BRACKETCLOSE->objectdef\n");
    }
    | BRACKETOPEN indexed BRACKETCLOSE {
        struct expr* table = newexpr(newtable_e);
        table->sym = new_temp(OSymTable);
        emit(tablecreate, NULL, NULL, table, 0, yylineno);
        struct expr* list = fix_elist($2);
        while (list != NULL) {
            emit(tablesetelem, table, list->index, list, 0, yylineno);
            list = list->next;
        }
        $$ = table;
        printf("BRACKETOPEN indexed BRACKETCLOSE->objectdef\n");
    }
    | BRACKETOPEN BRACKETCLOSE {
        $$ = newexpr(newtable_e);
        $$->sym = new_temp(OSymTable);

        emit(tablecreate, NULL, NULL, $$, 0, yylineno);

        printf("BRACKETOPEN BRACKETCLOSE->objectdef\n");
    }
    ;

indexed : indexedelem  {
        $$ = $1; 
        printf("indexedelem->indexed\n");
        }
        | indexed COMMA indexedelem  {
            $3->next = $1;
            $$ = $3;
             printf("indexed COMMA indexedelem->indexed\n");}
        ;


indexedelem : CURLYOPEN expr COLON expr CURLYCLOSE  {
    $4->index = $2;
    $$ = $4;
     printf("CURLYOPEN expr COLON expr CURLYCLOSE->indexedelem\n");}
            ;

 oblock: CURLYOPEN {
                scope++;
                update_max_scope();
            } stmt {
                printf("CBRACES_OPEN stmt->openblock\n");
            }
        | oblock stmt {
                printf("openblock stmt->openblock\n");
            }
        ; 

block
    : CURLYOPEN {
        scope++;
        update_max_scope();
      } CURLYCLOSE {
        printf("CURLYOPEN CURLYCLOSE->block\n");
        hide(OSymTable, scope);
        scope--;
      }
    | oblock CURLYCLOSE {
        printf("oblock CURLYCLOSE->block\n");
        hide(OSymTable, scope);
        scope--;
      }
    ;

stmtlist : /* empty */
        | stmtlist stmt
        ;
funcblock 
: CURLYOPEN stmtlist CURLYCLOSE {
        printf("CURLYOPEN stmlist CURLYCLOSE->funcblock\n");
        hide(OSymTable, scope);
        scope--;
    }
    /* | CURLYOPEN CURLYCLOSE {
        printf("CURLYOPEN CURLYCLOSE->funcblock\n");
        hide(OSymTable, scope);
        scope--;
    } */
    ;

funcprefix
    : FUNCTION ID {
        
        struct Nodes* sym = handle_declaration(OSymTable, $2, scope, yylineno, USERFUNC);

        $$ = lvalue_expr(sym);

        $$->numConst = nextQuad();
        emit(jump, NULL, NULL, NULL, 0, yylineno);

        if (sym && sym->value.func) {
            sym->value.func->addr = nextQuad();
        }

        emit(funcstart, NULL, NULL, $$, 0, yylineno);

        enter_space();
        reset_formal_offset();

        push_loop_node(&br_counter_stack, br_counter);
        push_loop_node(&cont_counter_stack, cont_counter);
        br_counter = 0;
        cont_counter = 0;
        push_loop_node(&loopflag_stack, loopflag);
        loopflag = 0;

        push_ret_counter(&returncountstack,return_counter); 
        return_counter = 0;

        printf("FUNCTION ID->funcprefix\n");
    }
    | FUNCTION {
        sprintf(fun_name, "$%d", num_functions);
        num_functions++;

        struct Nodes* sym = handle_declaration(OSymTable, fun_name, scope, yylineno, USERFUNC);

        $$ = lvalue_expr(sym);

        
        $$->numConst = nextQuad();
        emit(jump, NULL, NULL, NULL, 0, yylineno);

        enter_space();
        reset_formal_offset();

        if (sym && sym->value.func) {
            sym->value.func->addr = nextQuad();
        }

        emit(funcstart, NULL, NULL, $$, 0, yylineno);
         push_loop_node(&br_counter_stack, br_counter);
        push_loop_node(&cont_counter_stack, cont_counter);
        br_counter = 0;
        cont_counter = 0;
        push_loop_node(&loopflag_stack, loopflag);
        loopflag = 0;
        push_ret_counter(&returncountstack,return_counter); 
        return_counter = 0;
        printf("FUNCTION->funcprefix\n");
    }
    ;

funcdef
    : funcprefix PAROPEN {
        scope++;
        update_max_scope();
        funcflag++;
    } idlist PARCLOSE {
        enter_space();          
        reset_local_offset();  
    } funcblock {
        funcflag--;

        if ($1 && $1->sym && $1->sym->value.func) {
         $1->sym->value.func->total_locals = get_curr_offset();
      }
        exit_space();          
        exit_space();          

        int funcend_label = nextQuad()+1;
        while(return_counter > 0){
            int ret_quad = pop_retlabel();
            patch_label(ret_quad, funcend_label);
            return_counter--;
        }
        emit(funcend, NULL, NULL, $1, 0, yylineno);
        br_counter = pop_loop_node(&br_counter_stack);
        cont_counter = pop_loop_node(&cont_counter_stack);
        loopflag = pop_loop_node(&loopflag_stack);
        return_counter = pop_ret_counter(&returncountstack);

        patch_label((unsigned int)$1->numConst, nextQuad()+1);

        $$ = $1;

        printf("funcprefix PAROPEN idlist PARCLOSE funcblock->funcdef\n");
    }
    ;

const
    : INT {
        $$ = newexpr_constnum($1);
        printf("INTEGER->const\n");
    }
    | REAL {
        $$ = newexpr_constnum($1);
        printf("REAL->const\n");
    }
    | STRING {
        $$ = newexpr_conststring($1);
        printf("STRING->const\n");
    }
    | NIL {
        $$ = newexpr(nil_e);
        printf("NIL->const\n");
    }
    | TRUE {
        $$ = newexpr_constbool(true);
        printf("TRUE->const\n");
    }
    | FALSE {
        $$ = newexpr_constbool(false);
        printf("FALSE->const\n");
    }
    ;
        
idlist : /* empty */
        |ID {
            handle_declaration(OSymTable, $1, scope, yylineno,FORMAL);
            printf("ID->idlist\n");
            }
        | idlist COMMA ID {
             handle_declaration(OSymTable, $3, scope, yylineno,FORMAL);
            printf("idlist COMMA ID->idlist\n");
            }
        ;

ifprefix
        : IF PAROPEN expr PARCLOSE {
            emit(if_eq, $3, newexpr_constbool(true), NULL,nextQuad() + 3, yylineno);
            $$ = newexpr_constnum(nextQuad()+1);
            emit(jump, NULL, NULL, NULL, 0, yylineno);
           
         }
         ;
elseprefix
        : ELSE {
             $$ = newexpr_constnum(nextQuad()+1);
            emit(jump, NULL, NULL, NULL, 0, yylineno);
            
           
        }
         ;

ifstmt : ifprefix stmt{
    patch_label((int)$1->numConst-1, nextQuad()+1);
    printf("ifprefix stmt->ifstmt\n");
    }
    | ifprefix stmt elseprefix stmt {
    patch_label((int)$1->numConst-1, (int)$3->numConst + 1);
    patch_label((int)$3->numConst-1, nextQuad()+1);
    printf("ifprefix stmt elseprefix stmt->ifstmt\n");
    }
    ;


whileprefix
    : WHILE {
        $$ = newexpr(constnum_e);
        $$->numConst = nextQuad();
        
        push_loop_node(&br_counter_stack, br_counter); 
        push_loop_node(&cont_counter_stack, cont_counter);

        br_counter = 0;
        cont_counter = 0;
        loopflag++;
    }
    ;
whilecondition
    : PAROPEN expr PARCLOSE {
        emit(if_eq, $2, newexpr_constbool(true), NULL, nextQuad() + 3, yylineno);
        $$ = newexpr(constnum_e);
        $$->numConst = nextQuad();
        emit(jump, NULL, NULL, NULL, 0, yylineno);
    }
    ;
whilestmt : whileprefix whilecondition stmt {
    int start = (int)$1->numConst;
    int false_label = (int)$2->numConst;
    emit(jump, NULL, NULL, NULL,start+1, yylineno);
    int exit_loop = nextQuad()+1;
    patch_label(false_label, exit_loop);
    while (br_counter > 0) {
            int q = pop_loop_node(&br_stack);
            patch_label(q, exit_loop);
            br_counter--;
        }
    while (cont_counter > 0) {
            int q = pop_loop_node(&cont_stack);
            patch_label(q, start+1);
            cont_counter--;
        }
    br_counter = pop_loop_node(&br_counter_stack);
    cont_counter = pop_loop_node(&cont_counter_stack);
    loopflag--;
    printf("whileprefix whilecondition stmt->whilestmt\n");
    }
    ;
M
    :{
        $$ = newexpr(constnum_e);
        $$->numConst = nextQuad();
    };

N 
    : {
        $$ = newexpr(constnum_e);
        $$->numConst = nextQuad();
    };
forprefix : FOR PAROPEN optional_elist SEMICOLON M expr SEMICOLON {
    $$ = newexpr(constnum_e);
    push_loop_node(&br_counter_stack, br_counter);
    push_loop_node(&cont_counter_stack, cont_counter);
    br_counter = 0;
    cont_counter = 0;
    $$->index = $5;
    $$->numConst = nextQuad(); 
    emit(if_eq, $6, newexpr_constbool(true), NULL,0, yylineno);
    struct expr* jump_out = newexpr(constnum_e);
    jump_out->numConst = nextQuad();
    emit(jump, NULL, NULL, NULL, 0, yylineno); 
    $$->next = jump_out;
    loopflag++;
    
}
;

forstmt : forprefix M optional_elist { emit(jump, NULL, NULL, NULL, (int)$1->index->numConst+1, yylineno); 
}N PARCLOSE stmt {
    int condition_start = (int)$1->index->numConst;
    int ifeq_quad       = (int)$1->numConst;
    int false_label     = (int)$1->next->numConst;
    int incr_start      = (int)$2->numConst;
    int body            = (int)$5->numConst;

    patch_label(ifeq_quad, body+1);

    emit(jump, NULL, NULL, NULL, incr_start+1, yylineno);
    int exit_loop = nextQuad()+1;
    patch_label(false_label, exit_loop);
   

    while (br_counter > 0) {
            int q = pop_loop_node(&br_stack);
            patch_label(q, exit_loop);
            br_counter--;
        }
    while (cont_counter > 0) {
            int q = pop_loop_node(&cont_stack);
            patch_label(q, incr_start+1);
            cont_counter--;
        }

    br_counter = pop_loop_node(&br_counter_stack);
    cont_counter = pop_loop_node(&cont_counter_stack);

    loopflag--;

    printf("for PAROPEN optional_elist SEMICOLON expr SEMICOLON optional_elist PARCLOSE stmt->forstmt\n");
}
;
    

returnstmt
    : RETURN expr SEMICOLON {
        if (funcflag == 0) {
            printf("\033[1;31mError: Line %d: 'return' statement not within a function\033[0m\n",
                   yylineno);
        }else{

        emit(ret, NULL, NULL, $2, 0, yylineno);
        push_retlabel(nextQuad());
        return_counter++;
        emit(jump, NULL, NULL, NULL,0, yylineno);
        }
        printf("return expr SEMICOLON->returnstmt\n");
    }
    | RETURN SEMICOLON {
        if (funcflag == 0) {
            printf("\033[1;31mError: Line %d: 'return' statement not within a function\033[0m\n",
                   yylineno);
        }else{

        emit(ret, NULL, NULL, NULL, 0, yylineno);
        push_retlabel(nextQuad());
        return_counter++;
        emit(jump, NULL, NULL, NULL,0, yylineno);
        }
        printf("return SEMICOLON->returnstmt\n");
    }
    ;

%%



int main(int argc, char *argv[]) {
    OSymTable = makeNew_symtable(); 
   

    if (OSymTable == NULL) {
        printf("Failed to initialize symbol table.\n");
        return 1;
    }
    if (argc < 2) {
        printf("Usage: %s input_file\n", argv[0]);
        return 1;
    }

    FILE *input_file = fopen(argv[1], "r");
    if (!input_file) {
        perror("Error opening file");
        return 1;
    }
    yyin = input_file;


    if (yyparse() == 0) {
        printf("\tParsing completed successfully!\n");
       

}

    else 
        printf("\tParsing failed.\n");
        
    print_symtable(OSymTable, maxscope);
    print_quads();
    generate_target();
    print_instructions();
    generate_binaryfile("program.abc");
    fclose(input_file);

    return 0;
} 