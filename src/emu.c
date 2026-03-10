/*
 * CS2206 MiniProject - SIMPLEX Emulator
 * Author: Saksham Agarwal
 * Standard: ISO C89 (gcc -std=c89 -pedantic -W -Wall)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MEM 100000

/* --- Emulator Hardware --- */
int memory[MAX_MEM];
int A = 0, B = 0, PC = 0, SP = 0;
int instruction_count = 0;
int memory_limit = 0;

/* --- Command Line Options --- */
int opt_trace = 0;
int opt_read = 0;
int opt_write = 0;
int opt_before = 0;
int opt_after = 0;

/* Mnemonic Lookup for Trace */
const char *mnemonics[] = {
    "ldc", "adc", "ldl", "stl", "ldnl", "stnl", "add", "sub",
    "shl", "shr", "adj", "a2sp", "sp2a", "call", "return", "brz",
    "brlz", "br", "HALT"
};

/* --- Helper Functions --- */
void print_isa() {
    printf("Opcode Mnemonic Operand\n");
    printf("0      ldc      value\n");
    printf("1      adc      value\n");
    printf("2      ldl      value\n");
    printf("3      stl      value\n");
    printf("4      ldnl     value\n");
    printf("5      stnl     value\n");
    printf("6      add      \n");
    printf("7      sub      \n");
    printf("8      shl      \n");
    printf("9      shr      \n");
    printf("10     adj      value\n");
    printf("11     a2sp     \n");
    printf("12     sp2a     \n");
    printf("13     call     offset\n");
    printf("14     return   \n");
    printf("15     brz      offset\n");
    printf("16     brlz     offset\n");
    printf("17     br       offset\n");
    printf("18     HALT     \n");
    printf("       SET      value\n");
    printf("       data     value\n");
}

void dump_memory(const char *title) {
    int i;
    printf("\n--- Memory Dump %s ---\n", title);
    for (i = 0; i < memory_limit; i += 4) {
        printf("%08X: %08X %08X %08X %08X\n", 
               i, memory[i], memory[i+1], memory[i+2], memory[i+3]);
    }
    printf("----------------------------\n\n");
}

/* --- The Virtual Machine --- */
void execute_program() {
    int is_running = 1;

    while (is_running) {
        int instr;
        int opcode;
        int operand;
        int current_PC;

        if (PC < 0 || PC >= MAX_MEM) {
            printf("ERROR: PC out of bounds (%d)\n", PC);
            break;
        }

        /* 1. Fetch */
        instr = memory[PC];
        current_PC = PC;

        /* 2. Decode */
        opcode = instr & 0xFF;         /* Bottom 8 bits */
        operand = instr >> 8;          /* Top 24 bits */
        
        /* 2's Complement Sign Extension for negative 24-bit numbers */
        if (operand & 0x00800000) {
            operand |= 0xFF000000;
        }

        /* Implicitly perform increment BEFORE actions */
        PC++;

        if (opt_trace) {
            if (opcode >= 0 && opcode <= 18) {
                printf("PC=%08X, SP=%08X, A=%08X, B=%08X | %s %d\n", 
                       current_PC, SP, A, B, mnemonics[opcode], operand);
            } else {
                printf("PC=%08X, SP=%08X, A=%08X, B=%08X | DATA %d\n", 
                       current_PC, SP, A, B, instr);
            }
        }

        /* 3. Execute */
        switch (opcode) {
            case 0: /* ldc */
                B = A; 
                A = operand; 
                break;
            case 1: /* adc */
                A = A + operand; 
                break;
            case 2: /* ldl */
                B = A; 
                A = memory[SP + operand]; 
                if (opt_read) {
                    printf("Read Memory[%08X] finds %08X\n", SP + operand, A);
                }
                break;
            case 3: /* stl */
                memory[SP + operand] = A; 
                if (opt_write) {
                    printf("Wrote Memory[%08X] as %08X\n", SP + operand, A);
                }
                A = B; 
                break;
            case 4: /* ldnl */
                A = memory[A + operand]; 
                if (opt_read) {
                    printf("Read Memory[%08X] finds %08X\n", A + operand, memory[A + operand]);
                }
                break;
            case 5: /* stnl */
                memory[A + operand] = B; 
                if (opt_write) {
                    printf("Wrote Memory[%08X] as %08X\n", A + operand, B);
                }
                break;
            case 6: /* add */
                A = B + A; 
                break;
            case 7: /* sub */
                A = B - A; 
                break;
            case 8: /* shl */
                A = B << A; 
                break;
            case 9: /* shr */
                A = B >> A; 
                break;
            case 10: /* adj */
                SP = SP + operand; 
                break;
            case 11: /* a2sp */
                SP = A; 
                A = B; 
                break;
            case 12: /* sp2a */
                B = A; 
                A = SP; 
                break;
            case 13: /* call */
                B = A; 
                A = PC; 
                PC = PC + operand; 
                break;
            case 14: /* return */
                PC = A; 
                A = B; 
                break;
            case 15: /* brz */
                if (A == 0) {
                    PC = PC + operand; 
                }
                break;
            case 16: /* brlz */
                if (A < 0) {
                    PC = PC + operand; 
                }
                break;
            case 17: /* br */
                PC = PC + operand; 
                break;
            case 18: /* HALT */
                is_running = 0; 
                if (opt_trace) {
                    printf("Program Execution Finished (HALT).\n");
                }
                break;
            default:
                /* In case it hits raw data initialized in memory */
                is_running = 0;
                printf("ERROR: Invalid Opcode Detected: %d at PC: %08X\n", opcode, current_PC);
                break;
        }

        instruction_count++;
        
        /* Failsafe to prevent truly infinite loops during testing */
        if (instruction_count > 10000) {
            printf("ERROR: Instruction limit reached. Infinite loop safely aborted.\n");
            break;
        }
    }
}

/* --- Main Function --- */
int main(int argc, char *argv[]) {
    FILE *obj_file;
    char *filename = NULL;
    int i;

    /* Parse Arguments */
    if (argc < 2) {
        printf("Usage: ./emu [options] filename.o\n");
        printf("Options:\n  -trace, -read, -write, -before, -after, -wipe, -isa\n");
        return 1;
    }

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-trace") == 0) {
            opt_trace = 1;
        } else if (strcmp(argv[i], "-read") == 0) {
            opt_read = 1;
        } else if (strcmp(argv[i], "-write") == 0) {
            opt_write = 1;
        } else if (strcmp(argv[i], "-before") == 0) {
            opt_before = 1;
        } else if (strcmp(argv[i], "-after") == 0) {
            opt_after = 1;
        } else if (strcmp(argv[i], "-isa") == 0) {
            print_isa();
            return 0;
        } else if (strcmp(argv[i], "-wipe") == 0) {
            A = 0; B = 0; PC = 0; SP = 0;
            printf("Registers wiped.\n");
        } else {
            filename = argv[i]; /* Treat non-flag as the filename */
        }
    }

    if (filename == NULL) {
        printf("Error: No object file specified.\n");
        return 1;
    }

    /* Load the Object File into Virtual Memory */
    obj_file = fopen(filename, "rb");
    if (!obj_file) {
        printf("Error: Could not open file %s\n", filename);
        return 1;
    }

    memory_limit = fread(memory, sizeof(int), MAX_MEM, obj_file);
    fclose(obj_file);

    if (opt_before) {
        dump_memory("BEFORE");
    }

    execute_program();

    if (opt_after) {
        dump_memory("AFTER");
    }

    printf("\nEmulator halted. Total instructions executed: %d\n", instruction_count);

    return 0;
}