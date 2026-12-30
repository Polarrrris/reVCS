// Files on the disc (0x2e5d18-0x2e65d8). Names see cdfile.h
#include "types.h"
#include "cdfile.h"
#include "cdstream.h"
#include "timer.h"
#include "heap.h"
#include "streaming.h"

namespace base {
template<> void cSingleton<cUmdReadQueue>::CreateInstance();
}

enum { MAX_DISC_FILES = 512, MAX_OPEN_FILES = 32, DISC_NAMES_SIZE = 16384 };
enum { FIO_S_IFMT = 0xF000, FIO_S_IFDIR = 0x1000, FIO_S_IFREG = 0x2000 };

struct sceCdlFILE {
	uint32 lsn, size;
	char name[16];
	uint8 date[8];
	uint32 flag;
};
struct sceDirent {
	uint32 mode, attr, size;
	uint8 ctime[8], atime[8], mtime[8];
	uint32 hisize, privateData[6];
	char name[256];  // 0x40
	void *privateName;
};
struct sDiscEntry {
	const char *name;
	int32 unk_4;  // never set
	uint32 sector, size;
};
struct sDiscFile {
	const char *name; // 0x00, nil: free
	uint32 sector;  // 0x04
	int32 size;  // 0x08
	int32 position;  // 0x0C
	int32 id;  // 0x10
};

extern "C" {
int sceDopen(const char *name);
int sceDclose(int fd);
int sceDread(int fd, sceDirent *dirent);
int sceCdDiskReady(int mode); // 44ed60
int sceCdSearchFile(sceCdlFILE *file, const char *name);
#ifndef LCS_LIBRW
char *strstr(const char *, const char *);
#endif
char *strcat(char *, const char *);
void DelayThread(uint32);
}
void CdStreamUpdate(); // 0x1F4B58
void ReadDiscDirectory(const char *directory); // 0x2E5EB8
void MakeDiscName(char *out, const char *name); // 0x2E6048

int32 gDiscError = 0;  // 3d7bec
int32 gDiscNamesUsed = 0; // 3d7c00
int32 gNumDiscEntries = 0; // 3d7c04
int32 gNumOpenFiles = 0; // 3d7c1c
int32 gLastFileId = -1;  // 3d7c20
int32 gNumReads = 0;  // 3d7c2c

uint8 gUmdReadTail[16];  // 628a60
char gDiscNames[DISC_NAMES_SIZE]; // 628a70
sDiscEntry gDiscEntries[MAX_DISC_FILES]; // 62aa70
sDiscFile gDiscFiles[MAX_OPEN_FILES]; // 62ca70
int32 gLastReadSize;  // 3d9ac0

cUmdFile *
UmdOpen(const char *name)
{
	return (cUmdFile *)CdFileOpen(name);
}

void
UmdClose(cUmdFile *file)
{
	CdFileClose((int32)file);
}

int32
UmdSeek(cUmdFile *file, int32 offset, int32 origin)
{
	return CdFileSeek((int32)file, offset, origin);
}

int32
UmdGetSize(cUmdFile *file)
{
	return CdFileGetSize((int32)file);
}

int32
UmdRead(cUmdFile *file, void *buffer, uint32 size)
{
	uint32 fullSize = (size + 15) & ~15; // so much is written: keep what is behind the buffer
	if (fullSize != size)
		memcpy(gUmdReadTail, (uint8 *)buffer + size, fullSize - size);
	CdFileRead((int32)file, buffer, size, nil, 5);
	while (CdStreamGetStatus(5) != STREAM_NONE) {
		CdStreamUpdate();
		DelayThread(1000);
	}
	if (fullSize != size)
		memcpy((uint8 *)buffer + size, gUmdReadTail, fullSize - size);
	return size;
}

int32
UmdWait(cUmdRequest *request, int32 *result) // 0x220840
{
	*result = request->result;
	delete request;
	return 1;
}

bool
UmdUpdate() // 0x220890
{
	return cUmdReadQueue::Instance()->Update();
}

void
UmdCancel(cUmdRequest *request) // 0x2208D0
{
	cUmdReadQueue::Instance()->Cancel(request);
}

bool
UmdPoll(cUmdRequest *request, int32 *result) // 0x220918
{
	return cUmdReadQueue::Instance()->Poll(request, result);
}

int32
UmdWaitForRequest(cUmdRequest *request) // 0x220970
{
	return cUmdReadQueue::Instance()->Wait(request);
}

void
InitialiseDiscDirectory() // 0x2E5E88
{
	sceCdDiskReady(0);
	ReadDiscDirectory("cdrom0:");
}

bool
IsDiscError()
{
	return gDiscError != 0;
}

