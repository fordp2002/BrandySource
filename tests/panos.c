/*
 * panos.c - what tools/test_panos.py runs from Panos's prompt, to test programs there: tester-rif WHAT [TEXT]
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mosapi.h"
#include "panos.h"

#define TEXT(text) (text), (int)strlen(text)

extern const mos_api *mos;

static volatile int zero;
static int kept = 5;	/* Another copy of the program must have its own */
static int *kept_address = &kept;	/* Only right if the program has been relocated */

static void check(int right, const char *what)
{
	if (!right)
	{
		printf("%s is wrong\n", what);
		exit(1);
	}
}

/* The C library's files, by one of Panos's names */
static void test_files(const char *name)
{
	static char block[3000];
	static char copy[sizeof(block)];
	char renamed[40];
	FILE *file;
	int n;
	for (n = 0; n < (int)sizeof(block); n++)
	{
		block[n] = n * 7;
	}
	file = fopen(name, "wb");
	check(file != NULL, "fopen w");
	check(fwrite(block, 1, sizeof(block), file) == sizeof(block), "fwrite");
	check(fclose(file) == 0, "fclose");
	file = fopen(name, "rb");
	check(file != NULL, "fopen r");
	check(fseek(file, 0, SEEK_END) == 0 && ftell(file) == (long)sizeof(block), "the length");
	check(fseek(file, 1000, SEEK_SET) == 0 && fgetc(file) == (unsigned char)block[1000], "fseek");
	rewind(file);
	check(fread(copy, 1, sizeof(copy), file) == sizeof(copy) && memcmp(block, copy, sizeof(copy)) == 0, "fread");
	check(fgetc(file) == EOF && feof(file), "the end");
	fclose(file);
	file = fopen(name, "r+b");
	check(file != NULL, "fopen r+");
	check(fseek(file, 10, SEEK_SET) == 0 && fputc('!', file) == '!', "fputc");
	check(fseek(file, 9, SEEK_SET) == 0 && fgetc(file) == (unsigned char)block[9] && fgetc(file) == '!', "update");
	fclose(file);
	file = fopen(name, "ab");
	check(file != NULL && fputs("end", file) >= 0, "append");
	fclose(file);
	file = fopen(name, "rb");
	check(fread(copy, 1, 11, file) == 11 && copy[10] == '!', "what was put");
	check(fseek(file, -3, SEEK_END) == 0 && fgets(copy, 10, file) != NULL && strcmp(copy, "end") == 0, "the appended text");
	fclose(file);
	sprintf(renamed, "%s2", name);
	check(rename(name, renamed) == 0, "rename");
	check(fopen(name, "r") == NULL, "the old name");
	check(remove(renamed) == 0, "remove");
	check(fopen(renamed, "r") == NULL, "the removed file");
	puts("files are right");
}

/* Panos's own procedures */
static void test_procedures(void)
{
	panos_information information;
	panos_time now;
	panos_time date;
	char text[100];
	int length = 0;
	check(panos_is_here(), "panos_is_here");
	check(SaveFile(TEXT("mine-dat"), 5, "12345") >= 0, "SaveFile");
	check(GetFileInformation(&information, &date, TEXT("mine-dat")) == 1 && information.length == 5, "GetFileInformation");
	check(BinaryTime(&now) >= 0 && now.high == date.high && now.low - date.low < 6000, "BinaryTime");
	memset(text, 0, sizeof(text));
	check(LoadFile(TEXT("mine-dat"), sizeof(text), text) >= 0 && strcmp(text, "12345") == 0, "LoadFile");
	check(DeleteFile(TEXT("mine-dat")) >= 0 && LoadFile(TEXT("mine-dat"), sizeof(text), text) < 0, "DeleteFile");
	check(CreateDirectory(TEXT("made")) >= 0 && GetFileInformation(&information, &date, TEXT("made")) == 2, "CreateDirectory");
	check(DeleteFile(TEXT("made")) >= 0, "DeleteFile of a directory");
	check(SetGlobalString(TEXT("test$name"), TEXT("value")) >= 0, "SetGlobalString");
	check(GetGlobalString(text, sizeof(text), &length, TEXT("test$name")) >= 0 && length == 5 && memcmp(text, "value", 5) == 0,
		"GetGlobalString");
	check(XGetGlobalString(text, sizeof(text), TEXT("test$name")) == 5, "XGetGlobalString");
	check(DeleteGlobalString(TEXT("test$name")) >= 0, "DeleteGlobalString");
	check(GetGlobalString(text, sizeof(text), &length, TEXT("test$name")) < 0, "the deleted string");
	check(StandardTime(text, sizeof(text), &length) >= 0 && length > 10 && length < 40, "StandardTime");
	check(GetWorkingDirectory(text, sizeof(text), &length) >= 0 && length > 6 && memcmp(text, "adfs::", 6) == 0,
		"GetWorkingDirectory");
	puts("procedures are right");
}

