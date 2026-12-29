/*
 * programs.c - loads and runs programs compiled for this co-processor
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * Panos's Loader puts the file in its heap. Here the program is copied to a block of its own, with nearly all the
 * memory that is left, and its addresses are changed to suit. It is entered as the ROM would enter it, with a table that
 * has the ROM's calls. But those for files go to Panos, so that its names, store: and its other devices can be used.
 */

#include <stddef.h>
#include "port.h"
#include "library/panosapi.h"
#include "disc/filing.h"
#include "panos/bbc.h"
#include "panos/file.h"
#include "panos/handler_private.h"
#include "panos/io.h"
#include "panos/program_private.h"
#include "programs/link.h"

#define MOST_FILES 32
#define LONGEST_COMMAND 512
#define LONGEST_MESSAGE 200
#define ROOM_BELOW_STACK 0x2100	/* Panos's heap keeps nearly this much free there */
#define LEAST_RESERVE 0x8000	/* What Panos keeps for itself while a program runs */
#define ROOM_FOR_TWO 0x80000	/* With this much free it keeps a quarter, so that the program can run another */
#define LEAST_SPACE 0x10000	/* For a program's variables, heap and stack */
#define CLOSE 0	/* OSFIND */
#define OPEN_TO_READ 0x40
#define OPEN_TO_WRITE 0x80
#define READ_POINTER 0	/* OSARGS */
#define WRITE_POINTER 1
#define READ_EXTENT 2
#define WRITE_AT_POINTER 1	/* OSGBPB */
#define WRITE 2
#define READ_AT_POINTER 3
#define READ 4
#define MAKE_DIRECTORY 8	/* OSFILE */
#define FILE_NOT_FOUND 3	/* Panos's errors about files */
#define DIRECTORY_NOT_FOUND 9
#define BAD_HANDLE 222	/* The BBC's error, "Channel" */

/* The program that is running. If it runs another, this is kept until that ends. */
struct loaded
{
	address_t start;	/* 0 if there is none */
	uint32_t length;
	uint32_t base;	/* Where it was linked for */
	void (*on_exception)(const mos_error *error);
	stream_t files[MOST_FILES];	/* 0 for a handle that is not used */
	panos_api api;
	char command[LONGEST_COMMAND];
};

static struct loaded current;

/* ---- Errors ---- */

/* The BBC's form of one of Panos's errors. Programs expect it to last until the next. */
static const mos_error *to_host_error(result_t result)
{
	static mos_error error;
	char facility[20];
	char interface[20];
	uint32_t length = 0;
	uint32_t unused;
	if (result >= 0)
	{
		return NULL;
	}
	(void)Error_GetErrorMessage(facility, sizeof(facility), &unused, interface, sizeof(interface), &unused, error.message,
		LONGEST_MESSAGE, &length, result);
	error.message[length < LONGEST_MESSAGE ? length : LONGEST_MESSAGE] = '\0';
	error.number = (uint32_t)result & 0xFF;
	return &error;
}

static bool is_missing(result_t result)
{
	uint32_t facility = (uint32_t)result >> 12 & 0xFF;
	uint32_t code = (uint32_t)result & 0x1FF;
	return result < 0 && facility == FACILITY_FILE && (code == FILE_NOT_FOUND || code == DIRECTORY_NOT_FOUND);
}

/* ---- The calls for files ---- */

/* The BBC ends a text with a carriage return, and C with a zero */
static uint32_t length_of(const char *text)
{
	uint32_t length = 0;
	while (text[length] != '\0' && text[length] != '\r')
	{
		length++;
	}
	return length;
}

static stream_t find_stream(int handle)
{
	return handle > 0 && handle <= MOST_FILES ? current.files[handle - 1] : 0;
}

static const mos_error *bad_handle(void)
{
	static const mos_error error =
	{
		BAD_HANDLE, "Channel"
	};
	return &error;
}

