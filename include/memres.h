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

/* Emulator specific */
epsilon_result_t meminit(u64 sz);
epsilon_result_t memclean();
epsilon_result_t memcreatevirtaddrspace(
    int isolated, 
    u64 v_base,   
    u64 size,     
    u8 perms      
);
epsilon_result_t mmu_translate(u64 v_addr, u64* p_offset, u8 required_perms);

/* Fetch/write */
__attribute__((hot))
epsilon_result_t memfetchn(u64 bytes, u64 v_addr, void* out);
__attribute__((hot))
epsilon_result_t memwriten(u64 bytes, u64 v_addr, const void* src);

/* Memory pointer dereferncing */
epsilon_result_t memderef64(u64 addr, u64* out);
epsilon_result_t memderef32(u64 addr, u32* out);
epsilon_result_t memderef16(u64 addr, u16* out);
epsilon_result_t memderef8(u64 addr, u8* out);

#define PERM_READ (1<<8)
#define PERM_WRITE (1<<6)
#define PERM_EXEC (1<<4)

#endif /* MEMRES_H */
