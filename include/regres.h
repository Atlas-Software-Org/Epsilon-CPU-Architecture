#ifndef REGRES_H
#define REGRES_H 1

#include <types.h>

typedef struct {
	u64 registers_gpr[16];
	u64 page_table;
	u64 rip;
	u64 sb, sp;
	u64 flags;
	u64 reg_ctx_id;
} regs_t;

#define REG_R0	0
#define REG_R1	1
#define REG_R2	2
#define REG_R3	3
#define REG_R4	4
#define REG_R5	5
#define REG_R6	6
#define REG_R7	7
#define REG_R8	8
#define REG_R9	9
#define REG_R10	10
#define REG_R11	11
#define REG_R12	12
#define REG_R13	13
#define REG_R14	14
#define REG_R15	15
#define REG_RPT	16
#define REG_RIP	17
#define REG_RSB	18
#define REG_RSP	19
#define REG_FLAGS 20
#define REG_CONTEXT_ID 21

#define FLAG_CMPEQ  0b00001
#define FLAG_CMPGT  0b00010
#define FLAG_CMPGTE 0b00100
#define FLAG_CMPLT  0b01000
#define FLAG_CMPLTE 0b10000
#define FLAG_ZERO   FLAG_CMPEQ

epsilon_result_t regsinit();
epsilon_result_t regsread(u8 regcode, u64* out);
epsilon_result_t regswrite(u8 regcode, u64 in);

#endif /* REGRES_H */