static const mos_error *program_osfile(int *a, const char *name, mos_file *block)
{
	struct osfile_block panos_block;
	uint32_t length = length_of(name);
	result_t result;
	if (*a == MAKE_DIRECTORY)
	{
		return to_host_error(File_CreateDirectory(name, length));
	}
	panos_block.load = block->load;
	panos_block.execute = block->exec;
	panos_block.start = block->start;
	panos_block.end = block->end;
	result = BBC_OSFile(*a, name, length, &panos_block);
	if (is_missing(result))
	{
		*a = 0;
		return NULL;
	}
	if (result < 0)
	{
		return to_host_error(result);
	}
	*a = result;
	block->load = panos_block.load;
	block->exec = panos_block.execute;
	block->start = panos_block.start;
	block->end = panos_block.end;
	return NULL;
}

static const mos_error *program_osfind(int mode, const char *name, int *handle)
{
	result_t result;
	int n = 0;
	if (mode == CLOSE)
	{
		stream_t stream = find_stream(*handle);
		if (stream == 0)
		{
			return bad_handle();
		}
		current.files[*handle - 1] = 0;
		return to_host_error(IO_CloseStream(stream));
	}
	*handle = 0;
	while (n < MOST_FILES && current.files[n] != 0)
	{
		n++;
	}
	if (n == MOST_FILES)
	{
		return bad_handle();
	}
	if (mode == OPEN_TO_READ)
	{
		result = IO_FindInput(name, length_of(name));
	}
	else if (mode == OPEN_TO_WRITE)
	{
		result = IO_FindOutput(name, length_of(name));
	}
	else
	{
		result = IO_FindUpdate(name, length_of(name));
	}
	if (is_missing(result))
	{
		return NULL;
	}
	/* The number of a stream is an address, so it is negative only for an error */
	if (result < 0)
	{
		return to_host_error(result);
	}
	current.files[n] = result;
	*handle = n + 1;
	return NULL;
}

/* A stream cannot be used after it has been read to beyond its end, so this finds how much there is. A device that has
   no end, such as the keyboard, gives all that is asked for. */
static uint32_t limit_length(stream_t stream, uint32_t length)
{
	struct device_type type = {0};
	uint32_t left = 0;
	if (IO_StreamType(&type, stream) < 0 || (type.flags & TYPE_FILE) != TYPE_FILE || IO_BytesOutstanding(&left, stream) < 0)
	{
		return length;
	}
	return length < left ? length : left;
}

/* Going to the end of a file gives the error for that, but has worked */
static result_t set_pointer(stream_t stream, uint32_t pointer)
{
	result_t result = IO_SetFileOffset(stream, pointer);
	return result == PANOS_ERROR(FACILITY_IO, IO_END_OF_FILE) ? 0 : result;
}

static const mos_error *program_osgbpb(int a, mos_gbpb *block, int *eof)
{
	stream_t stream = find_stream(block->handle);
	uint32_t done = 0;
	result_t result = 0;
	*eof = 0;
	if (stream == 0 || a < WRITE_AT_POINTER || a > READ)
	{
		return bad_handle();
	}
	if (a == WRITE_AT_POINTER || a == READ_AT_POINTER)
	{
		result = set_pointer(stream, block->pointer);
	}
	if (result >= 0 && a <= WRITE)
	{
		result = IO_SBlockWrite(&done, stream, block->count, AT(block->address));
	}
	else if (result >= 0)
	{
		uint32_t length = limit_length(stream, block->count);
		if (length != 0)
		{
			result = IO_SBlockRead(&done, stream, length, AT(block->address));
		}
		if (result == PANOS_ERROR(FACILITY_IO, IO_END_OF_FILE))
		{
			result = 0;
		}
	}
	if (result < 0)
	{
		return to_host_error(result);
	}
	block->address += done;
	block->count -= done;
	*eof = block->count != 0;
	if (IO_GetFileOffset(&done, stream) >= 0)
	{
		block->pointer = done;
	}
	return NULL;
}

