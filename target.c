
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "target.h"

#define EXPAND_INSTR_SIZE 1024
#define MAGICNUMBER 123456789u


instruction* instructions = NULL;
unsigned currInstr = 0;
unsigned totalInstr = 0;
unsigned totalGlobals = 0;

double* numConsts = NULL;
unsigned totalNumConsts = 0;

char** stringConsts = NULL;
unsigned totalStringConsts = 0;

char** namedLibfuncs = NULL;
unsigned totalNamedLibfuncs = 0;

userfunc* userFuncs = NULL;
unsigned totalUserFuncs = 0;

static void expandInstr(void){
    assert(currInstr == totalInstr);
    unsigned new_total = totalInstr + EXPAND_INSTR_SIZE;
    instruction* newInstr = malloc(new_total * sizeof(instruction));
    assert (newInstr);
    if(instructions){
        memcpy(newInstr, instructions, currInstr * sizeof(instruction));
        free(instructions);
    }
    instructions = newInstr;
    totalInstr = new_total;
}


void emitInstr(instruction instr){
    if(currInstr == totalInstr){
        expandInstr();
    }
    instructions[currInstr++] = instr;
}

unsigned nextInstructionLabel(void){
    return currInstr;
}

static void resetInstr(instruction* instr){
    instr->opcode = nop_v;
    reset_op(&instr->result);
    reset_op(&instr->arg1);
    reset_op(&instr->arg2);
    instr->srcLine = 0;
}


unsigned addNumConst(double num){
   for (unsigned i = 0; i < totalNumConsts; ++i){
        if(numConsts[i] == num){
            return i;
        }
    }
   numConsts = realloc(numConsts, (totalNumConsts + 1) * sizeof(double));
   assert (numConsts);
   numConsts[totalNumConsts] = num;
   return totalNumConsts++;

}

unsigned addStringConst(const char* str){
   assert (str);
    for (unsigned i = 0; i < totalStringConsts; ++i){
          if(strcmp(stringConsts[i], str) == 0){
                return i;
          }
     }

    stringConsts = realloc(stringConsts, (totalStringConsts + 1) * sizeof(char*));
    assert (stringConsts);
    stringConsts[totalStringConsts] = strdup(str);
    return totalStringConsts++;
}


unsigned addLibfunc( const char*str){
    assert (str);
    for (unsigned i = 0; i < totalNamedLibfuncs; ++i){
          if(strcmp(namedLibfuncs[i], str) == 0){
                return i;
          }
     }

    namedLibfuncs = realloc(namedLibfuncs, (totalNamedLibfuncs + 1) * sizeof(char*));
    assert (namedLibfuncs);
    namedLibfuncs[totalNamedLibfuncs] = strdup(str);
    return totalNamedLibfuncs++;
}

unsigned addUserfunc(struct Nodes* s){
    assert (s);
    assert (s->value.func);
   for (unsigned i = 0; i < totalUserFuncs; ++i) {
        if (strcmp(userFuncs[i].id, s->value.func->name) == 0 && 
            userFuncs[i].address == s->value.func->addr) {
            return i;
        }
    }
    userFuncs = realloc(userFuncs, (totalUserFuncs + 1) * sizeof(userfunc));
    assert (userFuncs);
    
    userFuncs[totalUserFuncs].id = strdup(s->value.func->name);
    userFuncs[totalUserFuncs].address = s->value.func->addr;
    userFuncs[totalUserFuncs].localSize = s->value.func->total_locals;
    return totalUserFuncs++;
}



void make_operand(struct expr* e, vmarg* arg ){
    assert (arg);

    if (!e){
        return;
    }
    
switch (e->type){
    case var_e:
    case tableitem_e:
    case arithexpr_e:
    case boolexpr_e:
    case assignexpr_e:
    case newtable_e: {
     assert(e->sym);
     assert(e->sym->value.var);
    switch (e->sym->value.var->space){
        case programvar: arg->type = global_a; break;
        case functionlocal: arg->type = local_a; break;
        case formalarg: arg->type = formal_a; break;
        default: assert(0);
    }
    arg->val = e->sym->value.var->offset;
    break;
    }
    case constnum_e: {
        arg->type = number_a;
        arg->val = addNumConst(e->numConst);
        break;
    }
    case conststring_e: {
        arg->type = string_a;
        arg->val = addStringConst(e->strConst);
        break;
    }
    case constbool_e: {
        arg->type = bool_a;
        arg->val = e->boolConst ? 1 : 0;
        break;
    }
    case nil_e: {
        arg->type = nil_a;
        arg->val = 0;
        break;
    }
    case programfunc_e: {
        arg->type = userfunc_a;
        arg->val = addUserfunc(e->sym);
        break;
    }
    case libraryfunc_e: {
        arg->type = libfunc_a;
        arg->val = addLibfunc(e->sym->value.func->name);
        break;
    }
    default: assert(0);
}
}

