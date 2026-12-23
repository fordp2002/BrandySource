/*
 * words.c - taking strings apart
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

#include <string.h>

/* How many characters at the start of s are all in set, or with wanted = 0, are all not in it */
static size_t span(const char *s, const char *set, int wanted)
{
	size_t length = 0;
	while (s[length] != '\0' && (strchr(set, s[length]) != NULL) == wanted)
	{
		length++;
	}
	return length;
}

size_t strspn(const char *s, const char *set)
{
	return span(s, set, 1);
}

size_t strcspn(const char *s, const char *set)
{
	return span(s, set, 0);
}

char *strtok(char *s, const char *separators)
{
	static char *rest;
	char *end;
	if (s == NULL)
	{
		s = rest;
	}
	if (s == NULL)
	{
		return NULL;
	}
	s += strspn(s, separators);
	if (*s == '\0')
	{
		rest = NULL;
		return NULL;
	}
	end = s + strcspn(s, separators);
	rest = NULL;
	if (*end != '\0')
	{
		*end = '\0';
		rest = end + 1;
	}
	return s;
}

/* There is only the order of the characters' codes */
int strcoll(const char *a, const char *b)
{
	return strcmp(a, b);
}

size_t strxfrm(char *to, const char *from, size_t size)
{
	size_t length = strlen(from);
	if (size != 0)
	{
		size_t n = length < size ? length : size - 1;
		memcpy(to, from, n);
		to[n] = '\0';
	}
	return length;
}
