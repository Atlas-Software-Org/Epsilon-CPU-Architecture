#include <code.h>
#include <regres.h>
#include <memres.h>
#include <stack.h>
#include <stdio.h>
#include <stdlib.h>

FILE* codefile;
u8* buf;
u64 size;

int g_ins_len = 0;

epsilon_result_t load_code(const char* filename) {
    codefile = fopen(filename, "rb");
    if (!codefile) return EPSILON_STATUS_EFAIL;

    fseek(codefile, 0, SEEK_END);
    size = ftell(codefile);
    rewind(codefile);

    buf = (u8*)malloc(size);
    if (!buf) {
        fclose(codefile);
        return EPSILON_STATUS_EFAIL;
    }

    if (fread(buf, 1, size, codefile) < size) {
        fclose(codefile);
        free(buf);
        return EPSILON_STATUS_EFAIL;
    }

    fclose(codefile);

    memwriten(size, 0, buf);
    free(buf);

    return EPSILON_STATUS_OK;
}

#pragma pack(push, 1)
typedef struct {
    u16 instruction; /* bits 0–4: length, bits 5–15: opcode */
    u64 operand0;
    u64 operand1;
    u64 operand2;
} instruction_t;
#pragma pack(pop)

#define OPCODE_TABLE_AVAILABLE
const char* opcodes[] = {
	"ADD imm64, reg, reg", "ADD reg, imm64, reg", "ADD reg, reg, reg",
	"SUB imm64, reg, reg", "SUB reg, imm64, reg", "SUB reg, reg, reg",
	"MUL imm64, reg, reg", "MUL reg, imm64, reg", "MUL reg, reg, reg",
	"DIV imm64, reg, reg", "DIV reg, imm64, reg", "DIV reg, reg, reg",
	"MOD imm64, reg, reg", "MOD reg, imm64, reg", "MOD reg, reg, reg",
	"MOV reg, imm64", "MOV reg, reg",
	"INB imm64, imm64, reg", "INB imm64, reg, reg", "INB reg, imm64, reg", "INB reg, reg, reg",
	"OUTB imm64, imm64, reg", "OUTB imm64, reg, reg", "OUTB reg, imm64, reg", "OUTB reg, reg, reg",
	"DEPRECATED",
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
	/* V0.5 instructions */
	"DTBOUT reg, reg", "DTBIN reg, reg",
};

#define ADDirr		0x00
#define ADDrir		0x01
#define ADDrrr		0x02
#define SUBirr		0x03
#define SUBrir		0x04
#define SUBrrr		0x05
#define MULirr		0x06
#define MULrir		0x07
#define MULrrr		0x08
#define DIVirr		0x09
#define DIVrir		0x0A
#define DIVrrr		0x0B
#define MODirr		0x0C
#define MODrir		0x0D
#define MODrrr		0x0E
#define MOVri		0x0F
#define MOVrr		0x10
#define INBiir		0x11
#define INBirr		0x12
#define INBrir		0x13
#define INBrrr		0x14
#define OUTBiir		0x15
#define OUTBirr		0x16
#define OUTBrir		0x17
#define OUTBrrr		0x18
#define DTBGBr		0x19 /* Deprecated as of version 0.5 */
#define CMPii		0x1A
#define CMPir		0x1B
#define CMPri		0x1C
#define CMPrr		0x1D
#define JEQp		0x1E
#define JEQr		0x1F
#define JNEQp		0x20
#define JNEQr		0x21
#define JEQZp		0x22
#define JEQZr		0x23
#define JGTp		0x24
#define JGTr		0x25
#define JLTp		0x26
#define JLTr		0x27
#define JGEp		0x28
#define JGEr		0x29
#define JLEp		0x2A
#define JLEr		0x2B
#define JMPp		0x2C
#define JMPr		0x2D
#define CALLp		0x2E
#define CALLr		0x2F
#define RET			0x30
#define HLT			0x31
#define LOADrp		0x32
#define STOREpr		0x33
#define NOP			0x34
#define PUSHi		0x35
#define PUSHr		0x36
#define PUSHp		0x37
#define POPr		0x39
#define POPp		0x3A
#define ANDiir		0x3B
#define ANDirr		0x3C
#define ANDrir		0x3D
#define ANDrrr		0x3E
#define XORiir		0x3F
#define XORirr		0x40
#define XORrir		0x41
#define XORrrr		0x42
#define ORiir		0x43
#define ORirr		0x44
#define ORrir		0x45
#define ORrrr		0x46
#define NOTir		0x47
#define NOTrr		0x48
#define SHLiir		0x49
#define SHLirr		0x4A
#define SHLrir		0x4B
#define SHLrrr		0x4C
#define SHRiir		0x4D
#define SHRirr		0x4E
#define SHRrir		0x4F
#define SHRrrr		0x50
#define DTBOUTrr	0x51
#define DTBINrr		0x52

