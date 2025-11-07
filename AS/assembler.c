#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

typedef struct {
	uint16_t instruction; 
	uint64_t operand0;
	uint64_t operand1;
	uint64_t operand2;
} instruction_t;

const char* opcode_formats[] = {
	"ADD imm64, reg, reg", "ADD reg, imm64, reg", "ADD reg, reg, reg",
	"SUB imm64, reg, reg", "SUB reg, imm64, reg", "SUB reg, reg, reg",
	"MUL imm64, reg, reg", "MUL reg, imm64, reg", "MUL reg, reg, reg",
	"DIV imm64, reg, reg", "DIV reg, imm64, reg", "DIV reg, reg, reg",
	"MOD imm64, reg, reg", "MOD reg, imm64, reg", "MOD reg, reg, reg",
	"MOV reg, imm64", "MOV reg, reg",
	"INB imm64, imm64, reg", "INB imm64, reg, reg", "INB reg, imm64, reg", "INB reg, reg, reg",
	"OUTB imm64, imm64, reg", "OUTB imm64, reg, reg", "OUTB reg, imm64, reg", "OUTB reg, reg, reg",
	"DTBGB reg",
	"CMP imm64, imm64", "CMP imm64, reg", "CMP reg, imm64", "CMP reg reg",
	"JEQ [ptr]", "JEQ reg",
	"JNEQ [ptr]", "JNEQ reg",
	"JEQZ [ptr]", "JEQZ reg",
	"JGT [ptr]", "JGT reg",
	"JLT [ptr]", "JLT reg",
	"JGE [ptr]", "JGE reg",
	"JLE [ptr]", "JLE reg",
	"JMP [ptr]", "JMP reg",
	"CALL [ptr]", "CALL reg",
	"RET", "HLT",
	/* V0.2 instructions */
	"LOAD reg, [ptr]", "STORE [ptr], reg",
	"NOP",
	/* V0.3 instructions */
	"PUSH imm64", "PUSH reg", "PUSH [ptr]",
	"POP reg", "POP [ptr]",
	/* V0.4 instructions */
	"AND imm64, imm64, reg", "AND imm64, reg, reg", "AND reg, imm64, reg", "AND reg, reg, reg",
	"XOR imm64, imm64, reg", "XOR imm64, reg, reg", "XOR reg, imm64, reg", "XOR reg, reg, reg",
	"OR imm64, imm64, reg", "OR imm64, reg, reg", "OR reg, imm64, reg", "OR reg, reg, reg",
	"NOT imm64, reg", "NOT reg, reg",
	"SHL imm64, imm64, reg", "SHL imm64, reg, reg", "SHL reg, imm64, reg", "SHL reg, reg, reg",
	"SHR imm64, imm64, reg", "SHR imm64, reg, reg", "SHR reg, imm64, reg", "SHR reg, reg, reg",
};
#define NUM_OPCODE_FORMATS 80

// --- Helper Functions (Retained) ---

uint64_t get_register_id(const char* reg_str) {
    char upper_str[8];
    strncpy(upper_str, reg_str, 7);
    upper_str[7] = '\0';
    for (int i = 0; upper_str[i]; i++) upper_str[i] = toupper(upper_str[i]);

    if (strcmp(upper_str, "RIP") == 0) return 16;
    if (strcmp(upper_str, "RSB") == 0) return 17;
    if (strcmp(upper_str, "RSP") == 0) return 18;
    if (strcmp(upper_str, "RPT") == 0) return 19;

    if (upper_str[0] == 'R' && upper_str[1] >= '0' && upper_str[1] <= '9') {
        uint64_t id = strtoull(upper_str + 1, NULL, 10);
        if (id <= 15) return id;
    }
    return 0xFF; 
}

int is_register(const char* token) {
    return get_register_id(token) != 0xFF;
}

int is_immediate(const char* token) {
    if (is_register(token)) return 0;
    char* endptr = NULL;
    strtoull(token, &endptr, 0); 
    return endptr != token; 
}

