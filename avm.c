#include "avm.h"
#include "target.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>

#define AVM_TABLE_HASHSIZE 211
#define MAGICNUMBER 123456789u
#define AVM_STACKSIZE 4096
#define AVM_STACKENV_SIZE 4
#define AVM_NUMACTUALS_OFFSET 4
#define AVM_SAVEDPC_OFFSET 3
#define AVM_SAVEDTOP_OFFSET 2
#define AVM_SAVEDTOPSP_OFFSET 1
#define AVM_ENDING_PC codeSize
#define AVM_MAX_INSTRUCTIONS jump_v 

#define execute_add execute_arithmetic
#define execute_sub execute_arithmetic
#define execute_mul execute_arithmetic
#define execute_div execute_arithmetic
#define execute_mod execute_arithmetic

#define execute_jle execute_cmp
#define execute_jge execute_cmp
#define execute_jl  execute_cmp
#define execute_jg  execute_cmp

#define execute_and execute_logical
#define execute_or  execute_logical
#define execute_not execute_logical

instruction* instructions = NULL;
unsigned currInstr = 0;
unsigned totalInstr = 0;

double* numConsts = NULL;
unsigned totalNumConsts = 0;

char** stringConsts = NULL;
unsigned totalStringConsts = 0;

char** namedLibfuncs = NULL;
unsigned totalNamedLibfuncs = 0;

userfunc* userFuncs = NULL;
unsigned totalUserFuncs = 0;
unsigned totalGlobals = 0;

unsigned programtop =0;

unsigned hash_s = 5381;


typedef enum avm_memcell_t {
    number_m = 0,
    string_m = 1,
    bool_m = 2,
    table_m = 3,
    userfunc_m = 4,
    libfunc_m = 5,
    nil_m = 6,
    undef_m = 7
} avm_memcell_t;

typedef struct avm_memcell {
    avm_memcell_t type;
    union {
        double numVal;
        char* strVal;
        unsigned char boolVal;
        unsigned funcVal; 
        char* libfuncVal; 
        struct avm_table* tableVal;
    } data;
} avm_memcell;

typedef struct avm_bucket{
    avm_memcell              key;
    avm_memcell              value;
    struct avm_bucket* next;
} avm_bucket;

typedef struct avm_table {
    unsigned referenceCounter;
    unsigned total;
    avm_bucket* string_keys_array[AVM_TABLE_HASHSIZE];  
    avm_bucket* num_keys_array[AVM_TABLE_HASHSIZE];  
} avm_table;

typedef void (*execute_func_t)(instruction*);
avm_memcell stack[AVM_STACKSIZE];
void execute_arithmetic(instruction* instr);
void execute_assign(instruction* instr);
void execute_add(instruction* instr);
void execute_sub(instruction* instr);
void execute_mul(instruction* instr);
void execute_div(instruction* instr);
void execute_mod(instruction* instr);
void execute_uminus(instruction* instr);
void execute_and(instruction* instr);
void execute_or(instruction* instr);
void execute_not(instruction* instr);
void execute_jeq(instruction* instr);
void execute_jne(instruction* instr);
void execute_jle(instruction* instr);
void execute_jge(instruction* instr);
void execute_jl(instruction* instr);
void execute_jg(instruction* instr);
void execute_jump(instruction* instr);
void execute_call(instruction* instr);
void execute_pusharg(instruction* instr);
void execute_funcenter(instruction* instr);
void execute_funcexit(instruction* instr);
void execute_newtable(instruction* instr);
void execute_tablegetelem(instruction* instr);
void execute_tablesetelem(instruction* instr);
void execute_nop(instruction* instr);
unsigned avm_HashString(const char* str);
unsigned avm_HashNum(double num);
void avm_memcellclear(avm_memcell* cell);
void avm_tabledestroy(avm_table* t);
void avm_destroybuckets(avm_bucket** p);
void libfunc_objectcopy(void);
void libfunc_objectmemberkeys(void);
void libfunc_objecttotalmembers(void);


avm_table* avm_tablenew(void);
void avm_table_incref(avm_table* t);
void avm_table_decref(avm_table* t);

void avm_tablesetelem(avm_table* table, avm_memcell* i, avm_memcell* value);
avm_memcell* avm_tablegetelem(avm_table* table, avm_memcell* i);

unsigned topsp = AVM_STACKSIZE - 1;
unsigned top   = AVM_STACKSIZE - 1;
unsigned pc   = 0;
unsigned char executionFinished = 0;
unsigned totalActuals = 0;
unsigned currLine = 0;
unsigned codeSize = 0;
instruction* code = (instruction*) 0;

avm_memcell retval;

avm_memcell ax, bx, cx;

void init_avmstack(void) {
    for (unsigned i = 0; i < AVM_STACKSIZE; ++i) {
        stack[i].type = undef_m;
    }
}

static unsigned read_unsigned(FILE* f) {
   unsigned val;
   fread(&val, sizeof(unsigned), 1, f);
    return val;
}


static double read_number(FILE* f) {
    double val;
    fread(&val, sizeof(double), 1, f);
    return val;
}

