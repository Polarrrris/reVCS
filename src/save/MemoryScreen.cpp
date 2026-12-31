// Debug screen for a full heap: what was asked for, how full the heaps are and which blocks of the streaming memory
// cannot be moved (0x106918-0x106EE0). Nothing in the released game calls it. All names ours
#include "formats.h"
#include "types.h"
#include "heap.h"
#include "volatileram.h"
#include "streaming.h"
#include "font.h"
#include "sprite2d.h"
#include "pad.h"
#include "main.h"

bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
void DoRslStuffEndFrame(bool flip);
void unk_21C258(); // empty
extern "C" {
int sprintf(char *to, const char *format, ...);
size_t strlen(const char *s);
void *memset(void *to, int value, size_t size);
void *memcpy(void *to, const void *from, size_t size);
}

enum { NUM_NOTES = 20, NOTE_SIZE = 128, NUM_FRAMES = 4 };
static int32 sNumNotes = 0; // 0x4818A8
class cMemoryScreen {
public:
	static char ms_notes[NUM_NOTES][NOTE_SIZE];
};
char cMemoryScreen::ms_notes[NUM_NOTES][NOTE_SIZE]; // 0x728A80

static void BeginMemoryScreen(uint8 red, uint8 green, uint8 blue, const char *title);
static void PrintLine(const char *text, int32 x, int32 y);
bool WaitForStart(const char *note);

void
ShowMemoryScreen(base::cMemoryManager *manager, uint32 size)
{
	char text[512];
	for (int32 i = 0; i < NUM_FRAMES; i++) {
		const char *name;
		if (manager == cMainMemoryManager::Instance())
			name = "MAIN";
		else if (manager == &cSmallHeap::msInstance)
			name = "STREAMING";
		else
			name = "VOLATILE";
		BeginMemoryScreen(255, 0, 0, "MEMORY ALLOCATION FAILURE");
		sprintf(text, "Requested %i from %s", size, name);
		PrintLine(text, 8, 30);
		sprintf(text, "main: total %ik free %ik largest free %ik", cMainMemoryManager::Instance()->GetSize() / 1024,
			cMainMemoryManager::Instance()->GetFreeMemory() / 1024,
			cMainMemoryManager::Instance()->GetLargestFreeBlock() / 1024);
		PrintLine(text, 8, 50);
		sprintf(text, "streaming: total %ik free %ik largest free %ik", cSmallHeap::msInstance.GetSize() / 1024,
			cSmallHeap::msInstance.GetFreeMemory() / 1024, cSmallHeap::msInstance.GetLargestFreeBlock() / 1024);
		PrintLine(text, 8, 65);
		sprintf(text, "immovable streaming blocks : %i", cSmallHeap::msInstance.GetNumFixedBlocks());
		PrintLine(text, 8, 80);
		sprintf(text, "volatile: total %ik free %ik largest free%ik", cVolatileRam::msInstance.GetSize() / 1024,
			cVolatileRam::msInstance.GetFreeMemory() / 1024, cVolatileRam::msInstance.GetLargestFreeBlock() / 1024);
		PrintLine(text, 8, 95);
		CFont::SetScale(0.5f);

		int32 x = 8, y = 110;
		if (cSmallHeap::msInstance.GetNumFixedBlocks() != 0 && cSmallHeap::msInstance.m_start != nil) {
			base::cMemoryBlock *end = (base::cMemoryBlock *)cSmallHeap::msInstance.m_end;
			for (base::cMemoryBlock *block = (base::cMemoryBlock *)cSmallHeap::msInstance.m_start; block != end;
				block = block->GetNext()) {
				if (block->flags >= 0 && (block->flags >> 28 & 1) == 0) {
					const char *mark = (char *)block->GetData();
					char type = mark[2];
					switch (type) { // the mark of the file: "ldm", "mina" ..
					case 'n':
						sprintf(text, "BLOCK %x is %d bytes ANIM\n", block->GetData(), block->GetDataSize());
						break;
					case 'o':
						sprintf(text, "BLOCK %x is %d bytes COL2\n", block->GetData(), block->GetDataSize());
						break;
					case 't':
						sprintf(text, "BLOCK %x is %d bytes TEX\n", block->GetData(), block->GetDataSize());
						break;
					case 'm':
						sprintf(text, "BLOCK %x is %d bytes MDL\n", block->GetData(), block->GetDataSize());
						break;
					case 'x':
						sprintf(text, "BLOCK %x is %d bytes XMD\n", block->GetData(), block->GetDataSize());
						break;
					default:
						sprintf(text, "BLOCK %x is %d bytes UNKNOWN\n", block->GetData(), block->GetDataSize());
						break;
					}
					PrintLine(text, x, y);
					y += 10;
					if (y >= 250) {
						x = 240;
						y = 110;
					}
				}
			}
		}
		DoRslStuffEndFrame(true);
	}
	CStreaming::unk_3CBE38();
	manager->Dump();
	WaitForStart(nil);
}

static void
BeginMemoryScreen(uint8 red, uint8 green, uint8 blue, const char *title)
{
	uint16 text[512];
	DoRslStuffBeginFrame(red, green, blue, red, green, blue, 255);
	CSprite2d::InitPerFrame();
	DefinedState();
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::Reset();
	CFont::SetScale(0.75f);
	AsciiToUnicode(title, text);
	CFont::PrintString(text, 8, 8);
}

static void
PrintLine(const char *text, int32 x, int32 y)
{
	uint16 wide[512];
	AsciiToUnicode(text, wide);
	CFont::PrintString(wide, x, y);
}

static inline bool
StartJustUp(CPad *pad)
{
	return !pad->NewState.Start && pad->OldState.Start;
}
static inline bool
SelectJustUp(CPad *pad)
{
	return !pad->NewState.Select && pad->OldState.Select;
}

// Until start is pressed, or select, which keeps the note
bool
WaitForStart(const char *note)
{
	for (;;) {
		CPad::UpdatePads();
		if (StartJustUp(CPad::GetPad(0)))
			return true;
		if (note && SelectJustUp(CPad::GetPad(0)) && sNumNotes < NUM_NOTES) {
			memset(cMemoryScreen::ms_notes[sNumNotes], 0, NOTE_SIZE);
			int32 length = strlen(note);
			memcpy(cMemoryScreen::ms_notes[sNumNotes], note, length <= NOTE_SIZE ? length : NOTE_SIZE);
			sNumNotes++;
			return true;
		}
		unk_21C258();
	}
}
