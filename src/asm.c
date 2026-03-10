/*
 * CS2206 MiniProject - SIMPLEX Assembler
 * Author: Saksham Agarwal
 * Standard: ISO C89 (gcc -std=c89 -pedantic -W -Wall)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LABELS 1000
#define MAX_CODE 100000
#define MAX_LINE_LEN 256
#define MAX_ERRORS 100

/* --- Data Structures --- */

typedef struct {
    char mnemonic[10];
    int opcode;
    int expects_operand; /* 0 = none, 1 = value, 2 = offset (branching) */
} Instruction;

typedef struct {
    char name[50];
    int address;
} Label;

typedef struct {
    int line_number;
    char message[100];
} ErrorLog;

/* --- Global Variables --- */

Instruction isa_table[] = {
    {"ldc", 0, 1}, {"adc", 1, 1}, {"ldl", 2, 1}, {"stl", 3, 1},
    {"ldnl", 4, 1}, {"stnl", 5, 1}, {"add", 6, 0}, {"sub", 7, 0},
    {"shl", 8, 0}, {"shr", 9, 0}, {"adj", 10, 1}, {"a2sp", 11, 0},
    {"sp2a", 12, 0}, {"call", 13, 2}, {"return", 14, 0}, {"brz", 15, 2},
    {"brlz", 16, 2}, {"br", 17, 2}, {"HALT", 18, 0}, {"SET", -1, 1}, {"data", -2, 1}
};
int num_instructions = 21;

Label symbol_table[MAX_LABELS];
int label_count = 0;

int machine_code[MAX_CODE];
char source_lines[MAX_CODE][MAX_LINE_LEN]; 
int memory_addresses[MAX_CODE];
int instruction_count = 0;

ErrorLog errors[MAX_ERRORS];
int error_count = 0;

/* --- Helper Functions --- */

void log_error(int line, const char *msg) {
    if (error_count < MAX_ERRORS) {
        errors[error_count].line_number = line;
        strcpy(errors[error_count].message, msg);
        error_count++;
    }
}

int get_instruction(const char *mnemonic, Instruction *inst) {
    int i;
    for (i = 0; i < num_instructions; i++) {
        if (strcmp(isa_table[i].mnemonic, mnemonic) == 0) {
            *inst = isa_table[i];
            return 1;
        }
    }
    return 0;
}

int add_label(const char *name, int address, int line) {
    int i;
    for (i = 0; i < label_count; i++) {
        if (strcmp(symbol_table[i].name, name) == 0) {
            log_error(line, "Duplicate label definition");
            return 0;
        }
    }
    strcpy(symbol_table[label_count].name, name);
    symbol_table[label_count].address = address;
    label_count++;
    return 1;
}

int get_label_address(const char *name, int *address) {
    int i;
    for (i = 0; i < label_count; i++) {
        if (strcmp(symbol_table[i].name, name) == 0) {
            *address = symbol_table[i].address;
            return 1;
        }
    }
    return 0;
}

/* Strips comments and newline characters */
void clean_line(char *line) {
    char *comment_pos = strchr(line, ';');
    if (comment_pos != NULL) {
        *comment_pos = '\0';
    }
    line[strcspn(line, "\r\n")] = 0;
}

/* --- Pass 1: Build Symbol Table --- */
void pass_one(FILE *file) {
    char line[MAX_LINE_LEN];
    char line_copy[MAX_LINE_LEN];
    int pc = 0;
    int line_num = 1;

    while (fgets(line, sizeof(line), file)) {
        char *token;
        clean_line(line);
        strcpy(line_copy, line);
        
        token = strtok(line_copy, " \t");
        if (token == NULL) {
            line_num++;
            continue; /* Empty line */
        }

        /* Check if the first token is a label */
        if (token[strlen(token) - 1] == ':') {
            token[strlen(token) - 1] = '\0'; /* Remove colon */
            add_label(token, pc, line_num);
            token = strtok(NULL, " \t"); /* Move to next token (instruction) */
        }

        if (token != NULL) {
            /* It's an instruction. We just increment PC in Pass 1. */
            /* Note: SET and data instructions are handled slightly differently, 
               but for standard SIMPLEX, they take 1 memory location. */
            pc++;
        }
        line_num++;
    }
}

