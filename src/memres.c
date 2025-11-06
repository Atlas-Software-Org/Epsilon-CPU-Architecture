#include <stdlib.h>
#include <memres.h>

#define RSV_TYPE_PROCESSOR 0
#define RSV_TYPE_OS        1
#define RSV_TYPE_INVALID_MEM 2
#define RSV_TYPE_NONE      3

struct resv_entry {
    u64 base;
    u64 size;
    u8 resvtype;    
};

ram_t* ram;
struct resv_entry **resv_entries;
u64 resv_entry_count = 0;

epsilon_result_t meminit(u64 sz) {
    if (sz <= 0) return EPSILON_STATUS_ENOMEM;
    ram = (ram_t*)malloc(sizeof(ram_t));
    if (!ram) return EPSILON_STATUS_ENOMEM;
    ram->allocated_base = malloc(sz);
    if (!ram->allocated_base) return EPSILON_STATUS_ENOMEM;
    ram->allocated_size = sz;
    return EPSILON_STATUS_OK;
}

epsilon_result_t memclean() {
	free(ram->allocated_base);
	free(ram);
	return EPSILON_STATUS_OK;
}

u64 ram_current_boundary = 0;
epsilon_result_t memresvregion(u64 sz, u64* out_addr) {
    if (ram_current_boundary + sz > ram->allocated_size) {
        return EPSILON_STATUS_ENOMEM;
    }

    struct resv_entry* new_entry = (struct resv_entry*)malloc(sizeof(struct resv_entry));
    if (!new_entry) return EPSILON_STATUS_ENOMEM;

    new_entry->base = ram_current_boundary; 
    new_entry->size = sz;
    new_entry->resvtype = RSV_TYPE_NONE;
    
    ram_current_boundary += sz; 
    
    resv_entries = (struct resv_entry**)realloc(resv_entries, (resv_entry_count + 1) * sizeof(struct resv_entry*));
    resv_entries[resv_entry_count++] = new_entry;

    *out_addr = new_entry->base;
    return EPSILON_STATUS_OK;
}

__attribute__((hot))
epsilon_result_t memfetchn(u64 bytes, u64 addr, void* out) {
    if (addr > ram->allocated_size || bytes > ram->allocated_size - addr) {
        return EPSILON_STATUS_ENOMEM;
    }

    const u8* src_ptr = (const u8*)((u64)ram->allocated_base + addr);

	memcpy(out, src_ptr, bytes);

    return EPSILON_STATUS_OK;
}

__attribute__((hot))
epsilon_result_t memwriten(u64 bytes, u64 addr, const void* in) {
	if (addr > ram->allocated_size || bytes > ram->allocated_size - addr) {
		return EPSILON_STATUS_ENOMEM;
	}

	u8* dest_ptr = (u8*)((u64)ram->allocated_base + addr); 

	memcpy(dest_ptr, in, bytes);

	return EPSILON_STATUS_OK;
}

epsilon_result_t memderef64(u64 addr, u64* out) {
    return memfetchn(8, addr, out);
}

epsilon_result_t memderef32(u64 addr, u32* out) {
    return memfetchn(4, addr, out);
}

epsilon_result_t memderef16(u64 addr, u16* out) {
    return memfetchn(2, addr, out);
}

epsilon_result_t memderef8(u64 addr, u8* out) {
    return memfetchn(1, addr, out);
}
