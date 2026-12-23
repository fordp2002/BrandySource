/*
 * mosapi.h - the CoPro ROM's interface to programs
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * A program is entered as entry(api), with a pointer to the table below. Every call that can
 * fail returns NULL if it worked, or a pointer to the host's error. The error stays valid until
 * the next failing call.
 *
 * DRAFT: the table's contents are not settled.
 */

#ifndef MOSAPI_H
#define MOSAPI_H

typedef struct
{
	unsigned char number;
	char message[255];
} mos_error;

/* What a program has at its execution address, which its file's directory entry gives, as it does
   the load address. The first word is a branch to the program's start. The ROM refuses to enter
   anything without the magic number, because the host may send a language written for another
   processor. */
#define PROGRAM_MAGIC 0x72506F43	/* "CoPr" */

typedef struct
{
	unsigned int branch;
	unsigned int magic;
	unsigned int api_version;	/* The version of this interface the program needs */
	unsigned int machine;	/* What it was compiled for, as in the table below */
	unsigned int abi;
} program_header;

/* Kinds of CPU, with ELF's numbers for them, and calling conventions */
#define MACHINE_68000 4
#define MACHINE_ARM 40
#define MACHINE_X86_64 62
#define MACHINE_32000 97
#define MACHINE_ARM64 183
#define MACHINE_RISCV 243
#define ABI_STANDARD 0	/* The usual one for the CPU. For an ARM, 32-bit and with a VFP */
#define ABI_APCS_26 1	/* 26-bit ARM */
#define ABI_X32 2	/* x86-64 with 32-bit addresses */
#define ABI_THUMB 3	/* An ARM that has only Thumb code, without floating point registers */

/* OSFILE's control block. The host gets 16 bytes, each value low byte first. */
typedef struct
{
	unsigned int load;
	unsigned int exec;
	unsigned int start;	/* On return, the file's length */
	unsigned int end;	/* On return, the file's attributes */
} mos_file;

/* OSGBPB's control block */
typedef struct
{
	unsigned char handle;
	unsigned int address;
	unsigned int count;
	unsigned int pointer;
} mos_gbpb;

/* What a CPU has besides its plain instructions: bits in features */
#define FEATURE_FPU 1
#define FEATURE_MMU 2
#define FEATURE_CACHE 4	/* Which may hold old instructions, so new_code matters */

#define DIVISION_BY_ZERO 18	/* The number of that exception, BASIC's for the error */
#define CPU_EXCEPTION 255	/* The number of the CPU's others */

#define MOS_API_VERSION 3

typedef struct
{
	unsigned int version;
	unsigned int size;	/* Of this table, in bytes */
	unsigned int memory_limit;	/* The first address a program may not use */
	const char *command_line;	/* The command that started the program, ended by CR */
	volatile unsigned char *escape_flag;	/* Not 0 while an Escape waits to be acknowledged */
	void (*exit)(void);
	void (*oswrch)(int c);
	/* *c is the character; *escape is 1 if Escape was pressed instead */
	const mos_error *(*osrdch)(int *c, int *escape);
	const mos_error *(*oscli)(const char *command);
	/* x, y and carry are updated. y and carry change only for a of 128 or more. */
	const mos_error *(*osbyte)(int a, int *x, int *y, int *carry);
	/* Not for OSWORD 0, which is read_line */
	const mos_error *(*osword)(int a, void *block, int send_length, int receive_length);
	/* The line is ended by CR, which *length does not count */
	const mos_error *(*read_line)(char *buffer, int max_length, int min_char, int max_char, int *length, int *escape);
	const mos_error *(*osfile)(int *a, const char *name, mos_file *block);
	const mos_error *(*osargs)(int *a, int handle, unsigned int *value);
	const mos_error *(*osbget)(int handle, int *byte, int *eof);
	const mos_error *(*osbput)(int handle, int byte);
	const mos_error *(*osgbpb)(int a, mos_gbpb *block, int *eof);
	/* With mode 0, name is ignored and handle is closed; otherwise handle is set */
	const mos_error *(*osfind)(int mode, const char *name, int *handle);
	/* From version 2 */
	unsigned int memory_start;	/* The first address a program may use */
	unsigned int machine;
	unsigned int abi;
	/* From version 3 */
	unsigned int cpu;	/* The exact one: 2 for an ARM2, 6 to 8 for the Pis' ARMv6 to ARMv8, and 33 for a Cortex-M33; 68000, 68010 and so on; 32016; 64 for an x86-64 */
	unsigned int features;
	/* To be called after writing instructions to memory, and before running them */
	void (*new_code)(void *address, unsigned int length);
	/* When an instruction cannot be obeyed, handler is called with a description, on the ROM's stack.
	   If it returns, or is NULL, the ROM prints that and ends the program. It is also called if the host is late
	   with an error, after the call that caused it has returned, which can be so on PiTubeDirect. */
	void (*on_exception)(void (*handler)(const mos_error *error));
} mos_api;

#endif