static char* read_string(FILE* f) {
    unsigned len = read_unsigned(f);
    char* str = malloc(len + 1);
    assert (str);
    fread(str, sizeof(char), len, f);
    str[len] = '\0';
    return str;
}
void read_binaryfile(const char* filename){
FILE* bin_fp = fopen(filename, "rb");
    
    if (!bin_fp) {
        perror("Could not open binary file for reading");
        return;
    }

    unsigned magic_num = read_unsigned(bin_fp);
    if (magic_num != MAGICNUMBER) {
        fprintf(stderr, "Invalid binary file format\n");
        fclose(bin_fp);
        return;
    }
 totalGlobals = read_unsigned(bin_fp);
 totalNumConsts = read_unsigned(bin_fp);
 numConsts = malloc(totalNumConsts * sizeof(double));
 assert (numConsts || totalNumConsts == 0);
unsigned i = 0;
while (i < totalNumConsts) {
    numConsts[i] = read_number(bin_fp);
    i++;
}

totalStringConsts = read_unsigned(bin_fp);
stringConsts = malloc(totalStringConsts * sizeof(char*));
assert (stringConsts || totalStringConsts == 0);
i = 0;
while (i < totalStringConsts) {
    stringConsts[i] = read_string(bin_fp);
    i++;
}

totalNamedLibfuncs = read_unsigned(bin_fp);
namedLibfuncs = malloc(totalNamedLibfuncs * sizeof(char*));
assert (namedLibfuncs || totalNamedLibfuncs == 0);

i=0;
while (i < totalNamedLibfuncs) {
    namedLibfuncs[i] = read_string(bin_fp);
    i++;
}

totalUserFuncs = read_unsigned(bin_fp);
userFuncs = malloc(totalUserFuncs * sizeof(userfunc));
assert (userFuncs || totalUserFuncs == 0);

i=0;
while (i < totalUserFuncs) {
    userFuncs[i].address = read_unsigned(bin_fp);
    userFuncs[i].localSize = read_unsigned(bin_fp);
    userFuncs[i].id = read_string(bin_fp);
    i++;
}

currInstr = read_unsigned(bin_fp);
totalInstr = currInstr;

instructions = malloc(currInstr * sizeof(instruction));
assert (instructions || currInstr == 0);

i=0;
while (i < currInstr) {
    fread(&instructions[i].opcode, sizeof(vmopcode), 1, bin_fp);
    
    fread(&instructions[i].result.type, sizeof(vmarg_t), 1, bin_fp);
    instructions[i].result.val = read_unsigned(bin_fp);
    
    fread(&instructions[i].arg1.type, sizeof(vmarg_t), 1, bin_fp);
    instructions[i].arg1.val = read_unsigned(bin_fp);
    
    fread(&instructions[i].arg2.type, sizeof(vmarg_t), 1, bin_fp);
    instructions[i].arg2.val = read_unsigned(bin_fp);
    
    instructions[i].srcLine = read_unsigned(bin_fp);
    i++;
}

    fclose(bin_fp);

}




static const char* opcodeToString(vmopcode op) {
    switch (op) {
        case assign_v: return "assign";
        case add_v: return "add";
        case sub_v: return "sub";
        case mul_v: return "mul";
        case div_v: return "div";
        case mod_v: return "mod";
        case uminus_v: return "uminus";
        case and_v: return "and";
        case or_v: return "or";
        case not_v: return "not";
        case jeq_v: return "jeq";
        case jne_v: return "jne";
        case jle_v: return "jle";
        case jge_v: return "jge";
        case jl_v: return "jl";
        case jg_v: return "jg";
        case jump_v: return "jump";
        case call_v: return "call";
        case pusharg_v: return "pusharg";
        case funcenter_v: return "funcenter";
        case funcexit_v: return "funcexit";
        case newtable_v: return "newtable";
        case tablegetelem_v: return "tablegetelem";
        case tablesetelem_v: return "tablesetelem";
        case nop_v: return "nop";
        default: return "unknown";
    }
}

static const char* vmargTypeToString(vmarg_t type) {
    switch (type) {
        case label_a: return "label";
        case global_a: return "global";
        case formal_a: return "formal";
        case local_a: return "local";
        case number_a: return "number";
        case string_a: return "string";
        case bool_a: return "bool";
        case nil_a: return "nil";
        case userfunc_a: return "userfunc";
        case libfunc_a: return "libfunc";
        case retval_a: return "retval";
        case undefined_a: return "-";
        default: return "unknown";
    }
}

static void print_vmarg(FILE* f, vmarg* arg) {
    if (arg->type == undefined_a) {
        fprintf(f, "-");
    } else {
        fprintf(f, "%s:%u", vmargTypeToString(arg->type), arg->val);
    }
}

void print_loaded_instructions(void) {
    FILE* f = fopen("loaded_target.txt", "w");
    assert(f);
    fprintf(f, "Total globals: %u\n\n", totalGlobals);
    

    fprintf(f, "Numbers:\n");
    for (unsigned i = 0; i < totalNumConsts; ++i) {
        fprintf(f, "%u: %f\n", i, numConsts[i]);
    }

    fprintf(f, "\nStrings:\n");
    for (unsigned i = 0; i < totalStringConsts; ++i) {
        fprintf(f, "%u: \"%s\"\n", i, stringConsts[i]);
    }

    fprintf(f, "\nLibfuncs:\n");
    for (unsigned i = 0; i < totalNamedLibfuncs; ++i) {
        fprintf(f, "%u: %s\n", i, namedLibfuncs[i]);
    }

    fprintf(f, "\nUserfuncs:\n");
    for (unsigned i = 0; i < totalUserFuncs; ++i) {
        fprintf(f, "%u: addr=%u locals=%u id=%s\n",
                i,
                userFuncs[i].address,
                userFuncs[i].localSize,
                userFuncs[i].id);
    }

    fprintf(f, "Instructions:\n");
    for (unsigned i = 0; i < currInstr; ++i) {
        instruction* t = &instructions[i];

        fprintf(f, "%u: %-15s ", i, opcodeToString(t->opcode));

        print_vmarg(f, &t->result);
        fprintf(f, " ");
        print_vmarg(f, &t->arg1);
        fprintf(f, " ");
        print_vmarg(f, &t->arg2);

        fprintf(f, " [line %u]\n", t->srcLine);
    }

    fclose(f);
}