void
ReadDiscDirectory(const char *directory)
{
	char name[256];
	sceDirent dirent;
	sceCdlFILE file;

	int32 fd = sceDopen(directory);
	if (fd < 0)
		return;
	int32 more;
	do {
		more = sceDread(fd, &dirent);
		if (more == 0)
			break;
		int32 mode = dirent.mode & FIO_S_IFMT;
		strcpy(name, directory);
		strcat(name, "\\");
		strcat(name, dirent.name);
		if (mode == FIO_S_IFREG) {
			char *discName = &gDiscNames[gDiscNamesUsed];
			strcpy(discName, name + 7); // without "cdrom0:"
			sceCdSearchFile(&file, discName);
			gDiscEntries[gNumDiscEntries].name = discName;
			gDiscEntries[gNumDiscEntries].sector = file.lsn;
			gDiscEntries[gNumDiscEntries].size = file.size;
			gDiscNamesUsed += strlen(discName) + 1;
			gNumDiscEntries++;
		}
		if (mode == FIO_S_IFDIR && strcmp(dirent.name, ".") != 0 && strcmp(dirent.name, "..") != 0)
			ReadDiscDirectory(name);
	} while (more != 0);
	sceDclose(fd);
}

void
MakeDiscName(char *out, const char *name)
{
	const char *in = name;
	char *to = out;
	char *end = out;
	while (*in != '\0') {
		char c = *in++;
		if (c == '/')
			c = '\\';
		else if (c >= 'a' && c <= 'z')
			c -= 'a' - 'A';
		*to++ = c;
		if (c != ' ') // blanks at the end are left out
			end = to;
	}
	*end = '\0';
	if (strstr(out, "CDROM0:\\RUNDATA") != nil) { // the final disc has the files in the main directory
		out[7] = '\0';
		strcat(out, out + 15);
	}
	if (strstr(name, ";1") == nil)
		strcat(out, ";1");
}

int32
FindCdFile(const char *name, const char **entryName, uint32 *sector, uint32 *size)
{
	char discName[256];
	int32 i = 0;

	MakeDiscName(discName, name);
	const char *search = strstr(discName, "cdrom0:") ? discName + 7 : discName;
	for (; i < gNumDiscEntries; i++)
		if (strcmp(gDiscEntries[i].name, search) == 0)
			break;
	if (i == gNumDiscEntries)
		return 0;
	if (entryName)
		*entryName = gDiscEntries[i].name;
	if (sector)
		*sector = gDiscEntries[i].sector;
	if (size)
		*size = gDiscEntries[i].size;
	return 1;
}

int32
CdFileOpen(const char *name)
{
	char discName[256];
	int32 i = 0;

	MakeDiscName(discName, name);
	for (; i < gNumDiscEntries; i++)
		if (strcmp(gDiscEntries[i].name, discName + 7) == 0) // the name must begin with "cdrom0:"
			break;
	if (i == gNumDiscEntries)
		return 0;
	if (gLastFileId == -1)
		memset(gDiscFiles, 0, sizeof(gDiscFiles));
	int32 file = 1;  // 0 stands for an error
	while (file < MAX_OPEN_FILES && gDiscFiles[file].name != nil)
		file++;
	if (file == MAX_OPEN_FILES)
		return 0;
	gDiscFiles[file].name = gDiscEntries[i].name;
	gDiscFiles[file].sector = gDiscEntries[i].sector;
	gDiscFiles[file].size = gDiscEntries[i].size;
	gDiscFiles[file].id = ++gLastFileId;
	gDiscFiles[file].position = 0;
	gNumOpenFiles++;
	return file;
}

int32
CdFileClose(int32 file)
{
	gDiscFiles[file].name = nil;
	gNumOpenFiles--;
	return 0;
}

int32
CdFileSeek(int32 file, int32 offset, int32 origin)
{
	if (origin == 2)
		offset = gDiscFiles[file].size - offset;
	else if (origin == 1)
		offset += gDiscFiles[file].position;
	gDiscFiles[file].position = offset < 0 ? 0 : offset;
	gDiscFiles[file].position =
		gDiscFiles[file].size < gDiscFiles[file].position ? gDiscFiles[file].size : gDiscFiles[file].position;
	return 0;
}

int32
CdFileGetSize(int32 file)
{
	return gDiscFiles[file].size;
}

int32
CdFileTell(int32 file)
{
	return gDiscFiles[file].position;
}

cUmdRequest *
CdFileRead(int32 file, void *buffer, int32 size, void (*)(cUmdRequest *), int32 channel)
{
	gLastReadSize = (uint32)(size + CDSTREAM_SECTOR_SIZE - 1) / CDSTREAM_SECTOR_SIZE * CDSTREAM_SECTOR_SIZE;
	// a negative size: bytes, not sectors
	CdStreamRead(channel, buffer, gDiscFiles[file].sector + gDiscFiles[file].position / CDSTREAM_SECTOR_SIZE, -size);
	int32 &position = gDiscFiles[file].position;
	int32 next = position + size;
	position = next < 0 ? 0 : next;
	position = gDiscFiles[file].size < position ? gDiscFiles[file].size : position;
	return (cUmdRequest *)++gNumReads;
}