static epsilon_result_t get_jump_target(u8 ins, u64 op, u64* target_addr) {
    if (ins == JMPp || ins == JEQp || ins == JNEQp || ins == JEQZp ||
        ins == JGTp || ins == JLTp || ins == JGEp || ins == JLEp || ins == CALLp) {
        *target_addr = op;
        return EPSILON_STATUS_OK;
    } else {
        return regsread(op, target_addr);
    }
}


epsilon_result_t handle_instruction(u8 ins, u64 op0, u64 op1, u64 op2) {
    epsilon_result_t ret = 0;
    u64 final = 0;
    u64 arg0 = 0;
    u64 arg1 = 0;
    u64 flags = 0;
    u64 ptr = 0;
    u64 target_addr = 0;

    switch (ins) {
        /* Arithmetic Instructions */
        case ADDirr:  /* ADD imm64, reg, reg (op2 = op0 + op1) */
            arg0 = op0;
            ret = regsread(op1, &arg1);
            final = arg0 + arg1;
            ret = regswrite(op2, final);
            break;

        case ADDrir:  /* ADD reg, imm64, reg (op2 = op0 + op1) */
            ret = regsread(op0, &arg0);
            arg1 = op1;
            final = arg0 + arg1;
            ret = regswrite(op2, final);
            break;

        case ADDrrr:  /* ADD reg, reg, reg (op2 = op0 + op1) */
            ret = regsread(op0, &arg0);
            ret = regsread(op1, &arg1);
            final = arg0 + arg1;
            ret = regswrite(op2, final);
            break;

        case SUBirr:  /* SUB imm64, reg, reg (op2 = op0 - op1) */
            arg0 = op0;
            ret = regsread(op1, &arg1);
            final = arg0 - arg1;
            ret = regswrite(op2, final);
            break;

        case SUBrir:  /* SUB reg, imm64, reg (op2 = op0 - op1) */
            ret = regsread(op0, &arg0);
            arg1 = op1;
            final = arg0 - arg1;
            ret = regswrite(op2, final);
            break;

        case SUBrrr:  /* SUB reg, reg, reg (op2 = op0 - op1) */
            ret = regsread(op0, &arg0);
            ret = regsread(op1, &arg1);
            final = arg0 - arg1;
            ret = regswrite(op2, final);
            break;

        case MULirr:  /* MUL imm64, reg, reg (op2 = op0 * op1) */
            arg0 = op0;
            ret = regsread(op1, &arg1);
            final = arg0 * arg1;
            ret = regswrite(op2, final);
            break;

        case MULrir:  /* MUL reg, imm64, reg (op2 = op0 * op1) */
            ret = regsread(op0, &arg0);
            arg1 = op1;
            final = arg0 * arg1;
            ret = regswrite(op2, final);
            break;

        case MULrrr:  /* MUL reg, reg, reg (op2 = op0 * op1) */
            ret = regsread(op0, &arg0);
            ret = regsread(op1, &arg1);
            final = arg0 * arg1;
            ret = regswrite(op2, final);
            break;

        case DIVirr:  /* DIV imm64, reg, reg (op2 = op0 / op1) */
            arg0 = op0;
            ret = regsread(op1, &arg1);
            if (arg1 == 0) return EPSILON_STATUS_EXCEPTIONUNHANDLED;
            final = arg0 / arg1;
            ret = regswrite(op2, final);
            break;

        case DIVrir:  /* DIV reg, imm64, reg (op2 = op0 / op1) */
            ret = regsread(op0, &arg0);
            arg1 = op1;
            if (arg1 == 0) return EPSILON_STATUS_EXCEPTIONUNHANDLED;
            final = arg0 / arg1;
            ret = regswrite(op2, final);
            break;

        case DIVrrr:  /* DIV reg, reg, reg (op2 = op0 / op1) */
            ret = regsread(op0, &arg0);
            ret = regsread(op1, &arg1);
            if (arg1 == 0) return EPSILON_STATUS_EXCEPTIONUNHANDLED;
            final = arg0 / arg1;
            ret = regswrite(op2, final);
            break;

        case MODirr:  /* MOD imm64, reg, reg (op2 = op0 % op1) */
            arg0 = op0;
            ret = regsread(op1, &arg1);
            if (arg1 == 0) return EPSILON_STATUS_EXCEPTIONUNHANDLED;
            final = arg0 % arg1;
            ret = regswrite(op2, final);
            break;

        case MODrir:  /* MOD reg, imm64, reg (op2 = op0 % op1) */
            ret = regsread(op0, &arg0);
            arg1 = op1;
            if (arg1 == 0) return EPSILON_STATUS_EXCEPTIONUNHANDLED;
            final = arg0 % arg1;
            ret = regswrite(op2, final);
            break;

        case MODrrr:  /* MOD reg, reg, reg (op2 = op0 % op1) */
            ret = regsread(op0, &arg0);
            ret = regsread(op1, &arg1);
            if (arg1 == 0) return EPSILON_STATUS_EXCEPTIONUNHANDLED;
            final = arg0 % arg1;
            ret = regswrite(op2, final);
            break;

        case MOVri:  /* MOV reg, imm64 (op0 = op1) */
            ret = regswrite(op0, op1);
            break;

        case MOVrr:  /* MOV reg, reg (op0 = op1) */
            ret = regsread(op1, &arg1);
            ret = regswrite(op0, arg1);
            break;

        case INBiir:
        case INBirr:
        case INBrir:
        case INBrrr:
        case OUTBiir:
        case OUTBirr:
        case OUTBrir:
        case OUTBrrr:
            break;

        case DTBGBr:
        	printf("Deprecated instruction DTBGBr\n\r");
            break;

        /* Comparison Instructions */
        case CMPii:  /* CMP imm64, imm64 */
            arg0 = op0;
            arg1 = op1;
            goto SET_FLAGS; // Jump to common flag setting logic
        case CMPir:  /* CMP imm64, reg */
            arg0 = op0;
            ret = regsread(op1, &arg1);
            goto SET_FLAGS;
        case CMPri:  /* CMP reg, imm64 */
            ret = regsread(op0, &arg0);
            arg1 = op1;
            goto SET_FLAGS;
        case CMPrr:  /* CMP reg, reg */
            ret = regsread(op0, &arg0);
            ret = regsread(op1, &arg1);

        SET_FLAGS:
            flags = 0; // Clear all flags

            if (arg0 == arg1) flags |= FLAG_CMPEQ;
            if (arg0 > arg1)  flags |= FLAG_CMPGT;
            if (arg0 >= arg1) flags |= FLAG_CMPGTE;
            if (arg0 < arg1)  flags |= FLAG_CMPLT;
            if (arg0 <= arg1) flags |= FLAG_CMPLTE;

            ret = regswrite(REG_FLAGS, flags);
            break;

        /* Conditional Jump Instructions */
        case JEQp:
        case JEQr:
            ret = regsread(REG_FLAGS, &flags);
            if (flags & FLAG_CMPEQ) {
                ret = get_jump_target(ins, op0, &target_addr);
                // Set RIP to (Target - g_ins_len) so the +g_ins_len in execute_at lands on Target
                regswrite(REG_RIP, target_addr - g_ins_len); 
            }
            break;

        case JNEQp:
        case JNEQr:
            ret = regsread(REG_FLAGS, &flags);
            if (!(flags & FLAG_CMPEQ)) {
                ret = get_jump_target(ins, op0, &target_addr);
                regswrite(REG_RIP, target_addr - g_ins_len);
            }
            break;

        case JEQZp:
        case JEQZr:
            ret = regsread(REG_FLAGS, &flags);
            if (flags & FLAG_ZERO) { // FLAG_ZERO is FLAG_CMPEQ (0b1)
                ret = get_jump_target(ins, op0, &target_addr);
                regswrite(REG_RIP, target_addr - g_ins_len);
            }
            break;

        case JGTp:
        case JGTr:
            ret = regsread(REG_FLAGS, &flags);
            if (flags & FLAG_CMPGT) {
                ret = get_jump_target(ins, op0, &target_addr);
                regswrite(REG_RIP, target_addr - g_ins_len);
            }
            break;

        case JLTp:
        case JLTr:
            ret = regsread(REG_FLAGS, &flags);
            if (flags & FLAG_CMPLT) {
                ret = get_jump_target(ins, op0, &target_addr);
                regswrite(REG_RIP, target_addr - g_ins_len);
            }
            break;

        case JGEp:
        case JGEr:
            ret = regsread(REG_FLAGS, &flags);
            if (flags & FLAG_CMPGTE) {
                ret = get_jump_target(ins, op0, &target_addr);
                regswrite(REG_RIP, target_addr - g_ins_len);
            }
            break;

        case JLEp:
        case JLEr:
            ret = regsread(REG_FLAGS, &flags);
            if (flags & FLAG_CMPLTE) {
                ret = get_jump_target(ins, op0, &target_addr);
                regswrite(REG_RIP, target_addr - g_ins_len);
            }
            break;

        case JMPp:
        case JMPr:
            ret = get_jump_target(ins, op0, &target_addr);
            regswrite(REG_RIP, target_addr - g_ins_len);
            break;

        case CALLp:
        	ret = regsread(REG_RIP, &ptr);
        	stack_push(ptr);
        	ret = get_jump_target(ins, op0, &target_addr);
        	ret = regswrite(REG_RIP, target_addr - g_ins_len);
        	break;
        	
        case CALLr:
        	u64 callr_ptr;
        	ret = regsread(op0, &callr_ptr);
        	ret = regsread(REG_RIP, &ptr);
        	ret = stack_push(ptr);
        	ret = get_jump_target(ins, callr_ptr, &target_addr);
        	regswrite(REG_RIP, target_addr - g_ins_len);
        	break;
        	
        case RET:
        	ret = stack_pop(ptr);
        	ret = get_jump_target(ins, ptr, &target_addr);
        	regswrite(REG_RIP, target_addr - g_ins_len);
            break;

        case HLT:
            ret = EPSILON_STATUS_OK;
            break;

        case LOADrp: { /* LOAD REG, [PTR] (op0 = dest reg, op1 = address) */
            u64 addr = op1;
            u64 dest_reg = op0;
            u64 tmp_val = 0;
            ret = memfetchn(8, addr, &tmp_val); // Fetch 8 bytes from memory
            ret = regswrite(dest_reg, tmp_val);
            break;
        }

        case STOREpr: { /* STORE [PTR], REG (op0 = address, op1 = source reg) */
            u64 addr = op0;
            u64 src_reg = op1;
            u64 tmp_val = 0;
            ret = regsread(src_reg, &tmp_val);
            ret = memwriten(8, addr, &tmp_val); // Write 8 bytes to memory
            break;
        }

        case NOP:
            break;

        case PUSHi:
        	ret = stack_push(op0);
        	break;
        
        case PUSHr:
        	ret = regsread(op0, &arg0);
        	ret = stack_push(arg0);
        	break;
        	
        case PUSHp:
        	ret = memderef64(op0, &arg0);
        	ret = stack_push(arg0);
        	break;

        case POPr:
        	ret = stack_pop(op0);
        	break;
        	
        case POPp:
        	ret = stack_pop2(&arg0);
        	ret = memwriten(8, op0, arg0);
        	break;

        case ANDiir:
        	arg0 = op0;
        	arg1 = op1;
        	ret = regswrite(op2, arg0 & arg1);
        	break;
        
        case ANDirr:
        	arg0 = op0;
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 & arg1);
        	break;
        
        case ANDrir:
        	ret = regsread(op0, &arg0);
        	arg1 = op1;
        	ret = regswrite(op2, arg0 & arg1);
        	break;
        
        case ANDrrr:
        	ret = regsread(op0, &arg0);
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 & arg1);
        	break;
        
        case XORiir:
        	arg0 = op0;
        	arg1 = op1;
        	ret = regswrite(op2, arg0 ^ arg1);
        	break;
        
        case XORirr:
        	arg0 = op0;
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 ^ arg1);
        	break;
        
        case XORrir:
        	ret = regsread(op0, &arg0);
        	arg1 = op1;
        	ret = regswrite(op2, arg0 ^ arg1);
        	break;
        
        case XORrrr:
        	ret = regsread(op0, &arg0);
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 ^ arg1);
        	break;
        
        case ORiir:
        	arg0 = op0;
        	arg1 = op1;
        	ret = regswrite(op2, arg0 | arg1);
        	break;
        
        case ORirr:
        	arg0 = op0;
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 | arg1);
        	break;
        
        case ORrir:
        	ret = regsread(op0, &arg0);
        	arg1 = op1;
        	ret = regswrite(op2, arg0 | arg1);
        	break;
        
        case ORrrr:
        	ret = regsread(op0, &arg0);
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 | arg1);
        	break;
        
        case NOTir:
        	arg0 = op0;
        	ret = regswrite(op1, ~arg0);
        	break;
        
        case NOTrr:
        	ret = regsread(op0, &arg0);
        	ret = regswrite(op1, ~arg0);
        	break;
        
        case SHLiir:
        	arg0 = op0;
        	arg1 = op1;
        	ret = regswrite(op2, arg0 << arg1);
        	break;
        
        case SHLirr:
        	arg0 = op0;
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 << arg1);
        	break;
        
        case SHLrir:
        	ret = regsread(op0, &arg0);
        	arg1 = op1;
        	ret = regswrite(op2, arg0 << arg1);
        	break;
        
        case SHLrrr:
        	ret = regsread(op0, &arg0);
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 << arg1);
        	break;
        
        case SHRiir:
        	arg0 = op0;
        	arg1 = op1;
        	ret = regswrite(op2, arg0 >> arg1);
        	break;
        
        case SHRirr:
        	arg0 = op0;
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 >> arg1);
        	break;
        
        case SHRrir:
        	ret = regsread(op0, &arg0);
        	arg1 = op1;
        	ret = regswrite(op2, arg0 >> arg1);
        	break;
        
        case SHRrrr:
        	ret = regsread(op0, &arg0);
        	ret = regsread(op1, &arg1);
        	ret = regswrite(op2, arg0 >> arg1);
        	break;

        case DTBOUTrr:
        case DTBINrr:
        	break;
        	
        default:
            ret = EPSILON_STATUS_EFAIL;
            break;
    }

    return ret;
}