static char* libfuncs_getused(unsigned index) {
    assert (index < totalNamedLibfuncs);
    return namedLibfuncs[index];
}

avm_memcell* avm_translate_operand (vmarg* arg, avm_memcell* reg) {
    if (!arg || arg->type == undefined_a) return NULL;

    switch (arg->type) {

        
        case global_a: return &stack[AVM_STACKSIZE-1-arg->val];
        case local_a:  return &stack[topsp-arg->val];
        case formal_a: return &stack[topsp+AVM_STACKENV_SIZE+1+arg->val];

        case retval_a: return &retval;

        
        case number_a: {
            reg->type = number_m;
            reg->data.numVal = numConsts[arg->val];
            return reg;
        }

        case string_a: {
            reg->type = string_m;
            reg->data.strVal = stringConsts[arg->val];
            return reg;
        }

        case bool_a: {
            reg->type = bool_m;
            reg->data.boolVal = arg->val;
            return reg;
        }

        case nil_a: reg->type = nil_m; return reg;

        case userfunc_a: {
            reg->type = userfunc_m;
            reg->data.funcVal = arg->val;
            return reg;
        }

        case libfunc_a: {
            reg->type = libfunc_m;
            reg->data.libfuncVal = libfuncs_getused(arg->val);
            return reg;
        }
        default: assert(0); return NULL;
    }
}





execute_func_t executeFuncs[] = {
    execute_assign,
    execute_add,
    execute_sub,
    execute_mul,
    execute_div,
    execute_mod,
    execute_uminus,
    execute_and,
    execute_or,
    execute_not,
    execute_jeq,
    execute_jne,
    execute_jle,
    execute_jge,
    execute_jl,
    execute_jg,
    execute_call,
    execute_pusharg,
    execute_funcenter,
    execute_funcexit,
    execute_newtable,
    execute_tablegetelem,
    execute_tablesetelem,
    execute_nop,
    execute_jump
};


void avm_error(char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "Runtime Error, line %u: ", currLine);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
    executionFinished = 1;

   
}


void avm_destroybuckets(avm_bucket** p) {
    assert(p);
    avm_bucket* current_b = *p;
    while (current_b) {
        avm_bucket* delete_b = current_b;
        current_b = current_b->next;
        avm_memcellclear(&delete_b->key);
        avm_memcellclear(&delete_b->value);
        free(delete_b);
    }
    *p = NULL;
}

void avm_tabledestroy(avm_table* t) {
    assert(t);
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        avm_destroybuckets(&t->string_keys_array[i]);
        avm_destroybuckets(&t->num_keys_array[i]);
    }
    free(t);
}

void avm_table_decref(avm_table* t) {
    assert(t);
    assert(t->referenceCounter > 0);
    if (t->referenceCounter > 0) {
        --t->referenceCounter;
    }
        if (t->referenceCounter == 0) {
            avm_tabledestroy(t);
        }
    }


void avm_memcellclear(avm_memcell* cell) {
    if (!cell) return;
    if (cell->type == string_m && cell->data.strVal) {
        free(cell->data.strVal);
        cell->data.strVal = NULL;
    }else if (cell->type == table_m && cell->data.tableVal) {
       avm_table_decref(cell->data.tableVal);
       cell->data.tableVal = NULL;
    }
    cell->type = undef_m; 
}


void avm_calllibfunc(char* id);
void execute_funcexit(instruction* unused);

unsigned char avm_tobool(avm_memcell* m) {
    assert(m);
    
    switch (m->type) {
        case number_m: return m->data.numVal != 0;
        case string_m: return m->data.strVal[0] != '\0';
        case bool_m:   return m->data.boolVal;
        case table_m:  return 1;
        case userfunc_m: return 1;
        case libfunc_m: return 1;
        case nil_m:    return 0;
        case undef_m: 
        avm_error("'undef' in boolean evaluation!");
        return 0;
        default: assert(0); return 0;
    }
}
typedef double (*arithmetic_func_t)(double x, double y);

double add_impl (double x, double y) { return x + y; }
double sub_impl (double x, double y) { return x - y; }
double mul_impl (double x, double y) { return x * y; }
double div_impl (double x, double y) { 
    if (y == 0) {
        fprintf(stderr, "Runtime Error: Division by zero\n");
        executionFinished = 1;
        return 0;
    }
    return x / y; 
}
double mod_impl (double x, double y) { 
    if (y == 0) {
        fprintf(stderr, "Runtime Error: Modulo by zero\n");
        executionFinished = 1;
        return 0;
    }
    return ((unsigned) x) % ((unsigned) y); 
}


arithmetic_func_t arithmeticFuncs[] = {
    add_impl,
    sub_impl,
    mul_impl,
    div_impl,
    mod_impl
};

void execute_arithmetic (instruction* instr) {
    avm_memcell* lv  = avm_translate_operand(&instr->result, (avm_memcell*) 0);
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &bx);
    
    assert(lv && rv1 && rv2);

    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "Runtime Error: not a number in arithmetic\n");
        executionFinished = 1;
    } else {
        
        arithmetic_func_t op = arithmeticFuncs[instr->opcode - add_v];
        
        avm_memcellclear(lv); 
        lv->type = number_m;
        lv->data.numVal = (*op)(rv1->data.numVal, rv2->data.numVal);
    }
}




