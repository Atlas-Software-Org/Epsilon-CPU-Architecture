#ifndef CODE_H
#define CODE_H 1

#include <types.h>

epsilon_result_t load_code(const char* filename);
epsilon_result_t execute_at(u64 addr); /* if addr is 0 then jump to the start of the file */

#endif /* CODE_H */
