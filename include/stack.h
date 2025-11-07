#ifndef STACK_H
#define STACK_H

#include <types.h>

typedef struct {
	u64 addr;
	u64 len;	
} stack_t;

epsilon_result_t stackinit();
epsilon_result_t stack_push(u64 val);
epsilon_result_t stack_pop(u64 regcode);
epsilon_result_t stack_pop2(u64* out);

#endif /* STACK_H */