#define VERBOSE_EXECUTION
static int run_instruction(instruction_t* ins) {
    if (!ins) return -1;

    int ins_len_bytes = (ins->instruction & 0x1F);
    int ins_opcode    = (ins->instruction >> 5) & 0x7FF;

    if (ins_len_bytes == 0 || ins_len_bytes > 32)
        return -1; /* Illegal Instruction Fault */

    g_ins_len = ins_len_bytes;

    handle_instruction(ins_opcode, ins->operand0, ins->operand1, ins->operand2);

#ifdef VERBOSE_EXECUTION
#ifdef OPCODE_TABLE_AVAILABLE
    if (ins_opcode < (int)(sizeof(opcodes) / sizeof(opcodes[0])))
        printf("OPCODE: %s\n", opcodes[ins_opcode]);
    else
        printf("OPCODE: UNKNOWN (0x%X)\n", ins_opcode);
#endif

    printf("INS LEN (bytes) = %d\n", ins_len_bytes);
    printf("INS OPCODE = %d (0x%X)\n", ins_opcode, ins_opcode);
    printf("Operands: %llu %llu %llu\n",
           (unsigned long long)ins->operand0,
           (unsigned long long)ins->operand1,
           (unsigned long long)ins->operand2);
#endif

    if (ins_opcode == HLT)
        return 0xFFFF; /* HALT */


    return ins_len_bytes;
}

epsilon_result_t execute_at(u64 addr) {
    regswrite(REG_RIP, addr);

    while (1) {
        u64 tmp_rip = 0;
        regsread(REG_RIP, &tmp_rip);

        instruction_t ins = {0};

        if (memfetchn(sizeof(instruction_t), tmp_rip, &ins) != EPSILON_STATUS_OK) {
            printf("[CPU] Memory access fault during instruction fetch at 0x%llX\n", (unsigned long long)tmp_rip);
            return EPSILON_STATUS_EFAIL;
        }

        int len = run_instruction(&ins);
        if (len == -1) {
            printf("[CPU] Illegal Instruction Fault (IIF) at 0x%llX\n", (unsigned long long)tmp_rip);
            return EPSILON_STATUS_EXCEPTIONUNHANDLED;
        }

        if (len == 0xFFFF) {
            printf("[CPU] HLT instruction encountered, stopping execution.\n\r");
            break;
        }

        tmp_rip += len;
        regswrite(REG_RIP, tmp_rip);
    }

    return EPSILON_STATUS_OK;
}
