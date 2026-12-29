/*
 * filing.c - Panos's files on the BBC's ADFS
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.
 * Licence: GPL-3.0
 *
 * disc/filing.h in Panos's source says what each procedure must do. A path begins with "$", and the volume says which
 * of the BBC's drives it is on. The BBC's own current directory is left as it was.
 */

#include <stddef.h>
#include "port.h"
#include "disc/filing_device.h"

#define SAVE 0	/* OSFILE */
#define WRITE_INFORMATION 1
#define WRITE_ATTRIBUTES 4
#define READ_INFORMATION 5
#define DELETE 6
#define LOAD 255
#define IS_A_DIRECTORY 2	/* What it gives back */
#define CLOSE 0	/* OSFIND */
#define OPEN_TO_READ 0x40
#define OPEN_TO_UPDATE 0xC0
#define WRITE_AT_POINTER 1	/* OSGBPB */
#define READ_AT_POINTER 3
#define READ_NAMES 8

/* The BBC's bits for a file's attributes, where they differ from Panos's */
#define HOST_EXECUTE 4
#define HOST_LOCKED 8

#define LONGEST_COMMAND 250
#define LONGEST_NAME 10	/* That ADFS has */
#define MOST_NAMES 47	/* In one of its directories */
#define NAMES_AT_ONCE 24

struct drive
{
	struct volume volume;	/* First, so that a pointer to it is a pointer to this */
	char number;
};

static struct drive drives[FILING_MOST_DRIVES];

/* The names in the directory that was listed last */
static char names[MOST_NAMES][LONGEST_NAME + 1];
static uint32_t name_count;

/* ---- Names ---- */

/* Adds a text to the end of a command. Returns NULL if it does not fit. */
static char *append(char *command, char *to, const char *text)
{
	while (to != NULL && *text != '\0')
	{
		if (to == command + LONGEST_COMMAND)
		{
			return NULL;
		}
		*to++ = *text++;
	}
	return to;
}

/* Makes a command for the host about a path: "CDIR :0.$.New". With no command it is only the path. Returns whether it
   fits. */
static bool make_command(char *command, const char *name, const struct volume *volume, const char *path)
{
	char prefix[] = ":0.";
	char *end = append(command, command, name);
	prefix[1] = ((const struct drive *)volume)->number;
	end = append(command, append(command, end, prefix), path);
	if (end != NULL)
	{
		*end = '\r';
	}
	return end != NULL;
}

static result_t do_command(const char *name, const struct volume *volume, const char *path)
{
	char command[LONGEST_COMMAND + 1];
	const mos_error *error;
	if (!make_command(command, name, volume, path))
	{
		return -FILING_BAD_NAME;
	}
	error = mos->oscli(command);
	return error != NULL ? keep_error(error) : 0;
}

/* Changes the host's current directory, until leave_directory */
static result_t enter_directory(const struct volume *volume, const char *path)
{
	return do_command("DIR ", volume, path);
}

static void leave_directory(void)
{
	(void)mos->oscli("BACK\r");
}

/* ---- Whole files ---- */

/* OSFILE. Returns what the file is, or an error, which there also is if it is not there. For SAVE it returns 0. */
static result_t osfile(int action, const struct volume *volume, const char *path, mos_file *block)
{
	char name[LONGEST_COMMAND + 1];
	const mos_error *error;
	int kind = action;
	if (!make_command(name, "", volume, path))
	{
		return -FILING_BAD_NAME;
	}
	error = mos->osfile(&kind, name, block);
	if (error != NULL)
	{
		return keep_error(error);
	}
	if (action == SAVE)
	{
		return 0;
	}
	return kind != 0 ? kind : -FILING_NOT_FOUND;
}

static uint32_t from_host_attributes(uint32_t attributes)
{
	return (attributes & (FILE_READ | FILE_WRITE)) | ((attributes & HOST_EXECUTE) != 0 ? FILE_EXECUTE : 0)
		| ((attributes & HOST_LOCKED) != 0 ? FILE_LOCKED : 0);
}

