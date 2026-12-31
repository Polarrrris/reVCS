// The modules of the I/O processor: starting it with its own image and loading the drivers. Names of InitIOPModules and
// LoadIOPModule from the symbol tables, all others ours; the functions of the Sony library are named by what they do
#include "types.h"
#include "general.h"

extern "C" {
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
size_t strlen(const char *s);
int32 sceOpen(const char *path, int32 flags, ...); // 0x46BD30
int32 sceClose(int32 fd); // 0x46BFC0
int32 sceCdInit(int32 mode); // 0x44E860
int32 sceCdGetDiskType(); // 0x44F040
int32 sceCdMmode(int32 media); // 0x44F120
int32 sceSifRebootIop(const char *image); // 0x46D398
int32 sceSifSyncIop(); // 0x46D348
int32 unk_468A08();
void sceSifInitRpc(uint32 mode);
int32 sceSifLoadFileReset(); // 0x46CEA0
int32 sceFsReset(); // 0x46BCF8
int32 sceSifSearchModuleByName(const char *name); // 0x46CED8
int32 sceSifLoadStartModule(const char *path, int32 numArgs, const char *args, int32 *result); // 0x46D1B0
}
#define isupper(c) ((_ctype_ + 1)[c] & 1) // ctype.h of newlib
#undef toupper
#undef tolower
#define toupper(c) \
	({ \
		int32 x = (c); \
		islower(x) ? x - 'a' + 'A' : x; \
	})
#define tolower(c) \
	({ \
		int32 x = (c); \
		isupper(x) ? x - 'A' + 'a' : x; \
	})

// where the files are; IOP_DEVICE: the name of the device stands at the start of the last argument, up to a comma
enum { IOP_HOST, IOP_CD, IOP_DVD, IOP_DISC, IOP_DEVICE };
#define NUM_IOP_MODULES 16

struct tIOPModule {
	int32 id;
	int32 refs;
	int32 result;
}; // size 0xC

static const char *sDirectories; // 0x4CD7C0, separated by semicolons
static int32 sMode; // 0x4CD7C4
static bool sFromDisc; // 0x4CD7C8
static tIOPModule sModules[NUM_IOP_MODULES]; // 0x4CD7D0
int32 unk_4CD890; // not used
static int32 unk_4CD894;
static int32 unk_4CD898;
int32 unk_4CD89C; // not used
char unk_4CD8A0[56]; // not used, one or more variables
static char sDevice[64]; // 0x4CD8D8
static size_t sDeviceLength; // 0x4CD918
int32 gIOPModulesReady = 0; // 0x4818C8
int32 unk_4818CC = 0; // not used
int32 unk_4818D0 = 256; // not used
int32 unk_4818D4 = 0; // not used
int32 unk_4818D8 = 0; // not used
static int32
DefaultLoadCallback(int32)
{
	return 1;
} // 0x10AFA8
int32 (*gIOPLoadCallback)(int32) = DefaultLoadCallback; // 0x4818DC

int32 CallIOPLoadCallback(int32 arg); // 0x10B500

void
GetIOPImagePath(char *path)
{
	const char *p;
	char *d;

	if (sFromDisc) {
		strcpy(path, "cdrom0:\\");
		d = path + 8;
		p = sDirectories;
		while (*p != '\0' && *p != ';')
			*d++ = toupper(*p++);
		if (*sDirectories != '\0' && *sDirectories != ';')
			*d++ = '\\';
		p = "IOPRP300.IMG";
		while (*p != '\0')
			*d++ = toupper(*p++);
		*d++ = ';';
		*d++ = '1';
		*d = '\0';
	} else {
		strcpy(path, "host0:");
		d = path + 6;
		p = sDirectories;
		while (*p != '\0' && *p != ';')
			*d++ = *p++;
		if (*sDirectories != '\0' && *sDirectories != ';')
			*d++ = '/';
		p = "ioprp300.img";
		while (*p != '\0')
			*d++ = *p++;
		*d = '\0';
	}
}

