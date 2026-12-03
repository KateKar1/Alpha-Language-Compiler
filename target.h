#ifndef TARGET_H
#define TARGET_H

#include "quad.h"

typedef enum vmopcode {
    assign_v,       add_v,          sub_v,
    mul_v,          div_v,          mod_v,
    uminus_v,       and_v,          or_v,
    not_v,          jeq_v,          jne_v,
    jle_v,          jge_v,          jl_v,
    jg_v,           call_v,         pusharg_v,
    funcenter_v,    funcexit_v,     newtable_v,
    tablegetelem_v, tablesetelem_v, nop_v,
    jump_v
} vmopcode;

typedef enum vmarg_t {
    label_a         = 0,
    global_a        = 1,
    formal_a        = 2,
    local_a         = 3,
    number_a        = 4,
    string_a        = 5,
    bool_a          = 6,
    nil_a           = 7,
    userfunc_a      = 8,
    libfunc_a       = 9,
    retval_a        = 10,
    undefined_a      = 11
} vmarg_t;


typedef struct vmarg {
    vmarg_t type;
    unsigned int val;
} vmarg;

typedef struct instruction {
    vmopcode opcode;
    vmarg result;
    vmarg arg1;
    vmarg arg2;
    unsigned int srcLine;
} instruction;


typedef struct userfunc {
    unsigned int address;
    unsigned int localSize;
    char* id;
}userfunc;


extern instruction* instructions;
extern unsigned currInstr;
extern unsigned totalInstr;

extern double* numConsts;
extern unsigned totalNumConsts;
extern char** stringConsts;
extern unsigned totalStringConsts;
extern char** namedLibfuncs;
extern unsigned totalNamedLibfuncs;
extern userfunc* userFuncs;
extern unsigned totalUserFuncs;
extern unsigned totalGlobals;

void emitInstr(instruction instr);
unsigned nextInstructionLabel(void);

void make_operand(struct expr* e, vmarg* arg);
void make_retval_operand(vmarg* arg);

unsigned addNumConst(double num);
unsigned addStringConst(const char* str);
unsigned addLibfunc(const char* str);
unsigned addUserfunc(struct Nodes* sym);

void generate_target(void);
void print_instructions(void);

void create_boolop(vmarg* arg, unsigned val);
void create_numberop(vmarg* arg, double val);
void create_retval_operand(vmarg* arg);
void reset_op(vmarg* arg);
void generate_binaryfile(const char* filename);

#endif