void create_retval_operand(vmarg* arg){
    assert (arg);
    arg->type = retval_a;
    arg->val = 0;
}

typedef struct incompl_jump{
    unsigned instrNo;
    unsigned iaddress;
    struct incompl_jump* next;
} incompl_jump;

static incompl_jump* incompleteJumps = NULL;
static unsigned current_pr_quad = 0;

static void add_incomplete_jump(unsigned instrNo, unsigned iaddress){
    incompl_jump* ijump = malloc(sizeof(incompl_jump));
    assert (ijump);
    ijump->instrNo = instrNo;
    ijump->iaddress = iaddress;
    ijump->next = incompleteJumps;
    incompleteJumps = ijump;
}

static void generate (vmopcode op, struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = op;
    t.srcLine = q->line;
    make_operand(q->arg1, &t.arg1);
    make_operand(q->arg2, &t.arg2);
    make_operand(q->result, &t.result);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
}

static void generate_relational(vmopcode op, struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = op;
    t.srcLine = q->line;
    make_operand(q->arg1, &t.arg1);
    make_operand(q->arg2, &t.arg2);
    
    t.result.type = label_a;
    
    q->taddress = nextInstructionLabel();
   if (q->label == 0){
    t.result.val = 0; 
   }else if (q->label -1 < current_pr_quad){
    t.result.val = quads_table[q->label-1].taddress;
    }else{
        add_incomplete_jump(nextInstructionLabel(), q->label);
    }
    emitInstr(t);
}


void create_boolop(vmarg* arg, unsigned val) {
    arg->type = bool_a;
    arg->val = val; 
}

void create_numberop(vmarg* arg, double val) {
    arg->type = number_a;
    arg->val = addNumConst(val);
}



void reset_op(vmarg* arg) {
    arg->type = undefined_a;
    arg->val = 0;
}

void generate_ASSIGN(struct quad* q){
    generate(assign_v, q);
    
}

void generate_ADD(struct quad* q){
    generate(add_v, q);
}

void generate_SUB(struct quad* q){
    generate(sub_v, q);
}

void generate_MUL(struct quad* q){
   generate(mul_v, q);
}

void generate_DIVIS(struct quad* q){
    generate(div_v, q);
}

void generate_MOD(struct quad* q){
    generate(mod_v, q);
}

void generate_UMINUS(struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = mul_v;
    t.srcLine = q->line;
    make_operand(q->arg1, &t.arg1);
    create_numberop(&t.arg2, -1);
    make_operand(q->result, &t.result);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
}

void generate_AND(struct quad* q) {
    instruction t;
    q->taddress = nextInstructionLabel();

    resetInstr(&t);
    t.opcode = jeq_v;
    t.srcLine = q->line;
    make_operand(q->arg1, &t.arg1);
    
    create_boolop(&t.arg2, 0);

    t.result.type = label_a;
    t.result.val = nextInstructionLabel() + 4;
    emitInstr(t);

    resetInstr(&t);
    t.opcode = jeq_v;
    t.srcLine = q->line;
    make_operand(q->arg2, &t.arg1);
    
    create_boolop(&t.arg2, 0);

    t.result.type = label_a;
    t.result.val = nextInstructionLabel() + 3;
    emitInstr(t);

    resetInstr(&t);
    t.opcode = assign_v;
    t.srcLine = q->line;
    
    create_boolop(&t.arg1, 1);
    make_operand(q->result, &t.result);
    emitInstr(t);

    resetInstr(&t);
    t.opcode = jump_v;
    t.srcLine = q->line;
    
    t.result.type = label_a;
    t.result.val = nextInstructionLabel() + 2;
    emitInstr(t);

    resetInstr(&t);
    t.opcode = assign_v;
    t.srcLine = q->line;

    create_boolop(&t.arg1, 0);
    make_operand(q->result, &t.result);
    emitInstr(t);
}