static const mos_error *program_osargs(int *a, int handle, unsigned int *value)
{
	stream_t stream = find_stream(handle);
	uint32_t offset = 0;
	uint32_t left = 0;
	result_t result = 0;
	if (handle == 0)
	{
		return mos->osargs(a, handle, value);	/* About the filing system */
	}
	if (stream == 0)
	{
		return bad_handle();
	}
	switch (*a)
	{
		case READ_POINTER:
			{
				result = IO_GetFileOffset(&offset, stream);
				*value = offset;
			}
			break;
		case WRITE_POINTER:
			{
				result = set_pointer(stream, *value);
			}
			break;
		case READ_EXTENT:
			{
				result = IO_GetFileOffset(&offset, stream);
				if (result >= 0)
				{
					result = IO_BytesOutstanding(&left, stream);
				}
				*value = offset + left;
			}
			break;
		default:
			{
				result = IO_SFlushOutput(stream);
			}
			break;
	}
	return to_host_error(result);
}

static const mos_error *program_osbget(int handle, int *byte, int *eof)
{
	stream_t stream = find_stream(handle);
	result_t result;
	if (stream == 0)
	{
		return bad_handle();
	}
	*eof = limit_length(stream, 1) == 0;
	if (*eof)
	{
		return NULL;
	}
	result = IO_SReadByte(stream);
	if (result < 0)
	{
		return to_host_error(result);
	}
	*byte = result;
	return NULL;
}

static const mos_error *program_osbput(int handle, int byte)
{
	stream_t stream = find_stream(handle);
	return stream == 0 ? bad_handle() : to_host_error(IO_SWriteByte(stream, byte & 0xFF));
}

/* Our C library's rename() is this command, and only Panos knows where its files are. The rest are for the BBC. */
static const mos_error *program_oscli(const char *command)
{
	static const char name[] = "RENAME ";
	const uint32_t length = sizeof(name) - 1;
	uint32_t whole = length_of(command);
	uint32_t space = length;
	if (whole <= length || !String_EqualNoCaseCC(command, length, name, length))
	{
		return mos->oscli(command);
	}
	while (space < whole && command[space] != ' ')
	{
		space++;
	}
	if (space == whole)
	{
		return mos->oscli(command);
	}
	return to_host_error(File_RenameFile(command + length, space - length, command + space + 1, whole - space - 1));
}

/* ---- Panos's procedures ---- */

/* These call a procedure of the program itself, or belong to one of its modules, which is not possible yet */
static bool is_left_out(const char *name)
{
	static const char *const names[] =
	{
		"AddDevice", "CallHandler", "ControlEventVariable", "DeclareConditionHandler", "DeclareData", "DeclareEventHandler",
		"DeclareProc", "RemoveEventHandler", "Signal"
	};
	uint32_t n;
	for (n = 0; n < sizeof(names) / sizeof(names[0]); n++)
	{
		if (String_EqualCS(name, String_LengthS(name), names[n]))
		{
			return true;
		}
	}
	return false;
}

static link_call_t find_in_file(const struct link_file *file, const char *name, bool signalling)
{
	uint32_t length = String_LengthS(name);
	uint32_t m;
	uint32_t n;
	for (m = 0; m < file->count; m++)
	{
		const struct link_module *module = &file->modules[m];
		for (n = 0; n < module->count; n++)
		{
			const struct link_procedure *procedure = &module->procedures[n];
			if (String_EqualCS(name, length, procedure->name))
			{
				return signalling ? procedure->signalling.call : procedure->plain.call;
			}
		}
	}
	return NULL;
}

static panos_procedure find_procedure(const char *name)
{
	static const struct link_file *const files[LINK_FILE_COUNT] =
	{
		&link_io, &link_file, &link_directory, &link_program, &link_store, &link_arguments, &link_time, &link_text, &link_system
	};
	link_call_t found = NULL;
	bool signalling = name[0] == 'X';
	uint32_t n;
	if (signalling)
	{
		name++;
	}
	for (n = 0; n < LINK_FILE_COUNT && found == NULL && !is_left_out(name); n++)
	{
		found = find_in_file(files[n], name, signalling);
	}
	return found;
}

