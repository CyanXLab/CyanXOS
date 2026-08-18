/*
 * CyanxOS - Built-in Assembler Implementation
 * Simple x86 assembler for inline assembly compilation
 */

#include <assembler.h>
#include <mm.h>
#include <string.h>
#include <cyanxos.h>

/* Register names */
static const struct {
    const char *name;
    register_t id;
    u8 code;
} register_table[] = {
    /* 32-bit */
    { "eax", REG_EAX, 0 }, { "ebx", REG_EBX, 3 }, { "ecx", REG_ECX, 1 }, { "edx", REG_EDX, 2 },
    { "esi", REG_ESI, 6 }, { "edi", REG_EDI, 7 }, { "ebp", REG_EBP, 5 }, { "esp", REG_ESP, 4 },
    /* 16-bit */
    { "ax", REG_AX, 0 }, { "bx", REG_BX, 3 }, { "cx", REG_CX, 1 }, { "dx", REG_DX, 2 },
    { "si", REG_SI, 6 }, { "di", REG_DI, 7 }, { "bp", REG_BP, 5 }, { "sp", REG_SP, 4 },
    /* 8-bit */
    { "al", REG_AL, 0 }, { "ah", REG_AH, 4 }, { "bl", REG_BL, 3 }, { "bh", REG_BH, 7 },
    { "cl", REG_CL, 1 }, { "ch", REG_CH, 5 }, { "dl", REG_DL, 2 }, { "dh", REG_DH, 6 },
};

#define NUM_REGISTERS (sizeof(register_table) / sizeof(register_table[0]))

/* Instruction table */
static const struct {
    const char *name;
    instr_type_t type;
} instr_table[] = {
    { "mov", INSTR_MOV }, { "add", INSTR_ADD }, { "sub", INSTR_SUB },
    { "and", INSTR_AND }, { "or", INSTR_OR }, { "xor", INSTR_XOR },
    { "jmp", INSTR_JMP }, { "je", INSTR_JE }, { "jne", INSTR_JNE },
    { "jz", INSTR_JZ }, { "jnz", INSTR_JNZ }, { "call", INSTR_CALL },
    { "ret", INSTR_RET }, { "push", INSTR_PUSH }, { "pop", INSTR_POP },
    { "cmp", INSTR_CMP }, { "inc", INSTR_INC }, { "dec", INSTR_DEC },
    { "nop", INSTR_NOP }, { "hlt", INSTR_HLT }, { "cli", INSTR_CLI },
    { "sti", INSTR_STI }, { "int", INSTR_INT }, { "lea", INSTR_LEA },
    { "imul", INSTR_IMUL }, { "div", INSTR_DIV }, { "mod", INSTR_MOD },
    { "shl", INSTR_SHL }, { "shr", INSTR_SHR }, { "sal", INSTR_SAL },
    { "sar", INSTR_SAR }, { "test", INSTR_TEST },
};

#define NUM_INSTRUCTIONS (sizeof(instr_table) / sizeof(instr_table[0]))

/* Helper: skip whitespace */
static const char *skip_whitespace(const char *str) {
    while (*str && (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r')) {
        str++;
    }
    return str;
}

/* Helper: parse register */
static int parse_register(const char *str, register_t *reg) {
    for (u32 i = 0; i < NUM_REGISTERS; i++) {
        size_t len = strlen(register_table[i].name);
        if (strncmp(str, register_table[i].name, len) == 0) {
            *reg = register_table[i].id;
            return len;
        }
    }
    return 0;
}

/* Helper: parse number */
static int parse_number(const char *str, u32 *value) {
    *value = 0;
    int len = 0;
    int base = 10;
    
    /* Check for hex prefix */
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        base = 16;
        str += 2;
        len = 2;
    }
    
    while (*str) {
        int digit = -1;
        if (*str >= '0' && *str <= '9') {
            digit = *str - '0';
        } else if (*str >= 'a' && *str <= 'f') {
            digit = *str - 'a' + 10;
        } else if (*str >= 'A' && *str <= 'F') {
            digit = *str - 'A' + 10;
        } else {
            break;
        }
        
        if (digit >= base) {
            break;
        }
        
        *value = *value * base + digit;
        str++;
        len++;
    }
    
    return len;
}

/* Helper: parse operand */
static int parse_operand(const char *str, operand_t *operand) {
    str = skip_whitespace(str);
    
    /* Try register */
    register_t reg;
    if (parse_register(str, &reg) > 0) {
        operand->type = OPERAND_REGISTER;
        operand->value.reg = reg;
        return parse_register(str, &reg);
    }
    
    /* Try immediate value */
    u32 value;
    if (isdigit(*str)) {
        int len = parse_number(str, &value);
        if (len > 0) {
            operand->type = OPERAND_IMMEDIATE;
            operand->value.immediate = value;
            return len;
        }
    }
    
    /* Try label or memory */
    if (isalpha(*str) || *str == '_') {
        char label[256];
        int len = 0;
        while (isalnum(*str) || *str == '_') {
            label[len++] = *str++;
        }
        label[len] = '\0';
        
        operand->type = OPERAND_LABEL;
        operand->value.label = (char *)kmalloc(len + 1);
        strcpy(operand->value.label, label);
        return len;
    }
    
    return 0;
}

