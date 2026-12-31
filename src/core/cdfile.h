// The files on the disc: a table of all names with their sectors is made at the start, reading goes through CdStream.
// Umd... are the names of the PSP version (in the Android library too), CdFile... and the rest are ours
#pragma once
#include "types.h"
#include "singleton.h"
struct cUmdFile; // a file number as a pointer
// Double linked ring, names ours. The first word is never used
template<class T> struct cRingNode { // size 0xC
	uint32 unk_0;
	T *next, *prev;  // 0x04, next is nil while the node is in no list
	cRingNode() { next = nil; }
	~cRingNode()
	{
		if (IsLinked())
			Remove();
	}
	bool IsLinked() { return next != nil; }
	void Remove()
	{
		next->prev = prev;
		prev->next = next;
		next = nil;
	}
};
template<class T> class cRing {
public: // size 0xC
	class iterator {
	public:
		uint32 unk_0;
		T *node;
		iterator(T *n) : node(n) {}
		bool operator==(const iterator &other) const { return node == other.node; }
	};
	uint32 unk_0;
	T *next, *prev;
	cRing()
	{
		prev = Head();
		next = Head();
	}
	~cRing() { Clear(); }
	T *Head() { return (T *)this; }
	iterator begin() { return iterator(next); }
	iterator end() { return iterator(Head()); }
	T *GetFirst() { return next; }
	bool IsEmpty()
	{
		if (next == Head())
			return true;
		return false;
	}
	void Add(T *node)
	{
		T *last = prev;
		node->next = Head();
		node->prev = last;
		prev->next = node;
		prev = node;
	}
	void Clear();  // 0x477348
};
template<class T> void
cRing<T>::Clear()
{
	T *node = next;
	while (node != Head()) {
		T *n = node->next;
		node->next = nil;
		node = n;
	}
	prev = Head();
	next = Head();
}
struct cUmdRequest : cRingNode<cUmdRequest> { // size 0x38; new in VCS, names of the members ours
	void *buffer;  // 0x0C
	uint32 unk_10;
	int32 file;  // 0x14
	int32 position;  // 0x18
	int32 size;  // 0x1C, 0 when it is done
	int32 numRead;  // 0x20
	uint32 time;  // 0x24: 0 or a time (CTimer, pause mode), nobody reads it
	uint32 unk_28;
	int32 result;  // 0x2C
	bool waiting;  // 0x30, UmdWait
	void (*callback)(cUmdRequest *); // 0x34
};
// The queue of reads that wait for the drive. New in VCS; name of the class and of its functions ours
class cUmdReadQueue : public base::cSingleton<cUmdReadQueue> {
public: // size 0xE28
	enum { NUM_REQUESTS = 64 };
	cUmdRequest m_requests[NUM_REQUESTS]; // 0x00C
	cRing<cUmdRequest> m_free; // 0xE0C
	cRing<cUmdRequest> m_pending; // 0xE18
	cUmdRequest *m_current;  // 0xE24
	cUmdReadQueue(); // 0x2210F8
	bool Update();  // 0x220FA8, false: nothing to do
	cUmdRequest *GetFirst(); // 0x2210D0
	// 0x221190
	cUmdRequest *Add(int32 file, void *buffer, int32 size, uint32 time, void (*callback)(cUmdRequest *), void *data);
	void Cancel(cUmdRequest *request); // 0x221278
	bool Poll(cUmdRequest *request, int32 *result); // 0x2212E0
	int32 Wait(cUmdRequest *request); // 0x221368
	void Finish(bool active, bool all); // 0x2214B8
};
cUmdFile *UmdOpen(const char *name);  // 0x2E5D18, nil: not there
void UmdClose(cUmdFile *file);   // 0x2E5D38
int32 UmdSeek(cUmdFile *file, int32 offset, int32 origin); // 0x2E5D58
int32 UmdLength(cUmdFile *file);  // 0x2E5D78
int32 UmdRead(cUmdFile *file, void *buffer, uint32 size); // 0x2E5DA0 (the table calls it UmdLength): waits
int32 UmdWait(cUmdRequest *request, int32 *result); // 0x220840: deletes a request that was not in the queue
bool UmdUpdate();    // 0x220890, this and the next: names ours
void UmdCancel(cUmdRequest *request);  // 0x2208D0
bool UmdPoll(cUmdRequest *request, int32 *result); // 0x220918
int32 UmdWaitForRequest(cUmdRequest *request); // 0x220970
void UmdFinish(bool active, bool all);  // 0x221548
void unk_221540(cUmdRequest *request, const char *name); // empty; the caller gives the kind of the file (world)
bool IsDiscError();    // 0x2E5EA8
int32 FindCdFile(const char *name, const char **entryName, uint32 *sector, uint32 *size); // 0x2E60F8
int32 CdFileOpen(const char *name);  // 0x2E6208, 0: not there or too many
int32 CdFileClose(int32 file);   // 0x2E6350
int32 CdFileSeek(int32 file, int32 offset, int32 origin); // 0x2E6380
int32 CdFileGetSize(int32 file);  // 0x2E6418
int32 CdFileTell(int32 file);   // 0x2E6438
// 0x2E6458
cUmdRequest *CdFileRead(int32 file, void *buffer, int32 size, void (*callback)(cUmdRequest *), int32 channel);
// 0x2213D0: without a callback the read goes through the queue; data is not used
cUmdRequest *CdFileReadAsync(
	int32 file, void *buffer, int32 size, uint32 time, void (*callback)(cUmdRequest *), void *data);
void InitialiseDiscDirectory(); // 0x2E5E88
extern int32 gDiscError; // in CdFile.cpp
extern uint16 *gDiscErrorText; // 486e84, name ours