/* ---- Exceptions ---- */

static void program_on_exception(void (*handler)(const mos_error *error))
{
	current.on_exception = handler;
}

/* As the ROM does, this tells the program's handler once. If it returns, or there is none, the program ends. */
void tell_program(const mos_error *error)
{
	void (*handler)(const mos_error *error) = current.on_exception;
	current.on_exception = NULL;
	if (current.start != 0 && handler != NULL)
	{
		handler(error);
	}
}

/* An address in a program is given as it is in the linker's map of it */
address_t address_in_program(address_t address)
{
	return address - current.start < current.length ? address - current.start + current.base : address;
}

/* ---- Loading ---- */

/* Panos asks before it takes a file for 32016 code, so this keeps all of them from that */
bool native_is_program(const void *file, uint32_t length)
{
	(void)file;
	(void)length;
	return true;
}

/* Adds to a word that has the CPU's own order of bytes, or the other */
static void add_to_word(uint8_t *at, uint32_t distance, bool swapped)
{
	uint8_t bytes[4];
	uint32_t word;
	uint32_t n;
	for (n = 0; n < sizeof(word); n++)
	{
		bytes[n] = at[swapped ? 3 - n : n];
	}
	bytes_copy((uint8_t *)&word, bytes, sizeof(word));
	word += distance;
	bytes_copy(bytes, (const uint8_t *)&word, sizeof(word));
	for (n = 0; n < sizeof(word); n++)
	{
		at[swapped ? 3 - n : n] = bytes[n];
	}
}

/* Finds the end of a file that tools/make_relocatable.py has made. Returns NULL if it is not one, or if it is for another
   CPU or needs more than the ROM has. */
static const relocation_footer *find_footer(const uint8_t *file, uint32_t length)
{
	const program_header *header = (const program_header *)file;
	const relocation_footer *footer = (const relocation_footer *)(file + length - sizeof(relocation_footer));
	if (length < sizeof(program_header) + sizeof(relocation_footer) || length % 4 != 0 || header->magic != PROGRAM_MAGIC
		|| header->machine != mos->machine || header->abi != mos->abi || header->api_version > mos->version
		|| footer->magic != RELOCATION_MAGIC || footer->table < sizeof(program_header) || footer->table > length
		|| footer->table_length > length - footer->table || footer->table_length == 0
		|| file[footer->table + footer->table_length - 1] != RELOCATION_END)
	{
		return NULL;
	}
	return footer;
}

/* Changes every address in one of the tables by the same amount. They can be anywhere, not only at a multiple of 4.
   Returns where the table ends, or NULL if it is wrong. */
static const uint8_t *relocate(uint8_t *program, uint32_t length, const uint8_t *table, uint32_t distance, bool swapped)
{
	uint32_t at = 0;
	for (; *table != RELOCATION_END; table++)
	{
		if (*table == RELOCATION_FAR)
		{
			at += RELOCATION_FAR - 1;
		}
		else
		{
			at += *table;
			if (at > length - 4)
			{
				return NULL;
			}
			add_to_word(program + at, distance, swapped);
		}
	}
	return table + 1;
}

/* Gets nearly all the memory that is left, which is in one piece above the rest of the heap */
static result_t allocate(address_t *address, uint32_t *size)
{
	uint32_t left = stack_bottom - Store_CurrentHeapEnd;
	uint32_t reserve = left >= ROOM_FOR_TWO ? left / 4 : LEAST_RESERVE;
	if (left < reserve + ROOM_BELOW_STACK)
	{
		return PANOS_ERROR(FACILITY_STORE, STORE_FULL);
	}
	*size = (left - reserve - ROOM_BELOW_STACK) & ~15;
	return Store_SystemAllocateHere(address, *size);
}

