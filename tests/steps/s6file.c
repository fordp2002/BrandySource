/*
 * s6file.c - writes a file, reads it back and compares, then deletes it: S6FILE NAME [LENGTH]
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include <stdio.h>
#include <stdlib.h>

/* What belongs at a place in the file. Lost, doubled and swapped bytes all show. */
static int byte_at(int n)
{
	return (n * 31 + n / 256) & 0xFF;
}

int main(int argc, char *argv[])
{
	const char *name = argc > 1 ? argv[1] : "s6-dat";
	int length = argc > 2 ? atoi(argv[2]) : 1000;
	unsigned char *block = malloc(length + 1);
	FILE *file;
	int count;
	int n;
	if (block == NULL)
	{
		puts("There is not enough memory");
		return 1;
	}
	for (n = 0; n < length; n++)
	{
		block[n] = byte_at(n);
	}
	file = fopen(name, "wb");
	if (file == NULL || fwrite(block, 1, length, file) != (size_t)length || fclose(file) != 0)
	{
		perror(name);
		return 1;
	}
	for (n = 0; n <= length; n++)
	{
		block[n] = 0;
	}
	file = fopen(name, "rb");
	if (file == NULL)
	{
		perror(name);
		return 1;
	}
	count = fread(block, 1, length + 1, file);
	fclose(file);
	for (n = 0; n < count && n < length && block[n] == byte_at(n); n++)
	{
	}
	if (n == length && count == length)
	{
		printf("All %d bytes are right\n", length);
	}
	else
	{
		printf("%d bytes came back of %d, and the first %d are right\n", count, length, n);
	}
	return remove(name) != 0;
}
