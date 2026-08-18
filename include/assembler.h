/*
 * CyanxOS - Built-in Assembler
 * Simple x86 assembler for inline assembly compilation
 */

#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <cyanxos.h>

/* Instruction types */
typedef enum {
    INSTR_MOV,
    INSTR_ADD,
    INSTR_SUB,
    INSTR_AND,
    INSTR_OR,
    INSTR_XOR,
    INSTR_JMP,
    INSTR_JE,
    INSTR_JNE,
    INSTR_JZ,
    INSTR_JNZ,
    INSTR_CALL,
    INSTR_RET,
    INSTR_PUSH,
    INSTR_POP,
    INSTR_CMP,
    INSTR_INC,
    INSTR_DEC,
    INSTR_NOP,
    INSTR_HLT,
    INSTR_CLI,
    INSTR_STI,
    INSTR_INT,
    INSTR_LEA,
    INSTR_IMUL,
    INSTR_DIV,
    INSTR_MOD,
    INSTR_SHL,
    INSTR_SHR,
    INSTR_SAL,
    INSTR_SAR,
    INSTR_TEST,
    INSTR_UNKNOWN
} instr_type_t;

/* Operand types */
typedef enum {
    OPERAND_REGISTER,
    OPERAND_MEMORY,
    OPERAND_IMMEDIATE,
    OPERAND_LABEL
} operand_type_t;

/* Register IDs */
typedef enum {
    REG_EAX, REG_EBX, REG_ECX, REG_EDX,
    REG_ESI, REG_EDI, REG_EBP, REG_ESP,
    REG_AX, REG_BX, REG_CX, REG_DX,
    REG_SI, REG_DI, REG_BP, REG_SP,
    REG_AL, REG_AH, REG_BL, REG_BH,
    REG_CL, REG_CH, REG_DL, REG_DH
} register_t;

/* Operand */
typedef struct {
    operand_type_t type;
    union {
        register_t reg;
        u32 immediate;
        char *label;
        struct {
            register_t base;
            i32 offset;
        } memory;
    } value;
} operand_t;

/* Instruction */
typedef struct {
    instr_type_t type;
    operand_t operand1;
    operand_t operand2;
    u32 address;
} instruction_t;

/* Assembler context */
typedef struct {
    instruction_t *instructions;
    u32 instruction_count;
    u32 instruction_capacity;
    
    u8 *output;
    u32 output_size;
    u32 current_offset;
    
    char error_message[256];
    bool error;
} assembler_t;

/* Create assembler */
assembler_t *asm_create(void);

/* Destroy assembler */
void asm_destroy(assembler_t *asm);

/* Parse assembly code */
int asm_parse(assembler_t *asm, const char *code);

/* Compile assembly to machine code */
int asm_compile(assembler_t *asm);

/* Get output */
const u8 *asm_get_output(assembler_t *asm, u32 *size);

/* Get error message */
const char *asm_get_error(assembler_t *asm);

#endif /* ASSEMBLER_H */