/* Runs another copy of this program, which must not change this one */
static void test_nested(const char *what)
{
	FILE *file = fopen("open-txt", "w");
	int result;
	kept = 6;
	fputs("before ", file);
	result = Invoke(TEXT("tester"), TEXT(what));
	fputs("after", file);
	fclose(file);
	check(kept == 6, "kept");
	printf("Invoke gave %s %d\n", result < 0 ? "an error" : "no error", result);
}

/* An ARM does not stop at a division by zero, but an ARM2 does at an address above 64 MB, and a Pico 2
   where it has no memory. A real Pico 2 also stops at the division, but not the emulator. */
static int crash(void)
{
#ifdef __arm__
	return *(volatile int *)0x8000000;
#else
	return 100 / zero;
#endif
}

static void on_exception(const mos_error *error)
{
	printf("handled: %s\n", error->message);
	mos->exit();
}

int main(int argc, char *argv[])
{
	const char *what = argc > 1 ? argv[1] : "";
	const char *text = argc > 2 ? argv[2] : "";
	check(kept == 5 && kept_address == &kept, "the start");
	if (strcmp(what, "files") == 0)
	{
		test_files(text);
	}
	else if (strcmp(what, "procedures") == 0)
	{
		test_procedures();
	}
	else if (strcmp(what, "nested") == 0)
	{
		test_nested(text);
	}
	else if (strcmp(what, "missing") == 0)
	{
		printf("Panos is %shere, and DeleteFile gives %d\n", panos_is_here() ? "" : "not ", DeleteFile(TEXT("nothere")));
	}
	else if (strcmp(what, "x") == 0)
	{
		XDeleteFile(TEXT("nothere"));
		puts("XDeleteFile returned");
	}
	else if (strcmp(what, "crash") == 0)
	{
		printf("%d\n", crash());
	}
	else if (strcmp(what, "handled") == 0)
	{
		mos->on_exception(on_exception);
		printf("%d\n", crash());
	}
	else if (strcmp(what, "leave") == 0)
	{
		/* Panos closes the file, but knows nothing of what our library has not written yet */
		FILE *file = fopen("left-txt", "w");
		fputs("left", file);
		fflush(file);
		mos->exit();
	}
	else if (strcmp(what, "stop") == 0)
	{
		Stop(atoi(text));
		puts("Stop returned");
	}
	else if (strcmp(what, "full") == 0)
	{
		unsigned int size = 1 << 30;
		void *volatile block = malloc(size);	/* Or GCC leaves malloc out */
		while (size > 0 && block == NULL)
		{
			size /= 2;
			block = malloc(size);
		}
		printf("got %u KB\n", size / 1024);
	}
	else if (strcmp(what, "print") == 0)
	{
		int n;
		int x = 0;
		int y = 0;
		int carry = 0;
		for (n = 0; n < 5000 && *mos->escape_flag == 0; n++)
		{
			printf("This is line %d of a long text\n", n);
		}
		mos->osbyte(126, &x, &y, &carry);	/* Acknowledges Escape */
	}
	else if (strcmp(what, "loop") == 0)
	{
		puts("looping");
		while (getchar() != EOF)
		{
		}
		puts("over");
	}
	else
	{
		printf("%d:%s:%s\n", argc, what, text);
	}
	return 0;
}