char* typeStrings[]={
    "number",
    "string",
    "bool",
    "table",
    "userfunc",
    "libfunc",
    "nil",
    "undef"
};



void execute_jeq (instruction* instr) {
    
    assert(instr->result.type == label_a);
   
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &bx);
    
    assert(rv1 && rv2);
    unsigned char result = 0;

    if (rv1->type == undef_m || rv2->type == undef_m)
        avm_error("'undef' involved in equality!");
    else
    if (rv1->type == nil_m || rv2->type == nil_m)
        result = rv1->type == nil_m && rv2->type == nil_m;
    else
    if (rv1->type == bool_m || rv2->type == bool_m)
        result = (avm_tobool(rv1) == avm_tobool(rv2));
    else
    if (rv1->type != rv2->type)
        avm_error(
            "%s == %s is illegal!",
            typeStrings[rv1->type],
            typeStrings[rv2->type]
        );
    else {
        switch (rv1->type) {
            case number_m:
                 result = rv1->data.numVal == rv2->data.numVal;
                break;
            case string_m:
                result = strcmp(rv1->data.strVal, rv2->data.strVal) == 0;
                break;
            case bool_m:
                result = rv1->data.boolVal == rv2->data.boolVal;
                break;
            case userfunc_m:
                 result = rv1->data.funcVal == rv2->data.funcVal;
                break;
            case libfunc_m:
                result = strcmp(rv1->data.libfuncVal, rv2->data.libfuncVal) == 0;
                break;
            case table_m:
            
                  result = (rv1->data.tableVal == rv2->data.tableVal);
                break;
            default:
                 assert(0);
        }
    }

    if(!executionFinished && result)
        pc = instr->result.val;
}

void execute_jne (instruction *instr){
    assert(instr->result.type == label_a);
    
    ax.type = undef_m;
    bx.type = undef_m;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &bx);
    if(!rv1 || !rv2){
     
        return;
    }
    unsigned char result = 0;
    if (rv1->type == undef_m || rv2->type == undef_m){
        avm_error("'undef' involved in inequality!");
    }else if(rv1->type == nil_m || rv2->type == nil_m){
        result = !(rv1->type == nil_m && rv2->type == nil_m);

    }else if(rv1->type == bool_m || rv2->type == bool_m){
        result = (avm_tobool(rv1) != avm_tobool(rv2));
    }else if (rv1->type != rv2->type){
       result = 1;
    }else{
        switch (rv1->type){
            case string_m:
            result = strcmp(rv1->data.strVal, rv2->data.strVal) != 0;
            break;
            case number_m:
            result = rv1->data.numVal != rv2->data.numVal;
            break;
            case bool_m:
            result = rv1->data.boolVal != rv2->data.boolVal;
            break;
            case userfunc_m:
            result = rv1->data.funcVal != rv2->data.funcVal;
            break;
            case libfunc_m:
            result = strcmp(rv1->data.libfuncVal, rv2->data.libfuncVal) != 0;
            break;
            case table_m:
            
           result = (rv1->data.tableVal != rv2->data.tableVal);
            break;
            case nil_m:
            result = 0;
            break;
            case undef_m:
            avm_error("'undef' involved in inequality!");
            break;
        }
    }
    if(!executionFinished && result)
        pc = instr->result.val;
}


  
void rv_to_lv(avm_memcell* lv, avm_memcell* rv) {
    assert(lv && rv);
    if (lv == rv) return;

    if (rv->type == undef_m) {
        fprintf(stderr, "Runtime warning: 'undef' assigned to variable\n");
    }
    
    avm_memcellclear(lv);
    lv->type = rv->type;
    switch (rv->type) {
        case number_m: lv->data.numVal = rv->data.numVal; 
        break;
        case string_m: lv->data.strVal = strdup(rv->data.strVal);
         break;
        case bool_m:   lv->data.boolVal = rv->data.boolVal; 
        break;
        case userfunc_m: lv->data.funcVal = rv->data.funcVal;
         break;
        case libfunc_m: lv->data.libfuncVal = rv->data.libfuncVal;
         break;
        case table_m: 
            lv->data.tableVal = rv->data.tableVal;
            avm_table_incref(lv->data.tableVal);
            break;
        case nil_m:
        case undef_m:
            break;
        default:
            assert(0);
    }
   
}


void execute_assign(instruction* instr) {
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv = avm_translate_operand(&instr->arg1, &ax);

    assert(lv && rv);
    rv_to_lv(lv, rv);
}

void execute_uminus(instruction* instr) {
    (void) instr;
    fprintf(stderr, "Unsupported uminus\n");
    executionFinished = 1;
}

void execute_logical(instruction* instr) {
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &ax);
    assert(lv && rv1);
    unsigned char boolean = avm_tobool(rv1);
    if(executionFinished) return;

    avm_memcellclear(lv);
    lv->type = bool_m;

    switch (instr->opcode){
        case and_v:{
            avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &bx);
            assert(rv2);
            unsigned char boolean2 = avm_tobool(rv2);
            if(executionFinished) return;
            lv->data.boolVal = boolean && boolean2;
            break;
        }
        case or_v:{
            avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &bx);
            assert(rv2);
            unsigned char boolean2 = avm_tobool(rv2);
            if(executionFinished) return;
            lv->data.boolVal = boolean || boolean2;
            break;
        }
        case not_v:
            lv->data.boolVal = !boolean;
            break;  
        default:
            assert(0);
    }
}

/*Relational Operators*/

   
typedef unsigned char (*cmp_func_t)(double x, double y);

