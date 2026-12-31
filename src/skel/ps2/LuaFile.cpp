// The files for the Lua library (0x32C7C8-0x32CD17): what lauxlib.c wants of stdio, over the file functions of Sony,
// with a buffer of one sector. Only for reading. Names ours; nothing in the released game loads a script from a file
#include "LuaFile.h"
#include "platform.h"

extern "C" {
extern char _ctype_[];
char *strchr(const char *s, int c);
char *strstr(const char *s, const char *what);
char *strcat(char *to, const char *from);
int sprintf(char *to, const char *format, ...);
void sceSifInitRpc(int mode);
int sceSifLoadFileReset();
int sceFsReset();
int sceOpen(const char *name, int mode, ...);
int sceClose(int fd);
int sceRead(int fd, void *buffer, int size);
int sceLseek(int fd, int offset, int whence);
}
// the macro of ctype.h: the original reads the table here, no call
#define toupper(c) \
	({ \
		int c_ = (c); \
		(_ctype_ + 1)[c_] & 2 ? c_ - 'a' + 'A' : c_; \
	})

enum { NUM_LUA_FILES = 32, SECTOR_SIZE = 512 };

struct sLuaFile {
	int32 m_id; // handle + 1, 0: not used
	int32 m_handle;
	uint32 m_position;
	uint32 m_size;
	bool m_bReadSector; // the buffer does not hold the sector of the position yet
	uint8 m_buffer[SECTOR_SIZE];
};

static int32 gNumLuaFiles; // 0x6EE460
static sLuaFile gLuaFiles[NUM_LUA_FILES]; // 0x6EE468
static bool gLuaFilesReady = false; // 0x488768

static sLuaFile *
FindLuaFile(int32 id)
{
	for (int32 i = 0; i != NUM_LUA_FILES; i++)
		if (gLuaFiles[i].m_id == id)
			return &gLuaFiles[i];
	return gLuaFiles;
}

static void
AddLuaFile(int32 id)
{
	int32 handle = id - 1;
	for (int32 i = 0; i != NUM_LUA_FILES; i++) {
		sLuaFile *file = &gLuaFiles[i];
		if (file->m_id == 0) {
			file->m_id = id;
			file->m_handle = handle;
			file->m_position = 0;
			file->m_size = sceLseek(file->m_handle, 0, 2);
			sceLseek(file->m_handle, 0, 0);
			file->m_bReadSector = true;
			return;
		}
	}
}

// Files of the disc have a version number
static inline void
AddFileVersion(char *path)
{
	strcat(path, ";1");
}

int32
LuaFileOpen(const char *name, const char *mode, bool)
{
	if (!gLuaFilesReady) {
		sceSifInitRpc(0);
		sceSifLoadFileReset();
		sceFsReset();
		gLuaFilesReady = true;
	}
	if (strstr(mode, "r+"))
		BREAKPOINT();
	int32 flags = 0;
	if (strchr(mode, 'w'))
		flags = 0x602;
	if (strchr(mode, 'r'))
		flags = 1;

	int32 handle;
	if (strstr(name, "cdrom0:")) {
		char path[1024];
		char *p = strstr(name, "RUNDATA");
		if (p) {
			p += 7;
			sprintf(path, "cdrom0:%s", p);
		} else {
			strcpy(path, name);
		}
		AddFileVersion(path);
		for (p = path + 7; *p; p++) {
			int32 c = *p;
			c = (char)toupper(c);
			if (c == '/')
				c = '\\';
			*p = c;
		}
		handle = sceOpen(path, flags);
	} else {
		handle = sceOpen(name, flags);
	}
	if (handle < 0)
		return 0;
	handle++;
	gNumLuaFiles++;
	AddLuaFile(handle);
	return handle;
}

int32
LuaFileClose(int32 id)
{
	sLuaFile *file = FindLuaFile(id);
	gNumLuaFiles--;
	sceClose(file->m_handle);
	memset(file, 0, sizeof(sLuaFile));
	return 0;
}

uint32
LuaFileRead(void *data, uint32 size, uint32 count, int32 id)
{
	sLuaFile *file = FindLuaFile(id);
	uint8 *out = (uint8 *)data;
	uint32 left = size * count;
	uint32 start = file->m_position;
	uint32 end = start + left;
	if (end > file->m_size)
		end = file->m_size;
	left = end - start;

	if (file->m_bReadSector) {
		file->m_bReadSector = false;
		sceRead(file->m_handle, file->m_buffer, SECTOR_SIZE);
	}
	uint32 firstSector = start / SECTOR_SIZE;
	end /= SECTOR_SIZE;
	if (firstSector != end) {
		uint32 n = SECTOR_SIZE - file->m_position % SECTOR_SIZE;
		if (n > left)
			n = left;
		memcpy(out, &file->m_buffer[file->m_position % SECTOR_SIZE], n);
		left -= n;
		out += n;
		file->m_position += n;
		if (left / SECTOR_SIZE) {
			n = left / SECTOR_SIZE * SECTOR_SIZE;
			sceRead(file->m_handle, out, n);
			out += n;
			left -= n;
			file->m_position += n;
		}
		if (left)
			sceRead(file->m_handle, file->m_buffer, SECTOR_SIZE);
	}
	memcpy(out, &file->m_buffer[file->m_position % SECTOR_SIZE], left);
	file->m_position += left;
	if (file->m_position % SECTOR_SIZE == 0)
		file->m_bReadSector = true;
	return file->m_position - start;
}

int32
LuaFileSeek(int32 id, int32 offset, int32 whence)
{
	//! GUESS: the frame has the room, nothing reads or writes it
	char unused[SECTOR_SIZE];
	sLuaFile *file = FindLuaFile(id);
	switch (whence) {
	case 0: break;
	case 1: offset += file->m_position; break;
	case 2: BREAKPOINT(); break;
	default: BREAKPOINT(); break;
	}
	file->m_position = offset & 0xFFFFFE00;
	sceLseek(file->m_handle, file->m_position, 0);
	file->m_position = offset;
	file->m_bReadSector = true;
	return offset;
}

bool
LuaFileAtEnd(int32 id)
{
	sLuaFile *file = FindLuaFile(id);
	return file->m_position == file->m_size;
}

int32
LuaFileError(int32)
{
	BREAKPOINT();
	return 0;
}
