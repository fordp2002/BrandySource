/*
 * stdio.h - files and formatted output
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#ifndef COPRO_STDIO_H
#define COPRO_STDIO_H

#include <stddef.h>
#include <stdarg.h>

#define EOF (-1)
#define BUFSIZ 256
#define FILENAME_MAX 256
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2
#define FOPEN_MAX 8
#define L_tmpnam 8
#define TMP_MAX 9999

typedef struct copro_file FILE;
typedef long fpos_t;

extern FILE copro_keyboard;
extern FILE copro_screen;
extern FILE copro_errors;	/* Also the screen */
#define stdin (&copro_keyboard)
#define stdout (&copro_screen)
#define stderr (&copro_errors)

void clearerr(FILE *file);
int fclose(FILE *file);
int feof(FILE *file);
int ferror(FILE *file);
int fflush(FILE *file);
int fgetc(FILE *file);
#define getc(file) fgetc(file)
int fgetpos(FILE *file, fpos_t *position);
char *fgets(char *buffer, int size, FILE *file);
FILE *fopen(const char *name, const char *mode);
int fputc(int c, FILE *file);
#define putc(c, file) fputc((c), (file))
int fputs(const char *s, FILE *file);
size_t fread(void *buffer, size_t size, size_t count, FILE *file);
FILE *freopen(const char *name, const char *mode, FILE *file);
int fseek(FILE *file, long offset, int from);
int fsetpos(FILE *file, const fpos_t *position);
long ftell(FILE *file);
size_t fwrite(const void *buffer, size_t size, size_t count, FILE *file);
int getchar(void);
void perror(const char *s);
int putchar(int c);
int puts(const char *s);
int remove(const char *name);
int rename(const char *old, const char *new_name);
void rewind(FILE *file);
void setbuf(FILE *file, char *buffer);
int setvbuf(FILE *file, char *buffer, int how, size_t size);
FILE *tmpfile(void);
char *tmpnam(char *name);
int ungetc(int c, FILE *file);
int printf(const char *format, ...);
int fprintf(FILE *file, const char *format, ...);
int sprintf(char *buffer, const char *format, ...);
int snprintf(char *buffer, size_t size, const char *format, ...);
int vfprintf(FILE *file, const char *format, va_list arguments);
int vprintf(const char *format, va_list arguments);
int vsprintf(char *buffer, const char *format, va_list arguments);
int vsnprintf(char *buffer, size_t size, const char *format, va_list arguments);
int scanf(const char *format, ...);
int fscanf(FILE *file, const char *format, ...);
int sscanf(const char *text, const char *format, ...);
int vfscanf(FILE *file, const char *format, va_list arguments);
int vscanf(const char *format, va_list arguments);
int vsscanf(const char *text, const char *format, va_list arguments);

#endif