unsigned char jle_impl(double x, double y) { return x <= y; }
unsigned char jge_impl(double x, double y) { return x >= y; }
unsigned char jl_impl (double x, double y) { return x < y; }
unsigned char jg_impl (double x, double y) { return x > y; }

//Dispatcher table for comparison operations

cmp_func_t comparisonFuncs[] = {
    jle_impl,
    jge_impl,
    jl_impl,
    jg_impl
};

void execute_cmp(instruction* instr) {
    assert(instr->result.type == label_a); // all the comparison instructions should jump to a label
    
    // Katharizoume ta registers
    ax.type = undef_m;
    bx.type = undef_m;

    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &ax);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &bx);

    assert(rv1 && rv2);

    // Elegxoume oti kai ta dyo operands einai arithmoi 
    if (rv1->type != number_m || rv2->type != number_m) {
        fprintf(stderr, "Runtime Error: Comparison of non-numbers\n");
        executionFinished = 1;
        return;
    }

    // Epilogi tis swstis synartisis analoga me to opcode
    // afairoume me to proto opcode (jle_v) gia na exoume 0-based index
    cmp_func_t cmp = comparisonFuncs[instr->opcode - jle_v];
    
    unsigned char res = (*cmp)(rv1->data.numVal, rv2->data.numVal);

    if (res && !executionFinished) {
        pc = instr->result.val;
    }

    
}

void execute_jump(instruction* instr) {
    assert(instr->result.type == label_a);
    pc = instr->result.val;
}


void avm_dec_top(void) {
    if (top == 0) {
        fprintf(stderr, "stack overflow\n");
       
    } else {
        --top;
    }
}



unsigned avm_get_envvalue(unsigned i) {
    assert(stack[i].type == number_m);
    return (unsigned) stack[i].data.numVal;
}

void avm_push_envvalue(unsigned val) {
    stack[top].type = number_m;
    stack[top].data.numVal = val;
   avm_dec_top();
}

void avm_callsaveenvironment(void) {
 avm_push_envvalue(totalActuals);
 avm_push_envvalue(pc + 1);
 avm_push_envvalue(top + totalActuals + 2);
 avm_push_envvalue(topsp);
}


void execute_call(instruction* instr) {
   avm_memcell* func = avm_translate_operand(&instr->result, &ax);
    assert(func);
    avm_callsaveenvironment();
    switch (func->type) {
        case userfunc_m: {
           
            pc = userFuncs[func->data.funcVal].address;
            assert(pc < AVM_ENDING_PC);
            assert(code[pc].opcode == funcenter_v);
            break;
        }
        case string_m: {
            avm_calllibfunc(func->data.strVal);
            break;  
         
        }
        case libfunc_m: {
            avm_calllibfunc(func->data.libfuncVal);
            break;
        }
        default:
            fprintf(stderr, "Runtime Error: call of non-function\n");
            break;
    }
}

unsigned avm_totalactuals(void) {
    return avm_get_envvalue(topsp + AVM_NUMACTUALS_OFFSET);
}

avm_memcell* avm_getactual(unsigned i) {
    assert(i < avm_totalactuals());
    return &stack[topsp + AVM_STACKENV_SIZE + 1 + i];
}

char* avm_tostring(avm_memcell* m){
    char bf[256];
    switch (m->type){
        case number_m:
        snprintf(bf, sizeof(bf), "%.3f", m->data.numVal);
        return strdup(bf);
        case string_m: return strdup(m->data.strVal ? m->data.strVal : "");
        case bool_m: return strdup(m->data.boolVal ? "true" : "false");
        case nil_m: return strdup("nil");
        case undef_m:  return strdup("undef");
        case userfunc_m:
         snprintf(bf, sizeof(bf), "<userfunc %u>", m->data.funcVal);
        return strdup(bf);
        case libfunc_m:
        snprintf(bf, sizeof(bf), "<libfunc %s>", m->data.libfuncVal);
        return strdup(bf);
        case table_m:
        return strdup("<table>");
        default:
        assert(0);
        return strdup("unknown");
    }
}
void execute_pusharg(instruction* instr) {
    avm_memcell* arg = avm_translate_operand(&instr->arg1, &ax);
    assert(arg);
    rv_to_lv(&stack[top], arg);
    ++totalActuals;
    avm_dec_top();
}

userfunc* avm_getfuncinfo(unsigned addr){
    for (unsigned i = 0; i < totalUserFuncs; ++i) {
     if (userFuncs[i].address == addr) {
            return &userFuncs[i];
        }
    }
    return NULL;
}

void execute_funcenter(instruction* instr) {
   avm_memcell* func = avm_translate_operand(&instr->result, &ax);
    assert (func);
    assert(func->type == userfunc_m);
    
    totalActuals = 0;
    userfunc* func_info = avm_getfuncinfo(pc);
    assert(func_info);
    topsp = top;
    top = top - func_info->localSize;
}

void execute_funcexit(instruction* unused) {
    unsigned oldTop = top;

    top = avm_get_envvalue(topsp + AVM_SAVEDTOP_OFFSET);
    pc = avm_get_envvalue(topsp + AVM_SAVEDPC_OFFSET);
    topsp = avm_get_envvalue(topsp + AVM_SAVEDTOPSP_OFFSET);

   while (1) {
    oldTop++;
    if (oldTop > top) break;
    avm_memcellclear(&stack[oldTop]);
    }
}


/*TABLE FUNCTIONS*/



