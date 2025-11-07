#include <stdlib.h>
#include <memres.h>
#include <regres.h>

#define VERBOSE_MEMTRACE
#include <stdio.h>

#ifdef VERBOSE_MEMTRACE
#define memdbg(format, ...) printf(format, ##__VA_ARGS__)
#else
#define memdbg(s, args)
#endif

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

#define P_BASE_UNBACKED 0xFFFFFFFFFFFFFFFFULL

typedef struct {
    u64 v_base;     
    u64 p_base;
    u64 size;       
    u8  perms;      
    u64 context_id; 
    int is_unbacked; 
} virtaddrspace_t;

typedef struct {
    u64 context_id;
    virtaddrspace_t** spaces;
    u64 space_count;
} mmu_context_t;

mmu_context_t** mmu_contexts; 
u64 mmu_context_count; 
u64 next_context_id;

mmu_context_t* get_or_create_mmu_context(int isolated) {
    if (!isolated && mmu_context_count > 0) {
        return mmu_contexts[0];
    }
    
    mmu_context_t* new_context = (mmu_context_t*)malloc(sizeof(mmu_context_t));
    if (!new_context) return NULL;
    
    new_context->context_id = next_context_id;
    new_context->spaces = NULL;
    new_context->space_count = 0;

    void* realloc_ptr = realloc(mmu_contexts, (mmu_context_count + 1) * sizeof(mmu_context_t*));
    if (realloc_ptr == NULL) { 
        free(new_context); 
        return NULL; 
    }
    
    mmu_contexts = (mmu_context_t**)realloc_ptr;
    mmu_contexts[mmu_context_count++] = new_context;
    next_context_id++;

    return new_context;
}

u64 ram_current_boundary = 0;
epsilon_result_t memcreatevirtaddrspace(
    int isolated, 
    u64 v_base,   
    u64 size,     
    u8 perms      
) {
    mmu_context_t* target_context = get_or_create_mmu_context(isolated);
    if (!target_context) return EPSILON_STATUS_ENOMEM;
    
    if (!isolated) {
        if (ram_current_boundary + size > ram->allocated_size) {
            return EPSILON_STATUS_ENOMEM;
        }
    }
    
    virtaddrspace_t* new_space = (virtaddrspace_t*)malloc(sizeof(virtaddrspace_t));
    if (!new_space) return EPSILON_STATUS_ENOMEM;

    if (isolated) {
        new_space->p_base = P_BASE_UNBACKED;
        new_space->is_unbacked = 1;
    } else {
        new_space->p_base = ram_current_boundary;
        new_space->is_unbacked = 0;
        ram_current_boundary += size;
    }

    new_space->v_base = v_base;
    new_space->size = size;
    new_space->perms = perms;
    new_space->context_id = target_context->context_id;

    void* realloc_ptr = realloc(target_context->spaces, 
                                (target_context->space_count + 1) * sizeof(virtaddrspace_t*));

    if (realloc_ptr == NULL) {
        free(new_space);
        return EPSILON_STATUS_ENOMEM;
    }
    
    target_context->spaces = (virtaddrspace_t**)realloc_ptr;
    target_context->spaces[target_context->space_count++] = new_space;


    memdbg("Created VAddrSpace (Context %llu, Unbacked=%d): V=0x%llX, Size=%zu\n\r", 
           target_context->context_id, isolated, v_base, size);
           
    return EPSILON_STATUS_OK;
}

epsilon_result_t mmu_translate(u64 v_addr, u64* p_offset, u8 required_perms) {
    u64 current_context_id;
    if (regsread(REG_CONTEXT_ID, &current_context_id) != EPSILON_STATUS_OK) {
        return EPSILON_STATUS_EXCEPTIONUNHANDLED; 
    }
    
    mmu_context_t* active_context = NULL;
    
    for (u64 i = 0; i < mmu_context_count; i++) {
        if (mmu_contexts[i]->context_id == current_context_id) {
            active_context = mmu_contexts[i];
            break;
        }
    }
    
    if (active_context == NULL) {
        memdbg("MMU Fault: No active context set (ID %llu)\n\r", current_context_id);
        return EPSILON_STATUS_EXCEPTIONUNHANDLED;
    }

    for (u64 i = 0; i < active_context->space_count; i++) {
        virtaddrspace_t* space = active_context->spaces[i];
        
        if (v_addr >= space->v_base && v_addr < (space->v_base + space->size)) {
            
            if (!(space->perms & required_perms)) {
                memdbg("MMU Fault: Permission denied for V=0x%llX (Context %llu)\n\r", v_addr, current_context_id);
                return EPSILON_STATUS_EXCEPTIONUNHANDLED; 
            }
            
            if (space->is_unbacked) {
                memdbg("MMU Fault: Access to unbacked VAddr 0x%llX (Context %llu)\n\r", v_addr, current_context_id);
                return EPSILON_STATUS_EXCEPTIONUNHANDLED; 
            }

            u64 offset = v_addr - space->v_base;
            *p_offset = space->p_base + offset;
            
            return EPSILON_STATUS_OK;
        }
    }
    
    memdbg("MMU Fault: VAddr 0x%llX not mapped in context %llu\n\r", v_addr, current_context_id);
    return EPSILON_STATUS_EXCEPTIONUNHANDLED;
}

__attribute__((hot))
epsilon_result_t memfetchn(u64 bytes, u64 v_addr, void* out) {
    u64 p_offset;

    epsilon_result_t status = mmu_translate(v_addr, &p_offset, PERM_READ);
    
    if (status != EPSILON_STATUS_OK) {
        memdbg("MMU Fault on read at VAddr 0x%llX (Status %d)\n\r", v_addr, status);
        return status; 
    }

    if (p_offset + bytes > ram->allocated_size) {
        memdbg("MMU Bounds Check Failed: PADDR 0x%llX out of RAM bounds (Size %zu)\n\r", 
               p_offset, ram->allocated_size);
        return EPSILON_STATUS_EXCEPTIONUNHANDLED; 
    }

    const u8* src_ptr = (const u8*)(ram->allocated_base + p_offset);

    memcpy(out, src_ptr, bytes);

    memdbg("Fetched %zu bytes from VAddr 0x%llX (PAddr 0x%llX)\n\r", bytes, v_addr, p_offset);
    
    return EPSILON_STATUS_OK;
}

// src/memres.c

__attribute__((hot))
epsilon_result_t memwriten(u64 bytes, u64 v_addr, const void* src) {
    u64 p_offset;

    epsilon_result_t status = mmu_translate(v_addr, &p_offset, PERM_WRITE);
    
    if (status != EPSILON_STATUS_OK) {
        memdbg("MMU Fault on write at VAddr 0x%llX (Status %d)\n\r", v_addr, status);
        return status; 
    }

    if (p_offset + bytes > ram->allocated_size) {
        memdbg("MMU Bounds Check Failed: PAddr 0x%llX out of RAM bounds (Size %zu)\n\r", 
               p_offset, ram->allocated_size);
        return EPSILON_STATUS_EXCEPTIONUNHANDLED; 
    }

    u8* dest_ptr = (u8*)(ram->allocated_base + p_offset);

    memcpy(dest_ptr, src, bytes);

    memdbg("Wrote %zu bytes to VAddr 0x%llX (PAddr 0x%llX)\n\r", bytes, v_addr, p_offset);
    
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
