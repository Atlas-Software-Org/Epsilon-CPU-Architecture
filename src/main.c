#include <stdio.h>
#include <types.h>
#include <memres.h>
#include <regres.h>
#include <code.h>
#include <stack.h>
#include <gfx.h>

#define VERBOSE

void print_err(epsilon_result_t result, const char* __restrict faulter) {
    if (result == EPSILON_STATUS_OK) {
#ifdef VERBOSE
		printf("[%s] Succeeded\n\r", faulter);
#endif
    } else {
        switch (result) {
            case EPSILON_STATUS_EFAIL:
                fprintf(stderr, "[%s] Procedure failed\n\r", faulter);
                break;
            case EPSILON_STATUS_ENOMEM:
                fprintf(stderr, "[%s] Out of memory\n\r", faulter);
                break;
            case EPSILON_STATUS_ENODEV:
                fprintf(stderr, "[%s] Device not found\n\r", faulter);
                break;
            case EPSILON_STATUS_ENOSYS:
                fprintf(stderr, "[%s] Unimplemented\n\r", faulter);
                break;
            case EPSILON_STATUS_ENODEVATTACHED:
                fprintf(stderr, "[%s] Device not attached\n\r", faulter);
                break;
            case EPSILON_STATUS_EXCEPTIONUNHANDLED:
                fprintf(stderr, "[%s] Emulator could not handle exception\n\r", faulter);
                break;
            default:
                fprintf(stderr, "[%s] Unknown fault\n\r", faulter);
                break;
        }
    }
}

int main(int argc, char** argv) {
    epsilon_results_t result = meminit(4 * (1024 * 1024)); /* allocate 4 MiB TODO: use parameters for deciding memory size */
    print_err(result, "meminit()");

	result = regsinit();
	print_err(result, "regsinit()");

	result = stackinit();
	print_err(result, "stackinit()");

	result = gfxinit();
	print_err(result, "gfxinit()");

	result = load_code(argv[1]);
	result = execute_at(0);

	/* epilogue */

    result = memclean();
    print_err(result, "memclean()");

    return 0;
}