static uint32_t to_host_attributes(uint32_t attributes)
{
	return (attributes & (FILE_READ | FILE_WRITE)) | ((attributes & FILE_EXECUTE) != 0 ? HOST_EXECUTE : 0)
		| ((attributes & FILE_LOCKED) != 0 ? HOST_LOCKED : 0);
}

/* The last part of a path */
static void copy_leaf(const char *path, char *to, uint32_t size)
{
	const char *leaf = path;
	uint32_t length = 0;
	for (; *path != '\0'; path++)
	{
		if (*path == '.')
		{
			leaf = path + 1;
		}
	}
	while (length < size - 1 && leaf[length] != '\0')
	{
		to[length] = leaf[length];
		length++;
	}
	to[length] = '\0';
}

static result_t find(struct volume *volume, const char *path, struct file *file)
{
	mos_file block = {0};
	result_t kind = IS_A_DIRECTORY;
	if (path[1] != '\0')	/* The host does not say anything about the root */
	{
		kind = osfile(READ_INFORMATION, volume, path, &block);
	}
	if (kind < 0)
	{
		return kind;
	}
	copy_leaf(path, file->name, sizeof(file->name));
	copy_leaf(path, file->short_name, sizeof(file->short_name));
	file->load = block.load;
	file->execute = block.exec;
	file->length = kind == IS_A_DIRECTORY ? 0 : block.start;
	file->attributes = from_host_attributes(block.end);
	file->is_directory = kind == IS_A_DIRECTORY;
	return 0;
}

static result_t save(struct volume *volume, const char *path, const struct file *file, const void *data)
{
	mos_file block;
	result_t result;
	block.load = file->load;
	block.exec = file->execute;
	block.start = ADDRESS_OF(data);
	block.end = block.start + file->length;
	result = osfile(SAVE, volume, path, &block);
	if (result >= 0 && file->attributes != (FILE_READ | FILE_WRITE))
	{
		block.end = to_host_attributes(file->attributes);
		result = osfile(WRITE_ATTRIBUTES, volume, path, &block);
	}
	return result < 0 ? result : 0;
}

static result_t set(struct volume *volume, const char *path, const struct file *file)
{
	mos_file block;
	result_t result;
	block.load = file->load;
	block.exec = file->execute;
	block.start = 0;
	block.end = to_host_attributes(file->attributes);
	result = osfile(WRITE_INFORMATION, volume, path, &block);
	return result < 0 ? result : 0;
}

static result_t remove(struct volume *volume, const char *path)
{
	mos_file block = {0};
	result_t result = osfile(DELETE, volume, path, &block);
	return result < 0 ? result : 0;
}

/* ADFS does not allow a drive in the second name, so the drive has to be the current one */
static result_t rename(struct volume *volume, const char *from, const char *to)
{
	char command[LONGEST_COMMAND + 1];
	const mos_error *error;
	char *end = append(command, command, "RENAME ");
	result_t result;
	end = append(command, append(command, append(command, end, from), " "), to);
	if (end == NULL)
	{
		return -FILING_BAD_NAME;
	}
	*end = '\r';
	result = enter_directory(volume, "$");
	if (result < 0)
	{
		return result;
	}
	error = mos->oscli(command);
	if (error != NULL)
	{
		result = keep_error(error);
	}
	leave_directory();
	return result;
}

/* ADFS makes a directory locked, and then Panos could not delete it */
static result_t make_directory(struct volume *volume, const char *path)
{
	mos_file block = {0};
	result_t result = do_command("CDIR ", volume, path);
	if (result >= 0)
	{
		block.end = FILE_READ | FILE_WRITE;
		result = osfile(WRITE_ATTRIBUTES, volume, path, &block);
	}
	return result < 0 ? result : 0;
}

/* ---- Parts of files ---- */

