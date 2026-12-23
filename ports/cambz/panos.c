/*
 * panos.c - what CambZ needs of Panos, the 32016 Second Processor's operating system, from the CoPro ROM's calls
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 *
 * CambZ is Robert Smallshire's Z-machine interpreter. Its source is compiled as it is, for any of our
 * co-processors. The procedures here have Panos's names and arguments, which are those of CambZ's calls.
 */

#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mosapi.h"

#define SAVE_FILE 0	/* OSFILE */
#define READ_INFORMATION 5
#define LOAD_FILE 255
#define IS_A_FILE 1
#define READ_KEY 129	/* OSBYTE */
#define ESCAPE 27
#define LONGEST_NAME 255

extern const mos_api *mos;

struct information
{
	unsigned int load, exec, length, attributes;
};

struct binary_time
{
	unsigned int low, high;
};

/* Only its address matters */
static char raw_vdu;
#define RAW_VDU ((FILE *)&raw_vdu)

FILE *vdu_fopen(const char *name, const char *mode)
{
	return strcmp(name, "rawvdu:") == 0 ? RAW_VDU : fopen(name, mode);
}

int vdu_fclose(FILE *file)
{
	return file == RAW_VDU ? 0 : fclose(file);
}

int vdu_fflush(FILE *file)
{
	return file == RAW_VDU ? 0 : fflush(file);
}

int vdu_putc(int c, FILE *file)
{
	if (file != RAW_VDU)
	{
		return fputc(c, file);
	}
	mos->oswrch(c & 0xFF);
	return c & 0xFF;
}

int vdu_fputs(const char *text, FILE *file)
{
	while (*text != '\0')
	{
		if (vdu_putc(*text++, file) == EOF)
		{
			return EOF;
		}
	}
	return 0;
}

size_t vdu_fwrite(const void *data, size_t size, size_t count, FILE *file)
{
	const char *from = data;
	size_t n;
	if (file != RAW_VDU)
	{
		return fwrite(data, size, count, file);
	}
	for (n = 0; n < size * count; n++)
	{
		mos->oswrch(from[n] & 0xFF);
	}
	return count;
}

int getchar(void)
{
	int c, escape;
	if (mos->osrdch(&c, &escape) != NULL || escape)
	{
		return EOF;
	}
	c = c == '\r' ? '\n' : c;
	putchar(c);
	return c;
}

/* Only for what has just been read */
int ungetc(int c, FILE *file)
{
	return c == EOF || fseek(file, -1, SEEK_CUR) != 0 ? EOF : c;
}

/* Panos keeps the file "name-type" as "name" in the directory "_type". This makes that name, ended by a carriage
   return, as the BBC wants it. A name without a type is the BBC's own. */
static int host_name(char *result, const char *name, int length)
{
	int leaf = 0;
	int type = -1;
	int n;
	if (length > LONGEST_NAME - 3)
	{
		return 0;
	}
	for (n = 0; n < length; n++)
	{
		if (name[n] == '.' || name[n] == ':')
		{
			leaf = n + 1;
			type = -1;
		}
		else if (name[n] == '-' && n > leaf)
		{
			type = n;
		}
	}
	if (type < 0)
	{
		sprintf(result, "%.*s\r", length, name);
	}
	else
	{
		sprintf(result, "%.*s_%.*s.%.*s\r", leaf, name, length - type - 1, name + type + 1, type - leaf, name + leaf);
	}
	return 1;
}

/* Each gives a negative number for an error */

int GetFileInformation(struct information *information, struct binary_time *date, const char *name, int length)
{
	char file[LONGEST_NAME + 1];
	mos_file block;
	int action = READ_INFORMATION;
	memset(&block, 0, sizeof block);
	if (!host_name(file, name, length) || mos->osfile(&action, file, &block) != NULL || action != IS_A_FILE)
	{
		return -1;
	}
	information->load = block.load;
	information->exec = block.exec;
	information->length = block.start;
	information->attributes = block.end;
	date->low = 0;
	date->high = 0;
	return 0;
}

int LoadFile(const char *name, int length, unsigned int most, char *to)
{
	char file[LONGEST_NAME + 1];
	struct information information;
	struct binary_time date;
	mos_file block;
	int action = LOAD_FILE;
	if (GetFileInformation(&information, &date, name, length) < 0 || information.length > most)
	{
		return -1;
	}
	host_name(file, name, length);
	memset(&block, 0, sizeof block);
	block.load = (unsigned int)to;	/* And an execution address of 0, to use it */
	return mos->osfile(&action, file, &block) != NULL ? -1 : 0;
}

/* Makes the directory that a file is to be in, and says whether it could */
static int make_directory(const char *file)
{
	char command[LONGEST_NAME + 6];
	const char *end = strrchr(file, '.');
	if (end == NULL)
	{
		return 0;
	}
	sprintf(command, "CDIR %.*s\r", (int)(end - file), file);
	return mos->oscli(command) == NULL;
}

int SaveFile(const char *name, int length, unsigned int size, const char *from)
{
	char file[LONGEST_NAME + 1];
	mos_file block;
	int action = SAVE_FILE;
	if (!host_name(file, name, length))
	{
		return -1;
	}
	block.load = 0;
	block.exec = 0;
	block.start = (unsigned int)from;
	block.end = (unsigned int)from + size;
	if (mos->osfile(&action, file, &block) == NULL)
	{
		return 0;
	}
	/* Perhaps the directory for the type is not there yet */
	if (!make_directory(file))
	{
		return -1;
	}
	action = SAVE_FILE;
	block.load = 0;
	block.exec = 0;
	block.start = (unsigned int)from;
	block.end = (unsigned int)from + size;
	return mos->osfile(&action, file, &block) != NULL ? -1 : 0;
}

/* CambZ takes the carry flag from OSBYTE 129 to mean Escape. The MOS also sets it when the time runs out, with 255
   in Y. */
int OSByte(unsigned int *x_result, unsigned int *y_result, int *carry_result, int a, int x, int y)
{
	int carry = 0;
	const mos_error *error = mos->osbyte(a, &x, &y, &carry);
	*x_result = x;
	*y_result = y;
	*carry_result = a == READ_KEY ? y == ESCAPE : carry;
	return error != NULL ? -1 : 0;
}

/* In hundredths of a second */
int BinaryTime(struct binary_time *now)
{
	now->low = clock();
	now->high = 0;
	return 0;
}
