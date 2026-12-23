/*
 * temporary.c - temporary files
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <errno.h>
#include <string.h>
#include "crt.h"
#include "file.h"

#define READ_INFORMATION 5	/* OSFILE */

static int last_number;
static char last_name[L_tmpnam];

static void make_name(char *name, int number)
{
	sprintf(name, "TMP%04d", number);	/* 7 characters, for a DFS disc */
}

/* The name is of no file in the current directory. It gives NULL if there are too many, or no disc. */
char *tmpnam(char *name)
{
	if (name == NULL)
	{
		name = last_name;
	}
	while (last_number < TMP_MAX)
	{
		mos_file block;
		int a = READ_INFORMATION;
		memset(&block, 0, sizeof(block));
		make_name(name, ++last_number);
		if (mos->osfile(&a, name, &block) != NULL)
		{
			break;
		}
		if (a == 0)
		{
			return name;
		}
	}
	errno = EIO;
	return NULL;
}

static void delete_file(FILE *file)
{
	char name[L_tmpnam];
	make_name(name, file->number);
	remove(name);
}

FILE *tmpfile(void)
{
	char name[L_tmpnam];
	FILE *file = tmpnam(name) == NULL ? NULL : fopen(name, "w+");
	if (file != NULL)
	{
		file->number = last_number;
		file->closed = delete_file;
	}
	return file;
}