// --- Corrected Assemble Line Function ---

int assemble_line(const char* line, instruction_t* out_instruction) {
	// 1. Preprocessing and tokenizing
	char line_copy[256];
	strncpy(line_copy, line, 255);
	line_copy[255] = '\0';
    
    // Use strtok_r for safe tokenization
    char *saveptr_line = NULL;

	char* mnemonic = strtok_r(line_copy, " \t\n", &saveptr_line);
	if (!mnemonic || mnemonic[0] == ';' || mnemonic[0] == '#') return 0;
	
    /* FIX 1: Eliminate 'const' warning */
    // Instead of using pointer arithmetic on 'line' (const char*), 
    // we rely on saveptr_line from strtok_r to get the rest of the string.
	char* operands_str = saveptr_line; 
	
	// Tokenize the actual operands
	char op_copy[256];
    // Copy the remaining part of the line (operands_str) for tokenizing
    if (operands_str) {
        strncpy(op_copy, operands_str, sizeof(op_copy) - 1);
        op_copy[sizeof(op_copy) - 1] = '\0';
    } else {
        op_copy[0] = '\0'; // Handle no operands case (e.g., HLT)
    }

	char* actual_operands[3] = {NULL};
	int actual_count = 0;
	
    char *saveptr_op = NULL;
	char* op_token = strtok_r(op_copy, ", \t\n", &saveptr_op);
	while (op_token && actual_count < 3) {
		// Simple trim of leading/trailing whitespace
		size_t len = strlen(op_token);
        while (len > 0 && isspace((unsigned char)op_token[len - 1])) op_token[--len] = '\0';
        size_t start = 0;
        while (op_token[start] && isspace((unsigned char)op_token[start])) start++;
        
        if (op_token[start] != '\0') {
            actual_operands[actual_count++] = op_token + start;
        }
		op_token = strtok_r(NULL, ", \t\n", &saveptr_op);
	}

	// 2. Find the correct Opcode Index and Format Match
	int opcode_id = -1;
	char expected_format_str[256] = ""; 

	for (int i = 0; i < NUM_OPCODE_FORMATS; ++i) {
		char format_copy[256];
		strncpy(format_copy, opcode_formats[i], 255);
		
        /* FIX 2: Replaced strtok with strtok_r */
        char *saveptr_format_outer = NULL;
		char* format_mnemonic = strtok_r(format_copy, " \t", &saveptr_format_outer);
		if (strcasecmp(format_mnemonic, mnemonic) != 0) continue; 
		
		// Get the format tokens for type checking
		char format_tokens_copy[256];
        // The rest of the format string is in saveptr_format_outer
		strncpy(format_tokens_copy, saveptr_format_outer, 255);
		
        /* FIX 3: Replaced strtok with strtok_r */
        char *saveptr_format_inner = NULL;
		char* format_token = strtok_r(format_tokens_copy, ", \t", &saveptr_format_inner);
		int expected_count = 0;
		int match = 1;

		while (format_token && expected_count < 3) {
			if (expected_count >= actual_count) {
				match = 0;
				break;
			}
			
			// Check type match
			if (strcasecmp(format_token, "imm64") == 0 || strcasecmp(format_token, "imm") == 0) {
				if (!is_immediate(actual_operands[expected_count])) {
					match = 0; break;
				}
			} else if (strcasecmp(format_token, "reg") == 0) {
				if (!is_register(actual_operands[expected_count])) {
					match = 0; break;
				}
			}
			expected_count++;
            /* FIX 4: Replaced strtok with strtok_r */
			format_token = strtok_r(NULL, ", \t", &saveptr_format_inner);
		}

		if (match && expected_count == actual_count) {
			opcode_id = i;
			// Save the format string for parsing
			// Use the original format string pointer + length to skip the mnemonic
			strncpy(expected_format_str, opcode_formats[i] + strlen(format_mnemonic) + 1, 255);
			break; 
		}
	}
	
	if (opcode_id == -1) {
		fprintf(stderr, "Error: Opcode not found or operand mismatch for line: %s", line);
		return -2;
	}
	
	// 3. Code Generation (Populate instruction_t)
	out_instruction->instruction = 0;
	out_instruction->operand0 = 0;
	out_instruction->operand1 = 0;
	out_instruction->operand2 = 0;

	// a. Opcode (bits 5-15)
	out_instruction->instruction |= (uint16_t)opcode_id << 5;
	
	// b. Parse Operands
	uint64_t* operands_ptrs[] = {
		&out_instruction->operand0, 
		&out_instruction->operand1, 
		&out_instruction->operand2
	};
	
	char format_copy_parse[256];
	strncpy(format_copy_parse, expected_format_str, 255);
    
    /* FIX 5: Replaced strtok with strtok_r */
    char *saveptr_parse = NULL;
	char* format_token = strtok_r(format_copy_parse, ", \t", &saveptr_parse);
	
	for (int k = 0; k < actual_count; k++) {
		if (!format_token) break;

		if (strcasecmp(format_token, "imm64") == 0) {
			*operands_ptrs[k] = strtoull(actual_operands[k], NULL, 0); 
		} else if (strcasecmp(format_token, "reg") == 0) {
			*operands_ptrs[k] = get_register_id(actual_operands[k]); 
		}
        /* FIX 6: Replaced strtok with strtok_r */
		format_token = strtok_r(NULL, ", \t", &saveptr_parse);
	}
	
	// c. Calculate and set Instruction Length (bits 0-4)
	uint8_t instruction_length = sizeof(uint16_t);
	instruction_length += actual_count * sizeof(uint64_t); 
	
	out_instruction->instruction |= (instruction_length & 0x1F); 

	return instruction_length; 
}