void generate_OR(struct quad* q) {
    instruction t;
    q->taddress = nextInstructionLabel();

    resetInstr(&t);
    t.opcode = jeq_v;
    t.srcLine = q->line;
    make_operand(q->arg1, &t.arg1);
    
   create_boolop(&t.arg2, 1);

    t.result.type = label_a;
    t.result.val = nextInstructionLabel() + 4;
    emitInstr(t);

    resetInstr(&t);
    t.opcode = jeq_v;
    t.srcLine = q->line;
    make_operand(q->arg2, &t.arg1);
    
   create_boolop(&t.arg2, 1);

    t.result.type = label_a;
    t.result.val = nextInstructionLabel() + 3;
    emitInstr(t);

    resetInstr(&t);
    t.opcode = assign_v;
    t.srcLine = q->line;
    
    create_boolop(&t.arg1, 0);
    
    make_operand(q->result, &t.result);
    emitInstr(t);

    resetInstr(&t);
    t.opcode = jump_v;
    t.srcLine = q->line;
    
    t.result.type = label_a;
    t.result.val = nextInstructionLabel() + 2;
    emitInstr(t);

    resetInstr(&t);
    t.opcode = assign_v;
    t.srcLine = q->line;

    create_boolop(&t.arg1, 1);

    make_operand(q->result, &t.result);
    emitInstr(t);
}

void generate_NOT(struct quad* q){
    generate(not_v, q);
}

void generate_IF_EQ(struct quad* q){
  generate_relational(jeq_v, q);
}

void generate_IF_NOTEQ(struct quad* q){
  generate_relational(jne_v, q);
}

void generate_IF_LESSEQ(struct quad* q){
generate_relational(jle_v, q);
}

void generate_IF_GREATEREQ(struct quad* q){
generate_relational(jge_v, q);
}

void generate_IF_LESS(struct quad* q){
    generate_relational(jl_v, q);

}

void generate_IF_GREATER(struct quad* q){
    generate_relational(jg_v, q);
}

void generate_JUMP(struct quad* q){
    generate_relational(jump_v, q);
}

void generate_CALL(struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = call_v;
    t.srcLine = q->line;
    make_operand(q->arg1, &t.result);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
}

void generate_PARAM(struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = pusharg_v;
    t.srcLine = q->line;
    make_operand(q->arg1, &t.arg1);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
    
}

void generate_RET(struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = assign_v;
    t.srcLine = q->line;
   if(q->result){
    make_operand(q->result, &t.arg1);
   }else{
    t.arg1.type = nil_a;
    t.arg1.val = 0;
   }
    create_retval_operand(&t.result);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
}

void generate_GETRETVAL(struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = assign_v;
    t.srcLine = q->line;
    create_retval_operand(&t.arg1);
    make_operand(q->result, &t.result);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
}

void generate_FUNCSTART(struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = funcenter_v;
    t.srcLine = q->line;
   if(q->result && q->result->sym && q->result->sym->value.func){
    q->result->sym->value.func->addr = nextInstructionLabel();
    addUserfunc(q->result->sym);
   }
   make_operand(q->result, &t.result);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
    
}

void generate_FUNCEND(struct quad* q){
    instruction t;
    resetInstr(&t);
    t.opcode = funcexit_v;
    t.srcLine = q->line;
    make_operand(q->result, &t.result);
    q->taddress = nextInstructionLabel();
    emitInstr(t);
}

void generate_TABLECREATE(struct quad* q){
  generate(newtable_v, q);
}

void generate_TABLEGETELEM(struct quad* q){
  generate(tablegetelem_v, q);
}

void generate_TABLESETELEM(struct quad* q){
  generate(tablesetelem_v, q);
}

static void patch_incompl_jumps(void){
    incompl_jump* ijump = incompleteJumps;
    while (ijump){
        if (ijump->iaddress ==currQuad + 1){
            instructions[ijump->instrNo].result.val = currInstr;
        }else{
            assert(ijump->iaddress > 0);
            assert(ijump->iaddress <= currQuad);

            instructions[ijump->instrNo].result.val = quads_table[ijump->iaddress - 1].taddress;
        }
        ijump = ijump->next;
    }
}

