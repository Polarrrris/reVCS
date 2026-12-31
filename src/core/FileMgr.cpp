// CFileMgr: thin layer over the file functions of the RSL library
#include "types.h"
#include "filemgr.h"

// loads the first modules of the second processor (0x112E60, SDK level: left out). mode 2: from the DVD
extern "C" void InitIOPModules(int32 mode, int32 reset, const char *directory, int32 unk);
extern int32 gModulesFromHost; // 0x3D91FC, name ours

extern "C" {
void SkySetDirectory(const char *dir);
char *strcat(char *, const char *);
}
void *RslfOpen(const char *name, const char *mode); // the table has a third argument (int), which nobody passes
int32 RslfRead(void *buf, uint32 size, uint32 count, void *file); // 2daa90
int32 RslfSeek(void *file, long offset, int32 whence);
int32 RslfClose(void *file);

static char ms_rootDirName[] = "cdrom0:/";
static char ms_dirName[128];

void
CFileMgr::Initialise()
{
	SkySetDirectory("cdrom0:/");
}

void
CFileMgr::SetDir(const char *dir)
{
	strcpy(ms_dirName, ms_rootDirName);
	if (*dir != '\0') {
		strcat(ms_dirName, dir);
		if (dir[strlen(dir) - 1] != '\\')
			strcat(ms_dirName, "\\");
	}
	SkySetDirectory(ms_dirName);
}

int32
CFileMgr::LoadFile(const char *file, uint8 *buf, int32 maxlen, const char *mode)
{
	void *f = RslfOpen(file, mode);
	if (f == nil)
		return -1;
	int32 len = 0;
	int32 n;
	do {
		n = RslfRead(buf + len, 1, 0x4000, f);
		if (n < 0)
			return -1; // the file stays open
		len += n;
	} while (n == 0x4000);
	buf[len] = '\0';
	RslfClose(f);
	return len;
}

uint32
CFileMgr::OpenFile(const char *file, const char *mode)
{
	return (uint32)RslfOpen(file, mode);
}

size_t
CFileMgr::Read(uint32 fd, char *buf, size_t len)
{
	return RslfRead(buf, 1, len, (void *)fd);
}

int32
CFileMgr::Seek(uint32 fd, int32 offset, int32 whence)
{
	return RslfSeek((void *)fd, offset, whence) != 0;
}

int32
CFileMgr::CloseFile(uint32 fd)
{
	return RslfClose((void *)fd);
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 gModulesFromHost; // 0x3D91FC

void
unk_146F10()
{
	InitIOPModules(2, gModulesFromHost ^ 1, "MODULES", 0);
}
int32
unk_179268()
{
	PC_ONLY(return 0;)
} // 0x179268
