/*
 * panos.h - Panos's procedures, for C programs
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * They have Acorn's names and arguments. Each gives a negative number if it fails. There is another of each with an X in
 * front, which does not return if it fails: Panos reports the error and ends the program. Those that find the length of a
 * text return it, and are not given somewhere to put it. In the arguments a text is followed by its length. Without
 * Panos, all of them give PANOS_MISSING.
 */

#ifndef PANOS_LIBRARY_H
#define PANOS_LIBRARY_H

#define PANOS_MISSING (-1)

typedef struct panos_information panos_information;

struct panos_information
{
	unsigned int load, execute, length, attributes;
};

/* Hundredths of a second since the start of 1900 */
typedef struct panos_time panos_time;

struct panos_time
{
	unsigned int low, high;
};

/* 1 if the program was started by Panos */
int panos_is_here(void);

/* Files. GetFileInformation gives 1 for a file and 2 for a directory. */
int GetFileInformation(panos_information *information, panos_time *date, const char *name, int length);
int SetFileInformation(const char *name, int length, const panos_information *information, const panos_time *date);
int LoadFile(const char *name, int length, unsigned int size, void *to);
int SaveFile(const char *name, int length, unsigned int size, const void *from);
int CreateFile(const char *name, int length, unsigned int size);
int DeleteFile(const char *name, int length);
int RenameFile(const char *old_name, int old_length, const char *new_name, int new_length);
int CreateDirectory(const char *name, int length);
int SetWorkingDirectory(const char *name, int length);
int GetWorkingDirectory(char *name, int size, int *length);

/* The BBC's calls */
int OSByte(unsigned int *x_after, unsigned int *y_after, unsigned int *carry, int a, int x, int y);
int OSWord(int a, void *block);

/* Time */
int BinaryTime(panos_time *now);
int SetBinaryTime(const panos_time *now);
int StandardTime(char *text, int size, int *length);

/* Global strings */
int SetGlobalString(const char *name, int length, const char *value, int value_length);
int GetGlobalString(char *value, int size, int *length, const char *name, int name_length);
int DeleteGlobalString(const char *name, int length);

/* Other programs. Invoke gives what the program ended with, and InterpretString obeys a line as Panos's prompt does. */
int Invoke(const char *name, int length, const char *arguments, int arguments_length);
int InterpretString(const char *line, int length);
void Stop(int result);

/* Those that do not return if they fail */
int XGetFileInformation(panos_information *information, panos_time *date, const char *name, int length);
int XSetFileInformation(const char *name, int length, const panos_information *information, const panos_time *date);
int XLoadFile(const char *name, int length, unsigned int size, void *to);
int XSaveFile(const char *name, int length, unsigned int size, const void *from);
int XCreateFile(const char *name, int length, unsigned int size);
int XDeleteFile(const char *name, int length);
int XRenameFile(const char *old_name, int old_length, const char *new_name, int new_length);
int XCreateDirectory(const char *name, int length);
int XSetWorkingDirectory(const char *name, int length);
int XGetWorkingDirectory(char *name, int size);
int XOSByte(unsigned int *x_after, unsigned int *y_after, int a, int x, int y);	/* Gives the carry */
int XOSWord(int a, void *block);
int XBinaryTime(panos_time *now);
int XSetBinaryTime(const panos_time *now);
int XStandardTime(char *text, int size);
int XSetGlobalString(const char *name, int length, const char *value, int value_length);
int XGetGlobalString(char *value, int size, const char *name, int name_length);
int XDeleteGlobalString(const char *name, int length);
int XInvoke(const char *name, int length, const char *arguments, int arguments_length);
int XInterpretString(const char *line, int length);

#endif