/* Reads or writes with OSGBPB. The file is closed even if that fails. */
static result_t transfer(int mode, int action, struct volume *volume, const char *path, uint32_t from, uint32_t length,
	address_t address)
{
	char name[LONGEST_COMMAND + 1];
	const mos_error *error;
	mos_gbpb block;
	result_t result = 0;
	int handle = 0;
	int eof = 0;
	if (length == 0)
	{
		return 0;
	}
	if (!make_command(name, "", volume, path))
	{
		return -FILING_BAD_NAME;
	}
	error = mos->osfind(mode, name, &handle);
	if (error != NULL)
	{
		return keep_error(error);
	}
	if (handle == 0)
	{
		return -FILING_NOT_FOUND;
	}
	block.handle = handle;
	block.address = address;
	block.count = length;
	block.pointer = from;
	error = mos->osgbpb(action, &block, &eof);
	if (error != NULL)
	{
		result = keep_error(error);
	}
	else if (block.count != 0)
	{
		result = -FILING_OUTSIDE_FILE;
	}
	error = mos->osfind(CLOSE, NULL, &handle);
	if (error != NULL && result == 0)
	{
		result = keep_error(error);
	}
	return result;
}

/* OSFILE is the quickest way to get all of a file */
static result_t read(struct volume *volume, const char *path, uint32_t from, uint32_t length, void *to)
{
	mos_file block = {0};
	result_t result;
	if (from == 0 && length != 0 && osfile(READ_INFORMATION, volume, path, &block) >= 0 && block.start == length)
	{
		block.load = ADDRESS_OF(to);
		block.exec = 0;	/* To load it there, and not at the file's own address */
		result = osfile(LOAD, volume, path, &block);
		return result < 0 ? result : 0;
	}
	return transfer(OPEN_TO_READ, READ_AT_POINTER, volume, path, from, length, ADDRESS_OF(to));
}

static result_t write(struct volume *volume, const char *path, uint32_t from, uint32_t length, const void *data)
{
	return transfer(OPEN_TO_UPDATE, WRITE_AT_POINTER, volume, path, from, length, ADDRESS_OF(data));
}

/* ---- Directories ---- */

/* Each name has its length in front, and may have spaces after it */
static void keep_names(const uint8_t *from, uint32_t count)
{
	for (; count > 0 && name_count < MOST_NAMES; count--)
	{
		uint32_t length = *from++;
		uint32_t n = 0;
		while (n < length && n < LONGEST_NAME && from[n] > ' ')
		{
			names[name_count][n] = from[n];
			n++;
		}
		names[name_count][n] = '\0';
		name_count++;
		from += length;
	}
}

/* The host can only list its current directory */
static result_t read_names(void)
{
	uint8_t buffer[NAMES_AT_ONCE * (LONGEST_NAME + 1)];
	mos_gbpb block;
	int eof = 0;
	block.pointer = 0;
	while (eof == 0 && name_count < MOST_NAMES)
	{
		const mos_error *error;
		block.handle = 0;
		block.address = ADDRESS_OF(buffer);
		block.count = NAMES_AT_ONCE;
		error = mos->osgbpb(READ_NAMES, &block, &eof);
		if (error != NULL)
		{
			return keep_error(error);
		}
		keep_names(buffer, NAMES_AT_ONCE - block.count);
		if (block.count != 0)
		{
			break;
		}
	}
	return 0;
}

/* The names are read again each time that a list begins */
static result_t list(struct volume *volume, const char *path, uint32_t index, struct file *file)
{
	char whole[FILING_REAL_SIZE];
	result_t result;
	if (index == 0)
	{
		name_count = 0;
		result = enter_directory(volume, path);
		if (result < 0)
		{
			return result;
		}
		result = read_names();
		leave_directory();
		if (result < 0)
		{
			return result;
		}
	}
	if (index >= name_count)
	{
		return 0;
	}
	String_ConcatCC(path, String_LengthS(path), ".", 1, whole, sizeof(whole));
	String_ConcatCC(whole, sizeof(whole), names[index], sizeof(names[index]), whole, sizeof(whole));
	result = find(volume, whole, file);
	return result < 0 ? result : 1;
}

/* ---- Starting ---- */

result_t start_filing(void)
{
	static const struct filing_system adfs =
	{
		.find = find,
		.list = list,
		.read = read,
		.save = save,
		.write = write,
		.set = set,
		.remove = remove,
		.rename = rename,
		.make_directory = make_directory,
	};
	int n;
	for (n = 0; n < FILING_MOST_DRIVES; n++)
	{
		drives[n].volume.system = &adfs;
		drives[n].number = '0' + n;
		filing_device_add_adfs(&drives[n].volume);
	}
	return filing_device_start();
}
