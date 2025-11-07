#include <stdlib.h>
#include <string.h>
#include <regres.h>

#include <stdio.h>
#define VERBOSE_REGTRACE
#ifdef VERBOSE_REGTRACE
#define regdbg(format, ...) printf(format, ##__VA_ARGS__)
#else
#define regdbg(s, ...)
#endif

regs_t* regs;

epsilon_result_t regsinit() {
	regs = (regs_t*)malloc(sizeof(regs_t));
    
	if (!regs) return EPSILON_STATUS_ENOMEM;
    
	memset(regs, 0, sizeof(regs_t));
    
	return EPSILON_STATUS_OK;
}

epsilon_result_t regsread(u8 regcode, u64* out) {
    if (!regs) return EPSILON_STATUS_EFAIL;
    
	if (regcode < 16) { 
		*out = regs->registers_gpr[regcode];
	} else {
		switch (regcode) {
			case REG_RPT:
				*out = regs->page_table;
				break;
			case REG_RIP:
				*out = regs->rip;
				break;
			case REG_RSB:
				*out = regs->sb;
				break;
			case REG_RSP:
				*out = regs->sp;
				break;
			case REG_FLAGS:
				*out = regs->flags;
				break;
			case REG_CONTEXT_ID:
				*out = regs->reg_ctx_id;
			default:
				/* instruction operand fault (IPF) */
				return EPSILON_STATUS_INVALID_REGISTER; 
		}
	}
	regdbg("Read from register %u the value 0x%llX\n\r", regcode, *out);
	return EPSILON_STATUS_OK;
}

epsilon_result_t regswrite(u8 regcode, u64 in) {
    if (!regs) return EPSILON_STATUS_EFAIL;

	if (regcode < 16) {
		regs->registers_gpr[regcode] = in;
	} else {
		switch (regcode) {
			case REG_RPT:
				regs->page_table = in;
				break;
			case REG_RIP:
				regs->rip = in;
				break;
			case REG_RSB:
				regs->sb = in;
				break;
			case REG_RSP:
				regs->sp = in;
				break;
			case REG_FLAGS:
				regs->flags = in;
				break;
			default:
				/* instruction operand fault (IPF) */
				return EPSILON_STATUS_INVALID_REGISTER;
		}
	}
	regdbg("Wrote to register %u the value 0x%llX\n\r", regcode, in);
	return EPSILON_STATUS_OK;
}
