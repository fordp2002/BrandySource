/*
 * stdio.c - files, by way of the host's filing system
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * Data moves in blocks, by OSGBPB. The buffer holds either data read ahead of the program or
 * data not yet written, as 'writing' says.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "crt.h"
#include "file.h"

#define OPEN_READ 0x40
#define OPEN_WRITE 0x80
#define OPEN_UPDATE 0xC0
#define WRITE_AT_POINTER 2
#define READ_AT_POINTER 4
#define DELETE 6

FILE copro_screen;
FILE copro_errors;

static FILE *open_files;

static int check(FILE *file, const mos_error *error)
{
	if (error != NULL)
	{
		errno = EIO;
		file->error = 1;
		return EOF;
	}
	return 0;
}

/* Moves up to length bytes, and returns how many. */
static int transfer(FILE *file, int call, void *data, int length)
{
	mos_gbpb block;
	int eof;
	block.handle = file->handle;
	block.address = (unsigned int)data;
	block.count = length;
	block.pointer = 0;
	if (check(file, mos->osgbpb(call, &block, &eof)) != 0)
	{
		return 0;
	}
	return length - block.count;
}

int fflush(FILE *file)
{
	int result = 0;
	if (file == NULL)
	{
		for (file = open_files; file != NULL; file = file->next)
		{
			result |= fflush(file);
		}
		return result;
	}
	if (file->handle != 0 && file->writing && file->position != 0)
	{
		if (transfer(file, WRITE_AT_POINTER, file->buffer, file->position) != file->position)
		{
			file->error = 1;
			result = EOF;
		}
		file->position = 0;
	}
	return result;
}

/* Finds where the program is in the file, which is not where the host is if data is buffered. */
long ftell(FILE *file)
{
	unsigned int where = 0;
	int a = 0;
	if (check(file, mos->osargs(&a, file->handle, &where)) != 0)
	{
		return -1;
	}
	return file->writing ? where + file->position : where - (file->length - file->position);
}

int fseek(FILE *file, long offset, int from)
{
	unsigned int where = offset;
	int a = 1;
	if (from == SEEK_CUR)
	{
		where += ftell(file);
	}
	if (fflush(file) != 0)
	{
		return EOF;
	}
	if (from == SEEK_END)
	{
		unsigned int extent = 0;
		int read_extent = 2;
		if (check(file, mos->osargs(&read_extent, file->handle, &extent)) != 0)
		{
			return EOF;
		}
		where += extent;
	}
	file->writing = 0;
	file->at_end = 0;
	file->position = 0;
	file->length = 0;
	return check(file, mos->osargs(&a, file->handle, &where));
}

void rewind(FILE *file)
{
	fseek(file, 0, SEEK_SET);
	file->error = 0;
}

/* Gives a handle, or 0 if the file cannot be opened. */
static int open_handle(const char *name, const char *mode)
{
	int update = strchr(mode, '+') != NULL;
	int handle = 0;
	int how = mode[0] == 'r' ? (update ? OPEN_UPDATE : OPEN_READ) : mode[0] == 'w' ? OPEN_WRITE : OPEN_UPDATE;
	const mos_error *error = mos->osfind(how, name, &handle);
	if (error == NULL && handle == 0 && mode[0] == 'a')
	{
		how = OPEN_WRITE;
		error = mos->osfind(how, name, &handle);
	}
	if (error == NULL && handle != 0 && how == OPEN_WRITE && update)
	{
		/* Now that it exists, open it for reading as well. */
		error = mos->osfind(0, NULL, &handle);
		if (error == NULL)
		{
			error = mos->osfind(OPEN_UPDATE, name, &handle);
		}
	}
	if (error != NULL || handle == 0)
	{
		errno = error != NULL ? EIO : ENOENT;
		return 0;
	}
	return handle;
}

int copro_open(FILE *file, const char *name, const char *mode)
{
	file->handle = open_handle(name, mode);
	if (file->handle == 0)
	{
		return EOF;
	}
	file->position = 0;
	file->length = 0;
	file->writing = 0;
	file->at_end = 0;
	file->error = 0;
	file->next = open_files;
	open_files = file;
	if (mode[0] == 'a')
	{
		fseek(file, 0, SEEK_END);
	}
	return 0;
}

