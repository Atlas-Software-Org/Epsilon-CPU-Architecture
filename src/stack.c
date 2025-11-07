#include <stack.h>
#include <types.h>
#include <stdlib.h>
#include <memres.h>
#include <regres.h>
#include <stdio.h>

#define VERBOSE_STACKTRACE
#include <stdio.h>

#ifdef VERBOSE_STACKTRACE
#define stackdbg(format, ...) printf(format, ##__VA_ARGS__)
#else
#define stackdbg(format, ...)
#endif

stack_t *stack;

epsilon_result_t stackinit() {
    stack = (stack_t*)malloc(sizeof(stack_t));
    if (!stack) {
        return EPSILON_STATUS_ENOMEM;
    }

    const u64 STACK_V_BASE = 0xFFFFFFFFFFFF0000;
    const u64 STACK_SIZE   = 0x1000;

    epsilon_result_t ret = memcreatevirtaddrspace(1, STACK_V_BASE, STACK_SIZE, 0xFF);
    
    if (ret != EPSILON_STATUS_OK) {
        stackdbg("FATAL: Failed to create stack VAddrSpace with error %d\n\r", ret);
        free(stack);
        return ret;
    }
    
    stack->len = STACK_SIZE;

    ret = regswrite(REG_RSB, STACK_V_BASE);
    if (ret != EPSILON_STATUS_OK) return ret;

    ret = regswrite(REG_RSP, STACK_V_BASE + STACK_SIZE);
    if (ret != EPSILON_STATUS_OK) return ret;

    return EPSILON_STATUS_OK;
}

epsilon_result_t stack_push(u64 val) {
	u64 sp, sb;
	epsilon_result_t ret = regsread(REG_RSB, &sb);
	if (ret != EPSILON_STATUS_OK) return ret;
	ret = regsread(REG_RSP, &sp);
	if (ret != EPSILON_STATUS_OK) return ret;

	ret = memwriten(8, sp+sb-8, &val);
	if (ret != EPSILON_STATUS_OK) return ret;
	sp-=8;

	ret = regswrite(REG_RSB, sb);
	if (ret != EPSILON_STATUS_OK) return ret;
	ret = regswrite(REG_RSP, sp);
	if (ret != EPSILON_STATUS_OK) return ret;

	stackdbg("Pushed the value \n\r%llX", val);

	return EPSILON_STATUS_OK;
}

epsilon_result_t stack_pop(u64 regcode) {
	u64 sp, sb;
	epsilon_result_t ret = regsread(REG_RSB, &sb);
	if (ret != EPSILON_STATUS_OK) return ret;
	ret = regsread(REG_RSP, &sp);
	if (ret != EPSILON_STATUS_OK) return ret;

	u64 val = 0;
	ret = memfetchn(8, sp+sb-8, &val);
	if (ret != EPSILON_STATUS_OK) return ret;
	sp+=8;

	ret = regswrite(regcode, val);
	if (ret != EPSILON_STATUS_OK) return ret;

	ret = regswrite(REG_RSB, sb);
	if (ret != EPSILON_STATUS_OK) return ret;
	ret = regswrite(REG_RSP, sp);
	if (ret != EPSILON_STATUS_OK) return ret;

	stackdbg("Popped the value 0x%llX\n\r", val);

	return EPSILON_STATUS_OK;
}

epsilon_result_t stack_pop2(u64* out) {
	u64 sp, sb;
	epsilon_result_t ret = regsread(REG_RSB, &sb);
	if (ret != EPSILON_STATUS_OK) return ret;
	ret = regsread(REG_RSP, &sp);
	if (ret != EPSILON_STATUS_OK) return ret;

	u64 val = 0;
	ret = memfetchn(8, sp+sb-8, &val);
	if (ret != EPSILON_STATUS_OK) return ret;
	sp+=8;

	*out = val;

	ret = regswrite(REG_RSB, sb);
	if (ret != EPSILON_STATUS_OK) return ret;
	ret = regswrite(REG_RSP, sp);
	if (ret != EPSILON_STATUS_OK) return ret;

	stackdbg("Popped the value 0x%llX\n\r", val);

	return EPSILON_STATUS_OK;
}