bool
FindIOPModule(const char *name, char *path)
{
	const char *directory = sDirectories;
	//! MAYBE: a variable for the character is needed for the match
	char delimiter = '\0';
	do {
		char *d;
		if (sFromDisc) {
			strcpy(path, "cdrom0:\\");
			char *start = path + 8;
			d = start;
			while (*directory != '\0' && *directory != ';') {
				*d++ = toupper(*directory);
				directory++;
				char &last = d[-1];
				if (last == '/')
					last = '\\';
			}
			if (d != start) {
				*d++ = '\\';
				*d = '\0';
			}
			const char *p = name;
			while (*p != '\0')
				*d++ = toupper(*p++);
			delimiter = ';'; // in front of the version
			*d++ = delimiter;
			*d++ = '1';
			*d = '\0';
		} else {
			strcpy(path, sDevice);
			d = path + sDeviceLength;
			while (*directory != '\0' && *directory != ';')
				*d++ = *directory++;
			*d = '\0';
			if (d != path + sDeviceLength) {
				*d++ = '/';
				*d = '\0';
			}
			strcat(d, name);
		}
		int32 fd = sceOpen(path, 1, 0);
		if (fd >= 0) {
			sceClose(fd);
			return true;
		}
	} while (*directory++ != '\0');
	return false;
}

bool
unk_10AFA8()
{
	return true;
} // not called by anything

extern "C" void
InitIOPModules(int32 mode, int32 reboot, const char *directories, const char *device)
{
	sMode = mode;
	switch (mode) {
	case IOP_HOST:
		strcpy(sDevice, "host0:");
		sDeviceLength = strlen(sDevice);
		sFromDisc = false;
		break;
	case IOP_DEVICE: {
		int32 i = 0;
		while (device[i] != ',') {
			sDevice[i] = device[i];
			i++;
		}
		sDevice[i++] = ',';
		sDevice[i] = '\0';
		sDeviceLength = strlen(sDevice);
		sFromDisc = false;
		break;
	}
	default: sFromDisc = true; break;
	}
	sDirectories = directories;
	unk_4CD894 = 10;
	unk_4CD898 = 0;
	for (int32 i = 0; i < NUM_IOP_MODULES; i++) {
		sModules[i].id = -1;
		sModules[i].refs = 0;
	}

	if (reboot) {
		char path[128];
		if (sFromDisc)
			sceCdInit(0);
		GetIOPImagePath(path);
		while (!sceSifRebootIop(path))
			;
		while (!sceSifSyncIop())
			;
		unk_468A08();
	}
	sceSifInitRpc(0);
	sceSifLoadFileReset();
	sceFsReset();
	if (sFromDisc) {
		int32 media;
		if (sMode == IOP_CD)
			media = 1;
		else if (sMode == IOP_DVD)
			media = 2;
		else
			media = sceCdGetDiskType() == 0x12 ? 1 : 2; // a PlayStation 2 CD
		sceCdInit(0);
		sceCdMmode(media);
		sceFsReset();
	}
	gIOPModulesReady = 1;
}

extern "C" int32
LoadIOPModule(const char *name, int32 numArgs, const char *args, int32 *result)
{
	char lower[128];
	char path[128];
	int32 slot;

	CallIOPLoadCallback(0);
	const char *p = name;
	char *d = lower;
	while (*p != '\0')
		*d++ = tolower(*p++);
	*d = '\0';
	int32 id = sceSifSearchModuleByName(lower);
	if (id < 0) {
		for (slot = 0; slot < NUM_IOP_MODULES; slot++)
			if (sModules[slot].id == -1)
				break;
		strcpy(lower, name);
		strcat(lower, ".irx");
		if (FindIOPModule(lower, path)) {
			id = sceSifLoadStartModule(path, numArgs, args, &sModules[slot].result);
			if (id < 0)
				return id;
			sModules[slot].id = id;
			sModules[slot].refs = 1;
		}
	} else {
		for (int32 i = 0; i < NUM_IOP_MODULES; i++)
			if (sModules[i].id == id) {
				sModules[i].refs++;
				break;
			}
		for (slot = 0; slot < NUM_IOP_MODULES; slot++)
			if (sModules[slot].id == -1)
				break;
		sModules[slot].id = id;
		sModules[slot].refs = 1;
	}
	if (result)
		*result = sModules[slot].result;
	return id;
}

int32
CallIOPLoadCallback(int32 arg)
{
	return gIOPLoadCallback(arg);
}