/* The command is what the program would have been given without Panos: its name, and then its arguments */
static void set_command(const struct program_request *request)
{
	String_ConcatCC(request->name.text, String_LengthC(request->name.text, request->name.count), " ", 1, current.command,
		LONGEST_COMMAND - 1);
	String_ConcatCC(current.command, LONGEST_COMMAND - 1, request->arguments.text, request->arguments.count, current.command,
		LONGEST_COMMAND - 1);
	current.command[LONGEST_COMMAND - 1] = '\0';
	current.command[String_LengthS(current.command)] = '\r';
}

static void end_program(void)
{
	program_runner->end(0);
}

/* Thumb code is entered at its address with 1 added */
#ifdef __thumb__
#define THUMB_BIT 1
#else
#define THUMB_BIT 0
#endif

static result_t enter(const void *argument)
{
	/* A program for the Raspberry Pi has to know who starts it. The others do not look at the number. */
	void (*entry)(const mos_api *api, unsigned int magic) =
		(void (*)(const mos_api *api, unsigned int magic))((uintptr_t)argument | THUMB_BIT);
	entry(&current.api.mos, PANOS_MAGIC);
	return 0;
}

static result_t start(result_t *ended, address_t block, uint32_t size, const uint8_t *file, const relocation_footer *footer,
	const struct program_request *request)
{
	address_t address = (block + 15) & ~15;
	uint8_t *program = AT(address);
	const uint8_t *table = file + footer->table;
	const uint8_t *end = table + footer->table_length;
	uint32_t n;
	if (size < footer->table + LEAST_SPACE)
	{
		return PANOS_ERROR(FACILITY_STORE, STORE_FULL);
	}
	bytes_copy(program, file, footer->table);
	table = relocate(program, footer->table, table, address - footer->base, false);
	if (table == NULL || table == end || relocate(program, footer->table, table, address - footer->base, true) == NULL)
	{
		return Program_Error(PROGRAM_WRONG_FILE, request->file.text, request->file.count);
	}
	mos->new_code(program, footer->table);
	current.start = address;
	current.length = footer->table;
	current.base = footer->base;
	current.on_exception = NULL;
	for (n = 0; n < MOST_FILES; n++)
	{
		current.files[n] = 0;
	}
	set_command(request);
	current.api.mos = *mos;
	current.api.mos.size = sizeof(panos_api);
	current.api.mos.memory_start = address;
	current.api.mos.memory_limit = (block + size) & ~15;
	current.api.mos.command_line = current.command;
	current.api.mos.exit = end_program;
	current.api.mos.oscli = program_oscli;
	current.api.mos.osfile = program_osfile;
	current.api.mos.osargs = program_osargs;
	current.api.mos.osbget = program_osbget;
	current.api.mos.osbput = program_osbput;
	current.api.mos.osgbpb = program_osgbpb;
	current.api.mos.osfind = program_osfind;
	current.api.mos.on_exception = program_on_exception;
	current.api.panos_magic = PANOS_MAGIC;
	current.api.find_procedure = find_procedure;
	/* The program deals with Escape itself, as it does without Panos */
	(void)Handler_SetEventStatus(EVENT_ESCAPE, EVENT_OFF);
	*ended = program_runner->run_protected(enter, program);
	return 0;
}

/* Panos gives back the program's memory, and closes its streams */
result_t native_run(result_t *ended, const void *file, uint32_t length, const struct program_request *request)
{
	static struct loaded callers[4];
	static uint32_t depth;
	const relocation_footer *footer = find_footer(file, length);
	address_t block;
	uint32_t size;
	result_t result;
	if (footer == NULL)
	{
		return Program_Error(PROGRAM_WRONG_FILE, request->file.text, request->file.count);
	}
	if (depth == sizeof(callers) / sizeof(callers[0]))
	{
		return PANOS_ERROR(FACILITY_STORE, STORE_FULL);
	}
	result = allocate(&block, &size);
	if (result < 0)
	{
		return result;
	}
	callers[depth] = current;
	depth++;
	result = start(ended, block, size, file, footer, request);
	depth--;
	current = callers[depth];
	return result;
}