avm_table* avm_tablenew(void){
    avm_table* t = (avm_table*)malloc(sizeof(avm_table));
    assert(t);
    t->referenceCounter = 0;
    t->total = 0;
    //Initialize buckets in both arays to NULL
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        t->num_keys_array[i] = NULL;
        t->string_keys_array[i] = NULL;
    }
    return t;
}
  

void avm_table_incref(avm_table* t) {
    assert(t);
    ++t->referenceCounter;
}

void avm_tablesetelem(struct avm_table* table, avm_memcell* i, avm_memcell* value){
    assert(table && i && value);
    unsigned bucketPos = 0;
    avm_bucket** head = NULL;
    // Determine the appropriate bucket array based on the key type
    if(i->type == number_m){
        bucketPos = avm_HashNum(i->data.numVal);
        head = &table->num_keys_array[bucketPos];
    }else if(i->type == string_m){
        bucketPos = avm_HashString(i->data.strVal); 
        head = &table->string_keys_array[bucketPos];
    }else{
        avm_error("Unsupported key type for table");
        return;
    }

    // Search for the key in the bucket (if it exists) and update the value 
    // or delete the bucket if value is nil
    avm_bucket* current = *head;
    avm_bucket* prev = NULL;
    while(current){
        if ((i->type == number_m && current->key.data.numVal == i->data.numVal) ||
            (i->type == string_m && strcmp(current->key.data.strVal, i->data.strVal) == 0)) {
            if(value->type == nil_m){
                // Remove bucket from the list
                if(prev){
                    prev->next = current->next;
                }else{
                    *head = current->next;
                }
                avm_memcellclear(&current->key);
                avm_memcellclear(&current->value);
                free(current);
                --table->total;
        
          } else {
                // Key exists and value is valid, perform update
                rv_to_lv(&current->value, value);
            }
            return;
        }
        prev = current;
        current = current->next;
    }

    // Key not found, create new bucket if value is not nil 
    // in the front of the list
    if (value->type != nil_m) {
        avm_bucket* newNode = (avm_bucket*)malloc(sizeof(avm_bucket));
        newNode->key.type = undef_m;
        newNode->value.type = undef_m;
        rv_to_lv(&newNode->key, i);
        rv_to_lv(&newNode->value, value);
        newNode->next = *head;
        *head = newNode;
        ++table->total;
    }
}
        


void execute_newtable (instruction* instr) {
    avm_memcell* lv = avm_translate_operand(&instr->result, (avm_memcell*) 0);
    assert(lv);
    avm_memcellclear(lv);

    lv->type = table_m; // Setare ton tipo tou memcell se table
    lv->data.tableVal = avm_tablenew(); 
    avm_table_incref(lv->data.tableVal);
}

void execute_tablegetelem (instruction* instr) {
    avm_memcell* lv = avm_translate_operand(&instr->result, (avm_memcell*) 0);
    avm_memcell* t  = avm_translate_operand(&instr->arg1, (avm_memcell*) 0);
    
    ax.type = undef_m;
    avm_memcell* i  = avm_translate_operand(&instr->arg2, &ax);

    assert(lv && t && i);

    avm_memcellclear(lv);
    lv->type = nil_m; 

    if (t->type != table_m) {
        avm_error("illegal use of type %s as table!", typeStrings[t->type]);
    } 
    else {
        avm_memcell* content = avm_tablegetelem(t->data.tableVal, i);
        
        if (content) {
            rv_to_lv(lv, content);
        } 
        else {
            char* ts = avm_tostring(t);
            char* is = avm_tostring(i);
            fprintf(stderr, "Runtime Warning: %s[%s] not found!\n", ts, is);
            free(ts); 
            free(is);
        }
    }
}

void execute_tablesetelem(instruction* instr) {
    avm_memcell* t = avm_translate_operand(&instr->arg1, (avm_memcell*) 0);
    
    ax.type = undef_m; 
    bx.type = undef_m;
    
    avm_memcell* i = avm_translate_operand(&instr->arg2, &ax);
    avm_memcell* c = avm_translate_operand(&instr->result, &bx);

    assert (t&&i && c);

    if (t->type != table_m) {
        avm_error("illegal use of type %s as table!", typeStrings[t->type]);
    } else {
        avm_tablesetelem(t->data.tableVal, i, c);
    }
}

// Hash function gia string
unsigned avm_HashString(const char* str) {
   unsigned hash = hash_s;
    while (*str) {
        hash = (hash * 33) + *str;
        str++;
    }
    return hash % AVM_TABLE_HASHSIZE;
}

// Hash function gia number
unsigned avm_HashNum(double num) {
    unsigned n = (unsigned)num;
    return (n + hash_s) % AVM_TABLE_HASHSIZE;
}

avm_memcell* avm_tablegetelem(avm_table* table, avm_memcell* i) {
    assert(table && i);

    unsigned bucketPos = 0;
    avm_bucket* bucket = NULL;

    // Check if the key is a number and search inside the numeric keys array
    if (i->type == number_m) {
        bucketPos = avm_HashNum(i->data.numVal);
        bucket = table->num_keys_array[bucketPos];
        
        while (bucket) {
            if (bucket->key.data.numVal == i->data.numVal) {
                return &bucket->value; //Bucket Found
            }
            bucket = bucket->next;
        }
    } 
    else if (i->type == string_m) {
        // Compute hash for string key and search in string keys bucket array
        bucketPos = avm_HashString(i->data.strVal);
        bucket = table->string_keys_array[bucketPos];

        while (bucket) {
            if (strcmp(bucket->key.data.strVal, i->data.strVal) == 0) {
                return &bucket->value; 
            }
            bucket = bucket->next;
        }
    }
    
    return NULL;
}

