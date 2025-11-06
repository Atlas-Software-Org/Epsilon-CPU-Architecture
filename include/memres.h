/*
 *    ARCv1 Memory Resources
 */

#ifndef MEMRES_H
#define MEMRES_H 1

#include <types.h>
#include <string.h>

typedef struct {
	void* allocated_base;
	u64 allocated_size;
} ram_t;

/* Emulator specific functions */
epsilon_result_t meminit(u64 sz);
epsilon_result_t memclean();
epsilon_result_t memresvregion(u64 sz, u64* out_addr);

/* Fetch/write  memory */
__attribute__((hot))
epsilon_result_t memfetchn(u64 bytes, u64 addr, void* out);
__attribute__((hot))
epsilon_result_t memwriten(u64 bytes, u64 addr, const void* in);

/* Dereferencing memory (pointers) */
epsilon_result_t memderef64(u64 addr, u64* out);
epsilon_result_t memderef32(u64 addr, u32* out);
epsilon_result_t memderef16(u64 addr, u16* out);
epsilon_result_t memderef8(u64 addr, u8* out);

#endif /* MEMRES_H */