int main(int argc, char* argv[]) {
	if (argc < 2) {
		printf("Usage: %s <assembly_file.asm>\n", argv[0]);
		return -1;
	}

	FILE* input_file = fopen(argv[1], "r");
	if (!input_file) {
		perror("Error opening input file");
		return -1;
	}

	char output_filename[256];
	strncpy(output_filename, argv[1], sizeof(output_filename) - 1);
	char* dot_pos = strrchr(output_filename, '.');
	if (dot_pos) *dot_pos = '\0';
	strcat(output_filename, ".bin");

	FILE* output_file = fopen(output_filename, "wb");
	if (!output_file) {
		perror("Error opening output file");
		fclose(input_file);
		return -1;
	}

	char line[256];
	int line_num = 0;
	while (fgets(line, sizeof(line), input_file)) {
		line_num++;
		instruction_t inst = {0};
		
		int len = assemble_line(line, &inst);
		
		if (len > 0) {
			if (len == 2) {
				fwrite(&inst.instruction, sizeof(uint8_t), 2, output_file);
			} else if (len == 10) {
				fwrite(&inst.instruction, sizeof(uint8_t), 2, output_file);
				fwrite(&inst.operand0, sizeof(uint8_t), 8, output_file);
			} else if (len == 18) {
				fwrite(&inst.instruction, sizeof(uint8_t), 2, output_file);
				fwrite(&inst.operand0, sizeof(uint8_t), 8, output_file);
				fwrite(&inst.operand1, sizeof(uint8_t), 8, output_file);
			} else if (len == 26) {
				fwrite(&inst.instruction, sizeof(uint8_t), 2, output_file);
				fwrite(&inst.operand0, sizeof(uint8_t), 8, output_file);
				fwrite(&inst.operand1, sizeof(uint8_t), 8, output_file);
				fwrite(&inst.operand2, sizeof(uint8_t), 8, output_file);
			} else {
				fprintf(stderr, "Error on line %d: Invalid calculated instruction length (%d).\n", line_num, len);
			}
		} else if (len < 0) {
			fprintf(stderr, "Skipping line %d.\n", line_num);
		}
	}

	fclose(input_file);
	fclose(output_file);

	printf("Assembly complete. Instructions written to: %s\n", output_filename);
	return 0;
}