FILE *fopen(const char *name, const char *mode)
{
	FILE *file = malloc(sizeof(FILE));
	if (file == NULL)
	{
		return NULL;
	}
	memset(file, 0, sizeof(FILE));
	file->from_heap = 1;
	if (copro_open(file, name, mode) != 0)
	{
		free(file);
		return NULL;
	}
	return file;
}

int copro_close(FILE *file)
{
	FILE **link = &open_files;
	int result = fflush(file);
	if (file->handle == 0)
	{
		return result;
	}
	if (mos->osfind(0, NULL, &file->handle) != NULL)
	{
		result = EOF;
	}
	while (*link != file)
	{
		link = &(*link)->next;
	}
	*link = file->next;
	file->handle = 0;
	file->position = 0;
	file->length = 0;
	file->writing = 0;
	if (file->closed != NULL)
	{
		file->closed(file);
		file->closed = NULL;
	}
	return result;
}

int fclose(FILE *file)
{
	int result = copro_close(file);
	if (file->from_heap)
	{
		free(file);
	}
	return result;
}

/* Called by exit() */
void close_files(void)
{
	while (open_files != NULL)
	{
		fclose(open_files);
	}
}

int feof(FILE *file)
{
	return file->at_end;
}

int ferror(FILE *file)
{
	return file->error;
}

static int fill(FILE *file)
{
	if (file->handle == 0)
	{
		return file->read_more != NULL ? file->read_more(file) : EOF;
	}
	if (fflush(file) != 0)
	{
		return EOF;
	}
	file->writing = 0;
	file->position = 0;
	file->length = transfer(file, READ_AT_POINTER, file->buffer, BUFSIZ);
	if (file->length == 0)
	{
		file->at_end = 1;
		return EOF;
	}
	return 0;
}

int fgetc(FILE *file)
{
	if ((file->writing || file->position == file->length) && fill(file) != 0)
	{
		return EOF;
	}
	return file->buffer[file->position++];
}

int fputc(int c, FILE *file)
{
	if (file->handle == 0)
	{
		if (c == '\n')
		{
			mos->oswrch('\r');
		}
		mos->oswrch(c & 0xFF);
		return c & 0xFF;
	}
	if (!file->writing)
	{
		if (file->position != file->length && fseek(file, 0, SEEK_CUR) != 0)
		{
			return EOF;
		}
		file->writing = 1;
		file->position = 0;
		file->length = 0;
	}
	if (file->position == BUFSIZ && fflush(file) != 0)
	{
		return EOF;
	}
	file->buffer[file->position++] = c;
	return c & 0xFF;
}

size_t fread(void *data, size_t size, size_t count, FILE *file)
{
	unsigned char *to = data;
	size_t wanted = size * count;
	size_t done = 0;
	while (done < wanted)
	{
		size_t n;
		if ((file->writing || file->position == file->length) && fill(file) != 0)
		{
			break;
		}
		n = file->length - file->position;
		if (n > wanted - done)
		{
			n = wanted - done;
		}
		memcpy(to + done, file->buffer + file->position, n);
		file->position += n;
		done += n;
	}
	return size == 0 ? 0 : done / size;
}

size_t fwrite(const void *data, size_t size, size_t count, FILE *file)
{
	const unsigned char *from = data;
	size_t wanted = size * count;
	size_t done = 0;
	while (done < wanted && fputc(from[done], file) != EOF)
	{
		done++;
	}
	return size == 0 ? 0 : done / size;
}

char *fgets(char *buffer, int size, FILE *file)
{
	int n = 0;
	int c = 0;
	while (n < size - 1 && c != '\n' && (c = fgetc(file)) != EOF)
	{
		buffer[n++] = c;
	}
	if (n == 0)
	{
		return NULL;
	}
	buffer[n] = '\0';
	return buffer;
}

int fputs(const char *s, FILE *file)
{
	while (*s != '\0')
	{
		if (fputc(*(const unsigned char *)s++, file) == EOF)
		{
			return EOF;
		}
	}
	return 0;
}

int putchar(int c)
{
	return fputc(c, stdout);
}

int puts(const char *s)
{
	fputs(s, stdout);
	return fputc('\n', stdout);
}

int remove(const char *name)
{
	mos_file block;
	int a = DELETE;
	memset(&block, 0, sizeof(block));
	if (mos->osfile(&a, name, &block) != NULL)
	{
		errno = EIO;
		return -1;
	}
	if (a == 0)
	{
		errno = ENOENT;
		return -1;
	}
	return 0;
}