void generate_target(void){
    for (current_pr_quad = 0; current_pr_quad < currQuad; ++current_pr_quad){
        struct quad* q = &quads_table[current_pr_quad];
        switch (q->op){
            case assign: generate_ASSIGN(q); break;
            case add: generate_ADD(q); break;
            case sub: generate_SUB(q); break;
            case mul: generate_MUL(q); break;
            case divis: generate_DIVIS(q); break;
            case mod: generate_MOD(q); break;
            case uminus: generate_UMINUS(q); break;
            case and: generate_AND(q); break;
            case not: generate_NOT(q); break;
            case or: generate_OR(q); break;
            case if_eq: generate_IF_EQ(q); break;
            case if_noteq: generate_IF_NOTEQ(q); break;
            case if_lesseq: generate_IF_LESSEQ(q); break;
            case if_greatereq: generate_IF_GREATEREQ(q); break;
            case if_less: generate_IF_LESS(q); break;
            case if_greater: generate_IF_GREATER(q); break;
            case jump: generate_JUMP(q); break;
            case call: generate_CALL(q); break;
            case param: generate_PARAM(q); break;
            case ret: generate_RET(q); break;
            case getretval: generate_GETRETVAL(q); break;
            case funcstart: generate_FUNCSTART(q); break;
            case funcend: generate_FUNCEND(q); break;
            case tablecreate: generate_TABLECREATE(q); break;
            case tablegetelem: generate_TABLEGETELEM(q); break;
            case tablesetelem: generate_TABLESETELEM(q); break;

        }
    }
    patch_incompl_jumps();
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
        case not_v: return "not";
        case or_v: return "or";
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
        case number_a: return "number";
        case label_a: return "label";
        case global_a: return "global";
        case formal_a: return "formal";
        case local_a: return "local";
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


static unsigned calculate_globals(void) {
    unsigned mglob = 0;
    unsigned found = 0;

    for (unsigned i = 0; i < currInstr; ++i) {
        vmarg* args[3] = {
            &instructions[i].result,
            &instructions[i].arg1,
            &instructions[i].arg2
        };

        for (unsigned j = 0; j < 3; ++j) {
            if (args[j]->type == global_a) {
                if (!found || args[j]->val > mglob) {
                    mglob = args[j]->val;
                 found = 1;
                }
         }
        }
    }

    return found ? mglob + 1 : 0;
}
void print_instructions(void) {
    totalGlobals = calculate_globals();
    FILE* f = fopen("target.txt", "w");
    assert(f);
    fprintf(f, "Total Globals: %u\n", totalGlobals);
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


static void write_string(FILE* f, const char* str) {
    unsigned len = strlen(str);
    fwrite(&len, sizeof(unsigned), 1, f);
    fwrite(str, sizeof(char), len, f);
}

void generate_binaryfile(const char* filename){
    FILE* bin_fp = fopen(filename, "wb");
    
    if (!bin_fp) {
        perror("Could not open binary file for writing");
        return;
    }

    unsigned magic_num = MAGICNUMBER;
    fwrite(&magic_num, sizeof(unsigned), 1, bin_fp);
    totalGlobals = calculate_globals();
    fwrite(&totalGlobals, sizeof(unsigned), 1, bin_fp);
    fwrite(&totalNumConsts, sizeof(unsigned), 1, bin_fp);

    unsigned i = 0;
    while (i < totalNumConsts) {
        fwrite(&numConsts[i], sizeof(double), 1, bin_fp);
        i++;
    }
    fwrite(&totalStringConsts, sizeof(unsigned), 1, bin_fp);
    i=0;
    while (i < totalStringConsts) {
        write_string(bin_fp, stringConsts[i]);
        i++;
    }

    fwrite(&totalNamedLibfuncs, sizeof(unsigned), 1, bin_fp);
    i=0;
   while (i < totalNamedLibfuncs) {
        write_string(bin_fp, namedLibfuncs[i]);
        i++;
    }

    fwrite(&totalUserFuncs, sizeof(unsigned), 1, bin_fp);
    i=0;
    while (i < totalUserFuncs) {
        fwrite(&userFuncs[i].address, sizeof(unsigned), 1, bin_fp); 
        fwrite(&userFuncs[i].localSize, sizeof(unsigned), 1, bin_fp); 
        write_string(bin_fp, userFuncs[i].id); 
        i++;
    }

    fwrite(&currInstr, sizeof(unsigned), 1, bin_fp);
    i=0;
   while (i < currInstr) {
        instruction* instr = &instructions[i];
        fwrite(&instr->opcode, sizeof(vmopcode), 1, bin_fp);
        vmarg* args[] = {
            &instr->result,
            &instr->arg1,
            &instr->arg2
        };

        unsigned j=0;
        while (j < 3) {
            fwrite(&args[j]->type, sizeof(vmarg_t), 1, bin_fp);
            fwrite(&args[j]->val, sizeof(unsigned), 1, bin_fp);
            j++;
        }

        fwrite(&instr->srcLine, sizeof(unsigned), 1, bin_fp);
        i++;
    }
    fclose(bin_fp);
}