/* Create assembler */
assembler_t *asm_create(void) {
    assembler_t *asm = (assembler_t *)kmalloc(sizeof(assembler_t));
    if (asm == NULL) {
        return NULL;
    }
    
    memset(asm, 0, sizeof(assembler_t));
    
    asm->instruction_capacity = 256;
    asm->instructions = (instruction_t *)kmalloc(asm->instruction_capacity * sizeof(instruction_t));
    if (asm->instructions == NULL) {
        kfree(asm);
        return NULL;
    }
    
    asm->output = (u8 *)kmalloc(65536);  /* 64KB output buffer */
    if (asm->output == NULL) {
        kfree(asm->instructions);
        kfree(asm);
        return NULL;
    }
    
    return asm;
}

/* Destroy assembler */
void asm_destroy(assembler_t *asm) {
    if (asm == NULL) {
        return;
    }
    
    if (asm->instructions != NULL) {
        kfree(asm->instructions);
    }
    if (asm->output != NULL) {
        kfree(asm->output);
    }
    kfree(asm);
}

/* Parse assembly code */
int asm_parse(assembler_t *asm, const char *code) {
    if (asm == NULL || code == NULL) {
        return -1;
    }
    
    asm->instruction_count = 0;
    asm->error = false;
    
    const char *ptr = code;
    while (*ptr) {
        ptr = skip_whitespace(ptr);
        
        if (*ptr == '\0' || *ptr == ';') {
            /* Skip comments and empty lines */
            while (*ptr && *ptr != '\n') {
                ptr++;
            }
            ptr = skip_whitespace(ptr);
            continue;
        }
        
        /* Parse instruction mnemonic */
        char mnemonic[32];
        int len = 0;
        while (*ptr && isalpha(*ptr) && len < 31) {
            mnemonic[len++] = *ptr++;
        }
        mnemonic[len] = '\0';
        
        /* Find instruction */
        instr_type_t instr_type = INSTR_UNKNOWN;
        for (u32 i = 0; i < NUM_INSTRUCTIONS; i++) {
            if (strcmp(mnemonic, instr_table[i].name) == 0) {
                instr_type = instr_table[i].type;
                break;
            }
        }
        
        if (instr_type == INSTR_UNKNOWN) {
            snprintf(asm->error_message, sizeof(asm->error_message),
                    "Unknown instruction: %s", mnemonic);
            asm->error = true;
            return -1;
        }
        
        /* Expand instruction array if needed */
        if (asm->instruction_count >= asm->instruction_capacity) {
            asm->instruction_capacity *= 2;
            instruction_t *new_instrs = (instruction_t *)kmalloc(
                asm->instruction_capacity * sizeof(instruction_t));
            if (new_instrs == NULL) {
                return -1;
            }
            memcpy(new_instrs, asm->instructions,
                  asm->instruction_count * sizeof(instruction_t));
            kfree(asm->instructions);
            asm->instructions = new_instrs;
        }
        
        /* Store instruction */
        instruction_t *instr = &asm->instructions[asm->instruction_count++];
        instr->type = instr_type;
        memset(&instr->operand1, 0, sizeof(operand_t));
        memset(&instr->operand2, 0, sizeof(operand_t));
        
        /* Skip to end of line */
        while (*ptr && *ptr != '\n' && *ptr != ';') {
            ptr++;
        }
        ptr = skip_whitespace(ptr);
    }
    
    return asm->instruction_count;
}

/* Compile assembly to machine code */
int asm_compile(assembler_t *asm) {
    if (asm == NULL) {
        return -1;
    }
    
    asm->current_offset = 0;
    
    /* Simple compilation: for now just generate NOP equivalents */
    for (u32 i = 0; i < asm->instruction_count; i++) {
        instruction_t *instr = &asm->instructions[i];
        
        switch (instr->type) {
        case INSTR_NOP:
            if (asm->current_offset + 1 <= 65536) {
                asm->output[asm->current_offset++] = 0x90;  /* NOP opcode */
            }
            break;
            
        case INSTR_RET:
            if (asm->current_offset + 1 <= 65536) {
                asm->output[asm->current_offset++] = 0xC3;  /* RET opcode */
            }
            break;
            
        case INSTR_HLT:
            if (asm->current_offset + 1 <= 65536) {
                asm->output[asm->current_offset++] = 0xF4;  /* HLT opcode */
            }
            break;
            
        case INSTR_CLI:
            if (asm->current_offset + 1 <= 65536) {
                asm->output[asm->current_offset++] = 0xFA;  /* CLI opcode */
            }
            break;
            
        case INSTR_STI:
            if (asm->current_offset + 1 <= 65536) {
                asm->output[asm->current_offset++] = 0xFB;  /* STI opcode */
            }
            break;
            
        default:
            /* Placeholder: generate NOPs for unsupported instructions */
            if (asm->current_offset + 1 <= 65536) {
                asm->output[asm->current_offset++] = 0x90;
            }
            break;
        }
    }
    
    asm->output_size = asm->current_offset;
    return asm->output_size;
}

/* Get output */
const u8 *asm_get_output(assembler_t *asm, u32 *size) {
    if (asm == NULL || size == NULL) {
        return NULL;
    }
    
    *size = asm->output_size;
    return asm->output;
}

/* Get error message */
const char *asm_get_error(assembler_t *asm) {
    if (asm == NULL) {
        return NULL;
    }
    
    return asm->error ? asm->error_message : NULL;
}