void execute_nop(instruction* instr) {
    (void) instr;
}

void libfunc_print(void) {
    unsigned n = avm_totalactuals();
    avm_memcellclear(&retval);
    retval.type = nil_m;

    for (unsigned i = 0; i < n; ++i) {
        char* s = avm_tostring(avm_getactual(i));
        // printf("%s", s);
        puts(s);
        free(s);
    }

    // printf("\n");
}

void libfunc_typeof(void) {
    unsigned type = avm_totalactuals();
    avm_memcellclear(&retval);

    if (type != 1) {
        avm_error(" 'typeof' expects exactly 1 argument\n");
        
        return;
    }

    retval.type = string_m;
    switch (avm_getactual(0)->type) {
        case number_m: retval.data.strVal = strdup("number"); break;
        case string_m: retval.data.strVal = strdup("string"); break;
        case bool_m:   retval.data.strVal = strdup("bool"); break;
        case table_m:  retval.data.strVal = strdup("table"); break;
        case userfunc_m: retval.data.strVal = strdup("userfunc"); break;
        case libfunc_m: retval.data.strVal = strdup("libfunc"); break;
        case nil_m:    retval.data.strVal = strdup("nil"); break;
        case undef_m:  retval.data.strVal = strdup("undef"); break;
        default:       retval.data.strVal = strdup("undef"); break;
    }
}

void libfunc_totalarguments(void) {
    avm_memcellclear(&retval);
    unsigned activationrec = avm_get_envvalue(topsp + AVM_SAVEDTOPSP_OFFSET);
    if (activationrec == programtop) {
        retval.type = nil_m;
        return;
       
    }
    retval.type = number_m;
    retval.data.numVal = avm_get_envvalue(activationrec + AVM_NUMACTUALS_OFFSET);
}

