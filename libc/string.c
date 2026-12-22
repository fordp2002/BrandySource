/*
 * string.c - strings, blocks of memory and character classes
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include <stddef.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>

#define WORD_BITS 3

/* On the ARM2 a word must be on a word boundary. */
#define ALIGNED(p) (((size_t)(p) & WORD_BITS) == 0)

void *memcpy(void *to, const void *from, size_t n)
{
	unsigned char *t = to;
	const unsigned char *f = from;
	if (n >= 16 && ALIGNED((size_t)to ^ (size_t)from))
	{
		unsigned int *tw;
		const unsigned int *fw;
		while (!ALIGNED(t))
		{
			*t++ = *f++;
			n--;
		}
		tw = (unsigned int *)t;
		fw = (const unsigned int *)f;
		while (n >= 16)
		{
			tw[0] = fw[0];
			tw[1] = fw[1];
			tw[2] = fw[2];
			tw[3] = fw[3];
			tw += 4;
			fw += 4;
			n -= 16;
		}
		t = (unsigned char *)tw;
		f = (const unsigned char *)fw;
	}
	while (n-- != 0)
	{
		*t++ = *f++;
	}
	return to;
}

void *memmove(void *to, const void *from, size_t n)
{
	unsigned char *t = to;
	const unsigned char *f = from;
	if (t <= f || t >= f + n)
	{
		/* memcpy() goes upwards, so it is safe if the destination is the lower. */
		return memcpy(to, from, n);
	}
	t += n;
	f += n;
	if (n >= 16 && ALIGNED((size_t)t ^ (size_t)f))
	{
		while (!ALIGNED(t))
		{
			*--t = *--f;
			n--;
		}
		while (n >= 4)
		{
			t -= 4;
			f -= 4;
			*(unsigned int *)t = *(const unsigned int *)f;
			n -= 4;
		}
	}
	while (n-- != 0)
	{
		*--t = *--f;
	}
	return to;
}

void *memset(void *s, int c, size_t n)
{
	unsigned char *p = s;
	if (n >= 16)
	{
		unsigned int word = (unsigned char)c;
		word |= word << 8;
		word |= word << 16;
		while (!ALIGNED(p))
		{
			*p++ = c;
			n--;
		}
		while (n >= 16)
		{
			unsigned int *w = (unsigned int *)p;
			w[0] = word;
			w[1] = word;
			w[2] = word;
			w[3] = word;
			p += 16;
			n -= 16;
		}
	}
	while (n-- != 0)
	{
		*p++ = c;
	}
	return s;
}

int memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char *x = a;
	const unsigned char *y = b;
	while (n-- != 0)
	{
		if (*x != *y)
		{
			return *x - *y;
		}
		x++;
		y++;
	}
	return 0;
}

void *memchr(const void *s, int c, size_t n)
{
	const unsigned char *p = s;
	while (n-- != 0)
	{
		if (*p == (unsigned char)c)
		{
			return (void *)p;
		}
		p++;
	}
	return NULL;
}

size_t strlen(const char *s)
{
	const char *p = s;
	while (*p != '\0')
	{
		p++;
	}
	return p - s;
}

size_t strnlen(const char *s, size_t n)
{
	size_t length = 0;
	while (length < n && s[length] != '\0')
	{
		length++;
	}
	return length;
}

char *strcpy(char *to, const char *from)
{
	memcpy(to, from, strlen(from) + 1);
	return to;
}

char *strncpy(char *to, const char *from, size_t n)
{
	size_t length = strnlen(from, n);
	memcpy(to, from, length);
	memset(to + length, 0, n - length);
	return to;
}

char *strdup(const char *s)
{
	size_t size = strlen(s) + 1;
	char *copy = malloc(size);
	return copy == NULL ? NULL : memcpy(copy, s, size);
}

char *strcat(char *to, const char *from)
{
	strcpy(to + strlen(to), from);
	return to;
}

char *strncat(char *to, const char *from, size_t n)
{
	size_t length = strnlen(from, n);
	char *end = to + strlen(to);
	memcpy(end, from, length);
	end[length] = '\0';
	return to;
}

int strcmp(const char *a, const char *b)
{
	while (*a != '\0' && *a == *b)
	{
		a++;
		b++;
	}
	return *(const unsigned char *)a - *(const unsigned char *)b;
}

int strncmp(const char *a, const char *b, size_t n)
{
	while (n != 0 && *a != '\0' && *a == *b)
	{
		a++;
		b++;
		n--;
	}
	return n == 0 ? 0 : *(const unsigned char *)a - *(const unsigned char *)b;
}

int strncasecmp(const char *a, const char *b, size_t n)
{
	while (n != 0)
	{
		int x = tolower(*(const unsigned char *)a++);
		int y = tolower(*(const unsigned char *)b++);
		if (x != y || x == '\0')
		{
			return x - y;
		}
		n--;
	}
	return 0;
}

int strcasecmp(const char *a, const char *b)
{
	return strncasecmp(a, b, ~(size_t)0);
}

char *strchr(const char *s, int c)
{
	while (*s != (char)c)
	{
		if (*s == '\0')
		{
			return NULL;
		}
		s++;
	}
	return (char *)s;
}

char *strrchr(const char *s, int c)
{
	const char *p = s + strlen(s);
	while (*p != (char)c)
	{
		if (p == s)
		{
			return NULL;
		}
		p--;
	}
	return (char *)p;
}

/* The first character of s that is in wanted */
char *strpbrk(const char *s, const char *wanted)
{
	while (*s != '\0')
	{
		if (strchr(wanted, *s) != NULL)
		{
			return (char *)s;
		}
		s++;
	}
	return NULL;
}

char *strstr(const char *s, const char *wanted)
{
	size_t length = strlen(wanted);
	while (strncmp(s, wanted, length) != 0)
	{
		if (*s == '\0')
		{
			return NULL;
		}
		s++;
	}
	return (char *)s;
}

char *strerror(int number)
{
	switch (number)
	{
		case 0:
			{
				return "No error";
			}
		case ENOENT:
			{
				return "File not found";
			}
		case ENOMEM:
			{
				return "Not enough memory";
			}
		case EINVAL:
			{
				return "Bad argument";
			}
		case EDOM:
		case ERANGE:
			{
				return "Number out of range";
			}
		default:
			{
				return "Input or output error";
			}
	}
}

int islower(int c)
{
	return c >= 'a' && c <= 'z';
}

int isupper(int c)
{
	return c >= 'A' && c <= 'Z';
}

int isalpha(int c)
{
	return islower(c | 0x20);
}

int isdigit(int c)
{
	return c >= '0' && c <= '9';
}

int isalnum(int c)
{
	return isalpha(c) || isdigit(c);
}

int isxdigit(int c)
{
	return isdigit(c) || ((c | 0x20) >= 'a' && (c | 0x20) <= 'f');
}

int isspace(int c)
{
	return c == ' ' || (c >= '\t' && c <= '\r');
}

int iscntrl(int c)
{
	return (c >= 0 && c < ' ') || c == 0x7F;
}

int isprint(int c)
{
	return c >= ' ' && c < 0x7F;
}

int isgraph(int c)
{
	return c > ' ' && c < 0x7F;
}

int ispunct(int c)
{
	return isgraph(c) && !isalnum(c);
}

int tolower(int c)
{
	return isupper(c) ? c + 0x20 : c;
}

int toupper(int c)
{
	return islower(c) ? c - 0x20 : c;
}
