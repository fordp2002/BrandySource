/*
 * stdlib.c - memory, conversions, sorting and leaving the program
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include "crt.h"

int errno;

/*
 * The heap is a run of blocks, each with a header, up to the end block, whose size is 0. A free
 * block that follows a free block is joined to it when a search passes them.
 */
typedef struct
{
	size_t size;	/* Of the whole block, in bytes, plus 1 if it is in use */
	size_t check;	/* So that free() can refuse what is not a block, and to keep 8-byte steps */
} header;

#define IN_USE 1
#define CHECK 0x48656170
#define SMALLEST (sizeof(header) + 8)

static header *heap;

void heap_start(void *start, void *end)
{
	size_t first = ((size_t)start + 7) & ~7;
	size_t last = ((size_t)end & ~7) - sizeof(header);
	heap = (header *)first;
	heap->size = last - first;
	heap->check = CHECK;
	heap = (header *)last;
	heap->size = 0;
	heap->check = CHECK;
	heap = (header *)first;
}

static header *next_block(header *block)
{
	return (header *)((char *)block + (block->size & ~IN_USE));
}

/* Joins all free blocks that follow this free one to it. */
static void join(header *block)
{
	header *next = next_block(block);
	while (next->size != 0 && (next->size & IN_USE) == 0)
	{
		block->size += next->size;
		next->check = 0;
		next = next_block(block);
	}
}

/* Cuts a block in use down to size, if what is left over can be a block. */
static void trim(header *block, size_t size)
{
	size_t old = block->size & ~IN_USE;
	if (old - size >= SMALLEST)
	{
		header *rest = (header *)((char *)block + size);
		rest->size = old - size;
		rest->check = CHECK;
		block->size = size | IN_USE;
	}
}

static size_t whole_size(size_t size)
{
	return ((size + 7) & ~7) + sizeof(header);
}

void *malloc(size_t size)
{
	header *block = heap;
	size_t wanted = whole_size(size);
	if (size == 0 || wanted < size)
	{
		return NULL;
	}
	while (block->size != 0)
	{
		if ((block->size & IN_USE) == 0)
		{
			join(block);
			if (block->size >= wanted)
			{
				block->size |= IN_USE;
				trim(block, wanted);
				return block + 1;
			}
		}
		block = next_block(block);
	}
	errno = ENOMEM;
	return NULL;
}

size_t largest_free_block(void)
{
	header *block = heap;
	size_t largest = sizeof(header);
	while (block->size != 0)
	{
		if ((block->size & IN_USE) == 0)
		{
			join(block);
			if (block->size > largest)
			{
				largest = block->size;
			}
		}
		block = next_block(block);
	}
	return largest - sizeof(header);
}

void free(void *p)
{
	if (p != NULL)
	{
		header *block = (header *)p - 1;
		if (block->check != CHECK || (block->size & IN_USE) == 0)
		{
			abort();
		}
		block->size &= ~IN_USE;
	}
}

void *calloc(size_t count, size_t size)
{
	size_t total = count * size;
	void *p;
	if (size != 0 && total / size != count)
	{
		return NULL;
	}
	p = malloc(total);
	if (p != NULL)
	{
		memset(p, 0, total);
	}
	return p;
}

void *realloc(void *p, size_t size)
{
	header *block = (header *)p - 1;
	size_t wanted = whole_size(size);
	size_t old;
	void *copy;
	if (p == NULL)
	{
		return malloc(size);
	}
	if (size == 0)
	{
		free(p);
		return NULL;
	}
	old = (block->size & ~IN_USE) - sizeof(header);
	if (wanted >= size && wanted <= old + sizeof(header))
	{
		trim(block, wanted);
		return p;
	}
	copy = malloc(size);
	if (copy != NULL)
	{
		memcpy(copy, p, old);
		free(p);
	}
	return copy;
}

int abs(int n)
{
	return n < 0 ? -n : n;
}

static int digit_value(int c)
{
	if (isdigit(c))
	{
		return c - '0';
	}
	return isalpha(c) ? tolower(c) - 'a' + 10 : 99;
}

