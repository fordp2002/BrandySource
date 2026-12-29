/*
 * panosapi.h - what Panos gives a program when it enters it
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * It begins with the same table as the ROM's, so a program need not know that it has Panos. If it wants to, size and
 * panos_magic say so.
 */

#ifndef PANOSAPI_H
#define PANOSAPI_H

#include "mosapi.h"

#define PANOS_MAGIC 0x6F6E6150	/* "Pano" */

/* A procedure of Panos. Its arguments are words in a row, and pointers are words too. */
typedef unsigned int (*panos_procedure)(const unsigned int *arguments);

typedef struct panos_api panos_api;

struct panos_api
{
	mos_api mos;
	unsigned int panos_magic;
	/* By Acorn's name, such as "BinaryTime", or "XBinaryTime" for the one that ends the program if it fails. Gives NULL
	   if there is none. */
	panos_procedure (*find_procedure)(const char *name);
};

/* tools/make_relocatable.py puts this at the end of a program's file, after two tables of what depends on its address */
#define RELOCATION_MAGIC 0x636F6C52	/* "Rloc" */

typedef struct relocation_footer relocation_footer;

struct relocation_footer
{
	unsigned int table;	/* Where the tables are in the file, and also the length of the program itself */
	unsigned int table_length;	/* Of both */
	unsigned int base;	/* The address that the program was linked for */
	unsigned int magic;
};

/* A table has a byte for each place, which is how far it is from the one before. There the address is a word. In the first
   table those have the CPU's own order of bytes. In the second they have the other: a 32016 has them in its instructions. */
#define RELOCATION_END 0
#define RELOCATION_FAR 255	/* Move on by 254, with nothing to change there */

#endif
