#include <code.h>
#include <memres.h>
#include <regres.h>

FILE* codefile;
u8* buf;
u64 size;

epsilon_result_t load_code(const char* filename) {
	codefile = fopen(filename, "rb+");
	if (!codefile) return EPSILON_STATUS_EFAIL;

	fseek(codefile, 0, SEEK_END);
	size = ftell(codefile);
	rewind(codefile);

	buf = (u8*)malloc(size);

	if (fread(buf, size, 1, codefile) < 1) {
		return EPSILON_STATUS_EFAIL;
	}

	return EPSILON_STATUS_OK;
}

typedef struct {
	uint16_t instruction; /* 0-4 | 5-15 | 16-... | */
	uint64_t operand0;
	uint64_t operand1;
	uint64_t operand2;
} instruction_t;

#define OPCODE_TABLE_AVAILABLE
const char* opcodes[] = {
	"ADD imm64, reg, reg",
	"ADD reg, imm64, reg",
	"ADD reg, reg, reg",

	"SUB imm64, reg, reg",
	"SUB reg, imm64, reg",
	"SUB reg, reg, reg",

	"MUL imm64, reg, reg",
	"MUL reg, imm64, reg",
	"MUL reg, reg, reg",

	"DIV imm64, reg, reg",
	"DIV reg, imm64, reg",
	"DIV reg, reg, reg",

	"MOD imm64, reg, reg",
	"MOD reg, imm64, reg",
	"MOD reg, reg, reg",

	"MOV reg, imm64", /* MOV DEST, SRC */
	"MOV reg, reg",   /* MOV DEST, SRC */

	"INB imm64, imm64, reg",
	"INB imm64, reg, reg",
	"INB reg, imm64, reg",
	"INB reg, reg, reg",

	"OUTB imm64, imm64, reg",
	"OUTB imm64, reg, reg",
	"OUTB reg, imm64, reg",
	"OUTB reg, reg, reg",

	"DTBGB reg", /* Device tree & bus get base */

	"CMP imm64, imm64",
	"CMP imm64, reg",
	"CMP reg, imm64",
	"CMP reg reg",

	"JEQ IMM64",
	"JEQ REG",

	"JNEQ IMM64",
	"JNEQ REG",

	"JEQZ IMM64",
	"JEQZ REG",

	"JGT IMM64", /* Jump if greater  than */
	"JGT REG",

	"JLT IMM64", /* Jump if less than */
	"JLT REG",

	"JGE IMM64", /* Jump if greater than or equal */
	"JGE REG",

	"JLE IMM64", /* Jump if less than or equal */
	"JLE REG",

	"JMP IMM64",
	"JMP REG",

	"CALL IMM64",
	"CALL REG",

	"RET",

	"HLT",
};

#include <stdio.h> /* for debugging */
static int run_instruction(instruction_t* ins) {
    if (ins == NULL) {
        printf("[ERROR] run_instruction received a NULL pointer.\n");
        return;
    }

    int ins_len_bytes = (ins->instruction & 0x1F); 
    
    int ins_opcode = (ins->instruction >> 5) & 0x7FF; 

    printf("INS LEN (bytes) = %d\n", ins_len_bytes);
    printf("INS OPCODE (Bits 5-15) = %d (0x%X)\n", ins_opcode, ins_opcode);
    
    #ifdef OPCODE_TABLE_AVAILABLE
	printf("OPCODE: %s\n", opcode_table[ins_opcode]);
    #endif

	if (opcode == 0x31) return 0xFFFF;

    return ins_len_bytes;
}

epsilon_result_t execute_at(u64 addr) {
	regswrite(REG_RIP, addr);

	while (1) {
		/* continue executing code until a hlt or code size ends */
		uint64_t tmp_rip = 0;
		regsread(REG_RIP, &tmp_rip);

		instruction_t ins;
		memfetchn(32, tmp_rip, &ins);

		int len = run_instruction(&ins);
		if (len == 0xFFFF) break;
		tmp_rip += len;

		regswrite(REG_RIP, tmp_rip);
	}

	return EPSILON_STATUS_OK;
}