/* Reads a number's digits. *overflow is set if they do not fit in 64 bits. */
static unsigned long long read_digits(const char *s, char **end, int base, int *negative, int *overflow)
{
	const unsigned char *p = (const unsigned char *)s;
	unsigned long long value = 0;
	int any = 0;
	*negative = 0;
	*overflow = 0;
	while (isspace(*p))
	{
		p++;
	}
	if (*p == '-' || *p == '+')
	{
		*negative = *p == '-';
		p++;
	}
	if ((base == 0 || base == 16) && p[0] == '0' && tolower(p[1]) == 'x' && isxdigit(p[2]))
	{
		p += 2;
		base = 16;
	}
	else if (base == 0)
	{
		base = p[0] == '0' ? 8 : 10;
	}
	while (digit_value(*p) < base)
	{
		unsigned long long low = (value & 0xFFFFFFFF) * base + digit_value(*p);
		unsigned long long high = (value >> 32) * base + (low >> 32);
		if ((high >> 32) != 0)
		{
			*overflow = 1;
		}
		value = (high << 32) | (low & 0xFFFFFFFF);
		any = 1;
		p++;
	}
	if (end != NULL)
	{
		*end = (char *)(any ? (const char *)p : s);
	}
	return value;
}

unsigned long long strtoull(const char *s, char **end, int base)
{
	int negative;
	int overflow;
	unsigned long long value = read_digits(s, end, base, &negative, &overflow);
	if (overflow)
	{
		errno = ERANGE;
		return ~0ULL;
	}
	return negative ? -value : value;
}

long long strtoll(const char *s, char **end, int base)
{
	int negative;
	int overflow;
	unsigned long long value = read_digits(s, end, base, &negative, &overflow);
	unsigned long long limit = 0x7FFFFFFFFFFFFFFFULL + negative;
	if (overflow || value > limit)
	{
		errno = ERANGE;
		value = limit;
	}
	return negative ? -value : value;
}

unsigned long strtoul(const char *s, char **end, int base)
{
	int negative;
	int overflow;
	unsigned long long value = read_digits(s, end, base, &negative, &overflow);
	if (overflow || value > 0xFFFFFFFFULL)
	{
		errno = ERANGE;
		return 0xFFFFFFFFUL;
	}
	return negative ? -(unsigned long)value : (unsigned long)value;
}

long strtol(const char *s, char **end, int base)
{
	long long value = strtoll(s, end, base);
	if (value > 0x7FFFFFFFLL)
	{
		errno = ERANGE;
		return 0x7FFFFFFF;
	}
	if (value < -0x80000000LL)
	{
		errno = ERANGE;
		return -0x7FFFFFFF - 1;
	}
	return value;
}

int atoi(const char *s)
{
	return strtol(s, NULL, 10);
}

static void swap(char *a, char *b, size_t size)
{
	while (size-- != 0)
	{
		char c = *a;
		*a++ = *b;
		*b++ = c;
	}
}

static void sift(char *base, size_t root, size_t count, size_t size, int (*compare)(const void *, const void *))
{
	for (;;)
	{
		size_t child = 2 * root + 1;
		if (child >= count)
		{
			return;
		}
		if (child + 1 < count && compare(base + child * size, base + (child + 1) * size) < 0)
		{
			child++;
		}
		if (compare(base + root * size, base + child * size) >= 0)
		{
			return;
		}
		swap(base + root * size, base + child * size, size);
		root = child;
	}
}

/* A heap sort, which needs no stack and has no bad cases */
void qsort(void *array, size_t count, size_t size, int (*compare)(const void *, const void *))
{
	char *base = array;
	size_t n;
	for (n = count / 2; n-- != 0; )
	{
		sift(base, n, count, size, compare);
	}
	for (n = count; n > 1; )
	{
		n--;
		swap(base, base + n * size, size);
		sift(base, 0, n, size, compare);
	}
}

static unsigned int random_state = 1;

int rand(void)
{
	random_state = random_state * 1103515245 + 12345;
	return (random_state >> 16) & RAND_MAX;
}

void srand(unsigned int seed)
{
	random_state = seed;
}