/* --- Pass 2: Generate Machine Code --- */
void pass_two(FILE *file) {
    char line[MAX_LINE_LEN];
    char original_line[MAX_LINE_LEN];
    int pc = 0;
    int line_num = 1;

    while (fgets(line, sizeof(line), file)) {
        char *token;
        char *mnemonic_token = NULL;
        char *operand_token = NULL;
        Instruction inst;

        clean_line(line);
        strcpy(original_line, line);
        
        token = strtok(line, " \t");
        if (token == NULL) {
            line_num++;
            continue;
        }

        /* Skip label if present, we already recorded it in Pass 1 */
        if (token[strlen(token) - 1] == ':') {
            token = strtok(NULL, " \t");
        }

        if (token == NULL) {
            line_num++;
            continue; /* Line was just a label */
        }

        mnemonic_token = token;
        operand_token = strtok(NULL, " \t");

        if (get_instruction(mnemonic_token, &inst)) {
            int operand_value = 0;
            int machine_word = 0;

            if (inst.expects_operand > 0) {
                if (operand_token == NULL) {
                    log_error(line_num, "Missing operand");
                } else {
                    /* Check if operand is a label or a number */
                    if (isalpha(operand_token[0])) {
                        if (!get_label_address(operand_token, &operand_value)) {
                            log_error(line_num, "No such label");
                        } else {
                            /* Calculate PC-relative offset for branches */
                            if (inst.expects_operand == 2) {
                                operand_value = operand_value - pc - 1;
                            }
                        }
                    } else {
                        /* It's a number (decimal, hex, octal) */
                        char *endptr;
                        operand_value = strtol(operand_token, &endptr, 0);
                        if (*endptr != '\0') {
                            log_error(line_num, "Invalid number format");
                        }
                    }
                }
            } else if (operand_token != NULL) {
                log_error(line_num, "Unexpected operand");
            }

            /* Encode Instruction */
            if (inst.opcode == -2) { /* 'data' instruction */
                machine_word = operand_value;
            } else if (inst.opcode == -1) { /* 'SET' instruction (placeholder logic) */
                machine_word = operand_value;
            } else {
                /* Standard instruction: 8-bit opcode, 24-bit signed operand */
                int masked_operand = operand_value & 0x00FFFFFF;
                machine_word = (masked_operand << 8) | (inst.opcode & 0xFF);
            }

            /* Store code and formatting strings for listing file */
            machine_code[pc] = machine_word;
            memory_addresses[pc] = pc;
            
            /* Clean up excess whitespace for listing file */
            {
                char clean_orig[MAX_LINE_LEN] = "";
                char *tmp = strtok(original_line, " \t");
                while(tmp != NULL) {
                    strcat(clean_orig, tmp);
                    strcat(clean_orig, " ");
                    tmp = strtok(NULL, " \t");
                }
                strcpy(source_lines[pc], clean_orig);
            }
            
            pc++;
            instruction_count = pc;

        } else {
            log_error(line_num, "Unknown instruction mnemonic");
        }
        line_num++;
    }
}

/* --- File Generation --- */

void generate_files(const char *base_name) {
    char out_name[MAX_LINE_LEN];
    FILE *f_obj, *f_lst, *f_log;
    int i;

    /* 1. Object File (.o) */
    if (error_count == 0) {
        sprintf(out_name, "%s.o", base_name);
        f_obj = fopen(out_name, "wb");
        if (f_obj) {
            fwrite(machine_code, sizeof(int), instruction_count, f_obj);
            fclose(f_obj);
            printf("Generated Object File: %s\n", out_name);
        }
    }

    /* 2. Listing File (.lst) */
    sprintf(out_name, "%s.lst", base_name);
    f_lst = fopen(out_name, "w");
    if (f_lst) {
        for (i = 0; i < instruction_count; i++) {
            fprintf(f_lst, "%08X %08X %s\n", memory_addresses[i], machine_code[i], source_lines[i]);
        }
        fclose(f_lst);
        printf("Generated Listing File: %s\n", out_name);
    }

    /* 3. Log File (.log) */
    sprintf(out_name, "%s.log", base_name);
    f_log = fopen(out_name, "w");
    if (f_log) {
        if (error_count == 0) {
            fprintf(f_log, "Assembly completed successfully with 0 errors.\n");
        } else {
            fprintf(f_log, "Assembly failed with %d errors:\n", error_count);
            for (i = 0; i < error_count; i++) {
                fprintf(f_log, "Line %d: %s\n", errors[i].line_number, errors[i].message);
            }
        }
        fclose(f_log);
        printf("Generated Log File: %s\n", out_name);
    }
}

/* --- Main Execution --- */

int main(int argc, char *argv[]) {
    FILE *source_file;
    char base_name[MAX_LINE_LEN];
    char *dot_ptr;

    if (argc != 2) {
        printf("Error: Invalid arguments.\nUsage: ./asm <filename.asm>\n");
        return 1;
    }

    /* Extract base filename (e.g., 'test' from 'test.asm') */
    strcpy(base_name, argv[1]);
    dot_ptr = strrchr(base_name, '.');
    if (dot_ptr != NULL) {
        *dot_ptr = '\0';
    }

    source_file = fopen(argv[1], "r");
    if (source_file == NULL) {
        printf("Error: Could not open file %s\n", argv[1]);
        return 1;
    }

    /* Execute Pass 1 */
    pass_one(source_file);

    /* Rewind file for Pass 2 */
    rewind(source_file);

    /* Execute Pass 2 */
    pass_two(source_file);

    fclose(source_file);

    /* Output Results */
    if (error_count > 0) {
        int i;
        printf("\nAssembly failed with %d errors:\n", error_count);
        for (i = 0; i < error_count; i++) {
            printf("Line %d: %s\n", errors[i].line_number, errors[i].message);
        }
    } else {
        printf("\nAssembly successful!\n");
    }

    generate_files(base_name);

    return 0;
}