// The queue

bool
cUmdReadQueue::Update() // 0x220FA8
{
	if (CdStreamGetStatus(0) != STREAM_NONE)
		return true;
	if (m_current) {
		m_current->result = m_current->numRead = m_current->size;
		m_current->size = 0;
		m_current->Remove();
		if (m_current->callback)
			m_current->callback(m_current);
		m_current = nil;
	}
	m_current = GetFirst();
	if (m_current == nil) {
		if (m_pending.IsEmpty())
			return false;
	} else {
		cSmallHeap::msInstance.SetMovable(m_current->buffer, false);
		int32 position = CdFileTell(m_current->file);
		CdFileSeek(m_current->file, m_current->position, 0);
		CdFileRead(m_current->file, m_current->buffer, m_current->size, m_current->callback, 0);
		CdFileSeek(m_current->file, position, 0);
	}
	return true;
}

cUmdRequest *
cUmdReadQueue::GetFirst() // 0x2210D0
{
	cUmdRequest *request = nil;
	//! FAKE: a loop that is left at once
	for (cRing<cUmdRequest>::iterator first = m_pending.begin(); !(first == m_pending.end());
		first.node = first.node->next) {
		request = first.node;
		break;
	}
	return request;
}

cUmdReadQueue::cUmdReadQueue() // 0x2210F8
{
	for (int32 i = 0; i < NUM_REQUESTS; i++)
		m_free.Add(&m_requests[i]);
	m_current = nil;
}

// 0x221190
cUmdRequest *
cUmdReadQueue::Add(int32 file, void *buffer, int32 size, uint32 time, void (*callback)(cUmdRequest *), void *)
{
	cUmdRequest *request = m_free.GetFirst();
	if (request == m_free.Head())
		return nil;
	request->file = file;
	request->buffer = buffer;
	request->position = CdFileTell(file);
	request->size = size;
	request->callback = callback;
	request->numRead = 0;
	request->result = 0;
	request->waiting = false;
	request->unk_28 = 0;
	if (time != 0)
		time += CTimer::m_snTimeInMillisecondsPauseMode;
	request->time = time;
	request->Remove();
	m_pending.Add(request);
	return request;
}

void
cUmdReadQueue::Cancel(cUmdRequest *request) // 0x221278
{
	if (request && request->IsLinked() && m_current != request) {
		request->result = request->numRead;
		request->Remove();
		if (request->callback)
			request->callback(request);
	}
}

// true when the request is done
bool
cUmdReadQueue::Poll(cUmdRequest *request, int32 *result) // 0x2212E0
{
	bool done = false;
	Update();
	if (!request->IsLinked()) {
		done = true;
		if (result)
			*result = request->result;
		request->file = 0;
		m_free.Add(request);
	}
	return done;
}

int32
cUmdReadQueue::Wait(cUmdRequest *request) // 0x221368
{
	int32 result;
	request->waiting = true;
	while (CdStreamUpdate(), !Poll(request, &result))
		DelayThread(1000);
	return result;
}

// 0x2213D0
cUmdRequest *
CdFileReadAsync(int32 file, void *buffer, int32 size, uint32 time, void (*callback)(cUmdRequest *), void *data)
{
	if (callback == nil) {
		cUmdRequest *request = cUmdReadQueue::Instance()->Add(file, buffer, size, time, nil, data);
		UmdUpdate();
		return request;
	} else {
		cUmdRequest *request = new cUmdRequest;
		request->result = 0;
		request->callback = callback;
		CdFileRead(file, buffer, size, callback, 4);
		request->result = size;
		return request;
	}
}

void gpuFlush();

void
cUmdReadQueue::Finish(bool active, bool all) // 0x2214B8
{
	if (!active)
		return;
	CStreaming::LoadRequestedModels();
	if (all) {
		while (Update()) {
			CStreaming::LoadRequestedModels();
			CdStreamUpdate();
			DelayThread(1000);
		}
	}
	CStreaming::LoadRequestedModels();
	gpuFlush();
}

void
unk_221540(cUmdRequest *request, const char *name)
{
}

void
UmdFinish(bool active, bool all) // 0x221548
{
	cUmdReadQueue::Instance()->Finish(active, all);
}

namespace base {
template<> cUmdReadQueue *cSingleton<cUmdReadQueue>::mspInstance = nil; // 0x490158
template<> void
cSingleton<cUmdReadQueue>::CreateInstance() // 0x477300
{
	mspInstance = new cUmdReadQueue;
	cResidentList::Instance()->Add(mspInstance);
}
}

// Data that other files use (values and addresses from the original program)
extern const char gLevelName[];
const char gLevelName[] = "PS2"; // 0x4B8038, in front of the strings of this file; name ours
