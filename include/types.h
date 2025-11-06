/*
 *    EPSILONv1 Types
 */

#ifndef TYPES_H
#define TYPES_H 1

typedef unsigned char u8;
typedef signed char   i8;

typedef unsigned short u16;
typedef signed short   i16;

typedef unsigned int   u32;
typedef signed int     i32;

typedef unsigned long long u64;
typedef signed long long   i64;

typedef unsigned long ulong;
typedef signed long   ilong;

typedef ulong epsilon_result_t;

/* emulator specific error codes, not passed by the processor itself */
typedef enum {
	EPSILON_STATUS_OK = 0,
	EPSILON_STATUS_EFAIL,
	EPSILON_STATUS_ENOMEM,
	EPSILON_STATUS_ENODEV,
	EPSILON_STATUS_ENOSYS,
	EPSILON_STATUS_INVALID_REGISTER = 0xFFFF0000,
	EPSILON_STATUS_ENODEVATTACHED = 0xFFFF0001,
	EPSILON_STATUS_EXCEPTIONUNHANDLED = 0xFFFF0002,
} epsilon_results_t;

#endif 	/* TYPES_H */
