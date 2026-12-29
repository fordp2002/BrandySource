/*
 * panos.c - calls Panos's procedures from C programs
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * panos.h says what the arguments are. Here they are all words, as Panos wants them, so that file is not included.
 */

#include <stddef.h>
#include "panosapi.h"

#define PANOS_MISSING (-1)

extern const mos_api *mos;

int panos_is_here(void)
{
	return mos->size >= sizeof(panos_api) && ((const panos_api *)mos)->panos_magic == PANOS_MAGIC;
}

/* The procedure is looked for only the first time */
static int call(panos_procedure *procedure, const char *name, const unsigned int *arguments)
{
	if (*procedure == NULL && panos_is_here())
	{
		*procedure = ((const panos_api *)mos)->find_procedure(name);
	}
	return *procedure != NULL ? (int)(*procedure)(arguments) : PANOS_MISSING;
}

/* These make a procedure with so many arguments */

#define CALL_1(name) \
	int name(unsigned int a) \
	{ \
		static panos_procedure procedure; \
		unsigned int arguments[1]; \
		arguments[0] = a; \
		return call(&procedure, #name, arguments); \
	}

#define CALL_2(name) \
	int name(unsigned int a, unsigned int b) \
	{ \
		static panos_procedure procedure; \
		unsigned int arguments[2]; \
		arguments[0] = a; \
		arguments[1] = b; \
		return call(&procedure, #name, arguments); \
	}

#define CALL_3(name) \
	int name(unsigned int a, unsigned int b, unsigned int c) \
	{ \
		static panos_procedure procedure; \
		unsigned int arguments[3]; \
		arguments[0] = a; \
		arguments[1] = b; \
		arguments[2] = c; \
		return call(&procedure, #name, arguments); \
	}

#define CALL_4(name) \
	int name(unsigned int a, unsigned int b, unsigned int c, unsigned int d) \
	{ \
		static panos_procedure procedure; \
		unsigned int arguments[4]; \
		arguments[0] = a; \
		arguments[1] = b; \
		arguments[2] = c; \
		arguments[3] = d; \
		return call(&procedure, #name, arguments); \
	}

#define CALL_5(name) \
	int name(unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e) \
	{ \
		static panos_procedure procedure; \
		unsigned int arguments[5]; \
		arguments[0] = a; \
		arguments[1] = b; \
		arguments[2] = c; \
		arguments[3] = d; \
		arguments[4] = e; \
		return call(&procedure, #name, arguments); \
	}

#define CALL_6(name) \
	int name(unsigned int a, unsigned int b, unsigned int c, unsigned int d, unsigned int e, unsigned int f) \
	{ \
		static panos_procedure procedure; \
		unsigned int arguments[6]; \
		arguments[0] = a; \
		arguments[1] = b; \
		arguments[2] = c; \
		arguments[3] = d; \
		arguments[4] = e; \
		arguments[5] = f; \
		return call(&procedure, #name, arguments); \
	}

CALL_4(GetFileInformation)
CALL_4(XGetFileInformation)
CALL_4(SetFileInformation)
CALL_4(XSetFileInformation)
CALL_4(LoadFile)
CALL_4(XLoadFile)
CALL_4(SaveFile)
CALL_4(XSaveFile)
CALL_3(CreateFile)
CALL_3(XCreateFile)
CALL_2(DeleteFile)
CALL_2(XDeleteFile)
CALL_4(RenameFile)
CALL_4(XRenameFile)
CALL_2(CreateDirectory)
CALL_2(XCreateDirectory)
CALL_2(SetWorkingDirectory)
CALL_2(XSetWorkingDirectory)
CALL_2(OSWord)
CALL_2(XOSWord)
CALL_1(BinaryTime)
CALL_1(XBinaryTime)
CALL_1(SetBinaryTime)
CALL_1(XSetBinaryTime)
CALL_4(SetGlobalString)
CALL_4(XSetGlobalString)
CALL_2(DeleteGlobalString)
CALL_2(XDeleteGlobalString)
CALL_4(Invoke)
CALL_4(XInvoke)
CALL_2(InterpretString)
CALL_2(XInterpretString)
CALL_3(GetWorkingDirectory)
CALL_2(XGetWorkingDirectory)
CALL_6(OSByte)
CALL_5(XOSByte)
CALL_3(StandardTime)
CALL_2(XStandardTime)
CALL_5(GetGlobalString)
CALL_4(XGetGlobalString)

void Stop(int result)
{
	static panos_procedure procedure;
	unsigned int argument = result;
	(void)call(&procedure, "Stop", &argument);
	mos->exit();
}