void libfunc_argument(void) {
  
    avm_memcellclear(&retval);

    if (avm_totalactuals() != 1) {
        avm_error("'argument' expects exactly 1 argument\n");
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if (arg->type != number_m ) {
            avm_error("'argument' expects a number as argument\n");
        return;
    }

    unsigned indx = (unsigned) arg->data.numVal;
    unsigned activationrec = avm_get_envvalue(topsp + AVM_SAVEDTOPSP_OFFSET);
    
    if (activationrec == programtop) {
        retval.type = nil_m;
        return;
    }
    unsigned actuals = avm_get_envvalue(activationrec + AVM_NUMACTUALS_OFFSET);
    if (indx >= actuals) {
        retval.type = nil_m;
        return;
    }
    
  avm_memcell* actual = &stack[activationrec + AVM_STACKENV_SIZE + 1 + indx];
    rv_to_lv(&retval, actual);
}


void libfunc_strtonum(void) {
    unsigned var = avm_totalactuals();
    avm_memcellclear(&retval);

    if (var != 1) {
        avm_error("'strtonum' expects exactly 1 argument\n");
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if (arg->type != string_m) {
       
        retval.type = nil_m; 
        return;
    }

    char* nullterm;
    double num = strtod(arg->data.strVal, &nullterm);
    
    if (*nullterm != '\0'||nullterm == arg->data.strVal) {
       
        retval.type = nil_m;
        return;
    }

    retval.type = number_m;
    retval.data.numVal = num;
}


void libfunc_sqrt(void) {
    unsigned var= avm_totalactuals();
    avm_memcellclear(&retval);

    if (var != 1) {
        avm_error("'sqrt' expects exactly 1 argument\n");
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if (arg->type != number_m || arg->data.numVal < 0) {
        retval.type = nil_m;
        return;
    }

    retval.type = number_m;
    retval.data.numVal = sqrt(arg->data.numVal);
}

void libfunc_cos(void) {
    unsigned var= avm_totalactuals();
    avm_memcellclear(&retval);

    if (var != 1) {
        avm_error("'cos' expects exactly 1 argument\n");
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if (arg->type != number_m) {
        retval.type = nil_m;
        return;
    }

    retval.type = number_m;
    retval.data.numVal = cos(arg->data.numVal);
}

void libfunc_sin(void) {
    unsigned var= avm_totalactuals();
  
    avm_memcellclear(&retval);

    if (var != 1) {
        avm_error("'sin' expects exactly 1 argument\n");
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if (arg->type != number_m) {
        retval.type = nil_m;
        return;
    }

    retval.type = number_m;
    retval.data.numVal = sin(arg->data.numVal);
}

void libfunc_input(void){
char buffer[1024];
char* endpointer=NULL;
double num;
avm_memcellclear(&retval);
if (avm_totalactuals() != 0) {
    avm_error("'input' expects no arguments\n");
    return;
}
if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
    retval.type = nil_m;
    return;
}

buffer[strcspn(buffer, "\n")] = '\0';

if (strcmp(buffer,"true")==0){
    retval.type = bool_m;
    retval.data.boolVal = 1;
    return;
}else if (strcmp(buffer,"false")==0){
    retval.type = bool_m;
    retval.data.boolVal = 0;
    return;
}else if(strcmp(buffer,"nil")==0){
    retval.type = nil_m;
    return;
}else{
    num = strtod(buffer, &endpointer);
    if (endpointer != buffer && *endpointer == '\0') {
        retval.type = number_m;
        retval.data.numVal = num;
        return;
    }else{
        retval.type = string_m;
        retval.data.strVal = strdup(buffer);
        return;
    }
}

}

// Returns the total number of members in a table
void libfunc_objecttotalmembers(void) {
    unsigned var = avm_totalactuals();
    avm_memcellclear(&retval);

    //safeguard gia to arithmo twn arguments
    if(var!=1){
        avm_error("libfunc 'objecttotalmembers' expects exactly 1 argument\n");
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if(arg->type != table_m){
        avm_error("libfunc 'objecttotalmembers' expects a table as argument\n");
        return;
    }   
    retval.type = number_m;
    retval.data.numVal = arg->data.tableVal->total;
}

// Copies all members from one table to another, creating a new table in the process
void libfunc_objectcopy(void) {
 avm_memcellclear(&retval);
 if (avm_totalactuals() != 1) {
        avm_error("libfunc 'objectcopy' expects exactly 1 argument\n");
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if (arg->type != table_m) {
        avm_error("libfunc 'objectcopy' expects a table as argument\n");
        return;
    }
    avm_table*old = arg->data.tableVal;
    avm_table* new = avm_tablenew();
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        avm_bucket* bucket = old->num_keys_array[i];
        while (bucket) {
            avm_tablesetelem(new, &bucket->key, &bucket->value);
            bucket = bucket->next;
        }
        bucket = old->string_keys_array[i];
        while (bucket) {
            avm_tablesetelem(new, &bucket->key, &bucket->value);
            bucket = bucket->next;
        }
        
    }
    retval.type = table_m;
    retval.data.tableVal = new;
    avm_table_incref(retval.data.tableVal);
   
}

void libfunc_objectmemberkeys(void) {
  avm_memcellclear(&retval);
    if (avm_totalactuals() != 1) {
        avm_error("libfunc 'objectmemberkeys' expects exactly 1 argument\n");
        return;
    }
    avm_memcell* arg = avm_getactual(0);
    if (arg->type != table_m) {
        avm_error("libfunc 'objectmemberkeys' expects a table as argument\n");
        return;
    }
      avm_table* old = arg->data.tableVal;
    avm_table* new = avm_tablenew();

    unsigned index = 0;
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        avm_bucket* bucket = old->num_keys_array[i];

        while (bucket) {
            avm_memcell keyIndx;
            keyIndx.type = number_m;
            keyIndx.data.numVal = index++;

            avm_tablesetelem(new, &keyIndx, &bucket->key);

            bucket = bucket->next;
        }

        bucket = old->string_keys_array[i];

        while (bucket) {
            avm_memcell keyIndx;
            keyIndx.type = number_m;
            keyIndx.data.numVal = index++;

            avm_tablesetelem(new, &keyIndx, &bucket->key);

            bucket = bucket->next;
        }
    }

    retval.type = table_m;
    retval.data.tableVal = new;
    avm_table_incref(retval.data.tableVal);
}

typedef void (*library_func_t)(void);

library_func_t avm_getlibraryfunc(char* id) {
    if (strcmp(id, "print") == 0) {
        return libfunc_print;
    }
     if(strcmp(id, "typeof") == 0) {
        return libfunc_typeof;
    }
    if (strcmp(id, "totalarguments") == 0) {
        return libfunc_totalarguments;
    }
    if (strcmp(id, "argument") == 0) {
        return libfunc_argument;
    }
    if (strcmp(id, "strtonum") == 0) {
       return libfunc_strtonum;
    }
    if (strcmp(id, "sqrt") == 0) {
        return libfunc_sqrt;
    }
    if (strcmp(id, "cos") == 0) {
        return libfunc_cos;
    }
    if (strcmp(id, "sin") == 0) {
        return libfunc_sin;
    }
    if (strcmp(id, "input") == 0) {
        return libfunc_input;
    }
    if (strcmp(id, "objecttotalmembers") == 0) {
        return libfunc_objecttotalmembers; 
    }
     if (strcmp(id, "objectmemberkeys") == 0) {
        return libfunc_objectmemberkeys; 
    }
     if (strcmp(id, "objectcopy") == 0) {
         return libfunc_objectcopy; 
     }

    return NULL;
}

void avm_calllibfunc(char* id) {
    library_func_t f = avm_getlibraryfunc(id);

    if (!f) {
        avm_error("unsupported lib func '%s' called!", id);
        executionFinished = 1;
    }
    else {
       
        topsp = top;
        totalActuals = 0;

        (*f)();

        if (!executionFinished) {
            execute_funcexit((instruction*) 0);
        }
    }
}
void execute_cycle(void) {
    if (executionFinished)
        return;
    else
    if (pc == AVM_ENDING_PC) {
        executionFinished = 1;
        return;
    }
    else {
        assert(pc < AVM_ENDING_PC);

        instruction* instr = code + pc;

        assert(
            instr->opcode >= 0 &&
            instr->opcode <= AVM_MAX_INSTRUCTIONS
        );

        if (instr->srcLine)
            currLine = instr->srcLine;

        unsigned oldPC = pc;

        (*executeFuncs[instr->opcode])(instr);

        if (pc == oldPC)
            ++pc;
    }
}

int main(int argc, char** argv) {

    srand(time(NULL));
    hash_s = rand() + 5381;

    if (argc < 2) {
        printf("Usage: %s program.abc\n", argv[0]);
        return 1;
    }
    init_avmstack();
    retval.type = undef_m;
    ax.type = undef_m;
    bx.type = undef_m;
    cx.type = undef_m;
    read_binaryfile(argv[1]);
    code = instructions;
    codeSize = currInstr;
    top = AVM_STACKSIZE - 1 - totalGlobals;
    topsp = top;
    programtop = topsp; 
    print_loaded_instructions();

    while (!executionFinished) {
        execute_cycle();
    }
    

    return 0;
}




