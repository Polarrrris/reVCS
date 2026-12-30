// The output module of Sony's DMA debugger (0x3A6CC8-0x3A79E4): warnings, errors and fields go to a buffer, with
// colours by escape sequences. Only the dump of GIF tags and the check of DMA chains use it, and nothing in the
// released game calls those. The name of DEBUG_addField is in the program, the others are ours
#include "types.h"
#include "general.h"
#include "varargs.h"

#ifndef LCS_LIBRW
extern "C" {
int printf(const char *format, ...);
int puts(const char *string);
int sprintf(char *to, const char *format, ...);
size_t strlen(const char *s);
char *strcat(char *to, const char *from);
char *strchr(const char *s, int c);
char *strstr(const char *s, const char *what);
void *memmove(void *to, const void *from, size_t size);
void Exit(int code); // 0x46D928, of the kernel library
}
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define Exit exit
#endif
void *MainMemoryAllocateAligned2(uint32 alignment, uint32 size);
void MainMemoryFree2(void *p);

#ifndef LCS_LIBRW
#define isdigit(c) ((_ctype_ + 1)[c] & 4)
#else
#undef isdigit
#define isdigit(c) ((c) >= '0' && (c) <= '9')
#endif
#ifndef va_arg
#ifndef LCS_PC
#define va_arg(list, type) (list = (va_list)((char *)list + 8), *(type *)((char *)list - 8))
#else
#define va_arg(list, type) __builtin_va_arg(list, type)
#endif
#endif
#define ESC "\x1B"
// with the line of the original
#define DEBUG_ERROR(line, text) \
	{ \
		printf("Line %d: ", line); \
		printf text; \
		printf("\n"); \
		Exit(1); \
	}

enum { DEBUG_WARNING = 8, DEBUG_EXIT = 4 }; // results of DebugMessage
enum { FIELD_NAME, FIELD_VALUE, FIELD_LINE }; // types of DEBUG_addField
enum { MAX_WARNING_MASKS = 100, MIN_LINE_WIDTH = 26, MAX_WARNINGS = 25, FIELD_WIDTH = 24 };

int32 gDebugInitialised = 0; // 0x489ED4
int32 gNumWarningMasks = 0; // 0x489ED8, -1: no warnings
char *gDebugBuffer = nil; // 0x489EDC
int32 gDebugScroll = 1;  // 0x489EE0
int32 gDebugLineWidth;  // 0x70CF80
int32 gDebugNoColours;  // 0x70CF84
int32 gDebugMaxErrors;  // 0x70CF88
int32 gWarningsAreErrors; // 0x70CF8C
int32 gNumDebugErrors;  // 0x70CF90
int32 gNumDebugWarnings; // 0x70CF94
int32 gWarningMasks[MAX_WARNING_MASKS]; // 0x70CF98
char gDebugMessage[1024]; // 0x70D128
char *gDebugOut;  // 0x70D528, end of the text in the buffer
char gDebugInitError[256]; // 0x72CDF8, the size is not known
int32 gDebugBufferSize;  // 0x4CD604, in KB

void DebugReset();

// A number in the options
int32
DebugReadNumber(const char *text, const char *option)
{
	int32 number = 0;
	sprintf(gDebugInitError, "Invalid debug initialisation string at '%s'!", option);
	if (!isdigit(*text))
		DEBUG_ERROR(184, (gDebugInitError));
	while (isdigit(*text)) {
		number = number * 10 + (*text - '0');
		text++;
	}
	return number;
}

// Options: -w no warnings, -L<n> width of a line, -E<n> number of errors before it stops, -W<n> leave out warning n,
// -We warnings are errors, -B<n> size of the buffer in KB, -noscroll, -nocols
void
DebugInit(const char *options)
{
	const char *p;

	if (gDebugBuffer)
		MainMemoryFree2(gDebugBuffer);
	gNumDebugErrors = 0;
	gNumDebugWarnings = 0;
	gDebugMaxErrors = 6;
	gWarningsAreErrors = 0;
	gNumWarningMasks = 0;
	gDebugLineWidth = 100;
	gDebugNoColours = 0;
	gDebugBufferSize = 100;
	gDebugScroll = 1;
	if (options) {
		if (strstr(options, "-w"))
			gNumWarningMasks = -1;
		p = strstr(options, "-L");
		if (p) {
			gDebugLineWidth = DebugReadNumber(p + 2, "-L");
			if (gDebugLineWidth < MIN_LINE_WIDTH && gDebugLineWidth != 0)
				DEBUG_ERROR(221, ("Invalid debug initialisation, Line Width too small (must be >25)!"));
		}
		p = strstr(options, "-E");
		if (p)
			gDebugMaxErrors = DebugReadNumber(p + 2, "-E");
		p = options;
		while ((p = strstr(p, "-W")) != nil) {
			p += 2;
			if (*p == '\0')
				DEBUG_ERROR(233, ("Invalid debug initialisation string at '-W'!"));
			if (*p == 'e')
				gWarningsAreErrors = 1;
			else {
				int32 mask = DebugReadNumber(p, "-W");
				if (gNumWarningMasks >= MAX_WARNING_MASKS)
					DEBUG_ERROR(241, ("Invalid initialisation string at '-W'! Too many warning masks!"));
				gWarningMasks[gNumWarningMasks++] = mask;
			}
		}
		p = strstr(options, "-B");
		if (p) {
			gDebugBufferSize = DebugReadNumber(p + 2, "-B");
			if (gDebugBufferSize == 0)
				DEBUG_ERROR(249, ("Invalid parameter for buffer size (-B)! Must be a number > 0"));
		}
		if (strstr(options, "-noscroll"))
			gDebugScroll = 0;
		if (strstr(options, "-nocols"))
			gDebugNoColours = 1;
	}
	gDebugBuffer = (char *)MainMemoryAllocateAligned2(4, gDebugBufferSize * 1024);
	if (gDebugBuffer == nil)
		DEBUG_ERROR(265, ("ERROR in Debug module! Could not allocate output buffer"));
	gDebugInitialised = 1;
	DebugReset();
}

// Takes the escape sequences out of the text if colours are not wanted
void
DebugRemoveColours(char *text)
{
	char *to;

	if (gDebugNoColours) {
		to = text;
		while (*text) {
			if (*text == '\x1B') {
				text++;
				do
					;
				while (*text++ != 'm');
			} else
				*to++ = *text++;
		}
		*to = '\0';
	}
}

void
DebugNotInitialised()
{
	DebugInit("-S");
	puts(
		ESC "[41m" ESC "[30m" ESC
			"[5mWARNING WARNING: An attempt was made to use the DEBUG module without initialising it first!" ESC "[0m");
	puts(
		ESC "[41m" ESC "[30m" ESC
			"[5mWARNING WARNING: An attempt was made to use the DEBUG module without initialising it first!" ESC "[0m");
}

void
DebugReset()
{
	if (!gDebugInitialised)
		DebugNotInitialised();
	gDebugBuffer[0] = '\0';
	gDebugOut = gDebugBuffer;
}

// Appends a line to the buffer; when it is full, the oldest 20 lines go
int32
DebugAddLine(char *text)
{
	if (!gDebugInitialised)
		DebugNotInitialised();
	DebugRemoveColours(text);
	int32 length = strlen(text);
	if (gDebugOut + length + 100 > gDebugBuffer + gDebugBufferSize * 1024) {
		if (!gDebugScroll) {
			strcat(gDebugOut, "\n\n" ESC "[41m" ESC "[30m" ESC "[5mDEBUG MODULE - OUTPUT BUFFER FULL" ESC "[0m\n");
			return DEBUG_EXIT;
		}
		char *from = gDebugBuffer;
		int32 lines = 20;
		do {
			if (lines <= 0)
				break;
			if (*from++ == '\n')
				lines--;
		} while (from < gDebugOut);
		if (lines > 0 || from >= gDebugOut)
			from = gDebugOut;
		memmove(gDebugBuffer, from, strlen(from) + 1);
		gDebugOut = gDebugBuffer + strlen(gDebugBuffer);
		if (gDebugOut + length + 100 > gDebugBuffer + gDebugBufferSize * 1024)
			DEBUG_ERROR(353, ("Error - could not fit string into Output Buffer, even after scrolling."));
	}
	strcat(gDebugOut, text);
	strcat(gDebugOut, ESC "[0m\n");
	gDebugOut += strlen(gDebugOut);
	return 0;
}

// A warning or an error with its number. Returns the kind, with DEBUG_EXIT when there have been too many
int32
DebugMessage(int32 number, int32 kind, const char *text)
{
	int32 result = kind;

	if (!gDebugInitialised)
		DebugNotInitialised();
	if (result == DEBUG_WARNING) {
		if (gNumWarningMasks == -1)
			return 0;
		for (int32 i = 0; i < gNumWarningMasks; i++)
			if (gWarningMasks[i] == number)
				return 0;
		sprintf(gDebugMessage, ESC "[43m" ESC "[30m" ESC "[5mwarning (%d) : %s" ESC "[0m", number, text);
		if (gWarningsAreErrors) {
			if (++gNumDebugErrors > gDebugMaxErrors) {
				puts(ESC "[41m" ESC "[30m" ESC
						 "[5mDMAdebug - too many errors (treating warnings as errors), exiting." ESC "[0m");
				result = kind | DEBUG_EXIT;
			}
		} else if (++gNumDebugWarnings > MAX_WARNINGS) {
			puts(ESC "[41m" ESC "[30m" ESC "[5mDMAdebug - too many warnings, exiting." ESC "[0m");
			result = kind | DEBUG_EXIT;
		}
	} else {
		sprintf(gDebugMessage, ESC "[41m" ESC "[30m" ESC "[5mERROR (%d) : %s" ESC "[0m", number, text);
		if (++gNumDebugErrors > gDebugMaxErrors) {
			puts(ESC "[41m" ESC "[30m" ESC "[5mDMAdebug - too many errors, exiting." ESC "[0m");
			result |= DEBUG_EXIT;
		}
	}
	DebugRemoveColours(gDebugMessage);
	return result | DebugAddLine(gDebugMessage);
}

// Length on the screen, without the escape sequences
int32
DebugLength(const char *text)
{
	int32 length = strlen(text);
	while (*text) {
		if (*text == '\x1B') {
			do {
				text++;
				length--;
			} while (*text != 'm');
			length--;
		}
		text++;
	}
	return length;
}

// The next % that is not doubled
char *
DebugFindFormat(char *text)
{
	for (;;) {
		char *p = (char *)strchr(text, '%');
		if (p == nil)
			return nil;
		if (p[1] != '%')
			return p;
		text = p + 2;
	}
}

// Appends the name or a value of a field to the text of a line. The arguments are printed one by one, since they can be
// only words
void
DEBUG_addField(uint32 type, char *line, char *format, ...)
{
	char text[1024];
	va_list args;
	char *p, *out;
	int32 number = 0, length;

	va_start(args, format);
	for (p = format; *p; p++)
		if (*p == '%') {
			if (p[1] == '%')
				p++;
			else
				number++;
		}
	p = format;
	out = text;
	if (number == 0)
		sprintf(text, p);
	else {
		for (; number > 0; number--) {
			int32 value = va_arg(args, int32);
			char *next;
			if (number != 1) {
				next = DebugFindFormat(p);
				if (next == nil)
					DEBUG_ERROR(519, ("Logic error - should have found at least 1 '%%'\n"));
				next = DebugFindFormat(next + 1);
				if (next == nil)
					DEBUG_ERROR(522, ("Logic error - should have found at least 2 '%%'\n"));
				*next = '\0';
			} else
				next = nil;
			out += sprintf(out, p, value);
			if (next) {
				*next = '%';
				p = next;
			}
		}
	}
	va_end(args);

	p = line + strlen(line);
	switch (type) {
	case FIELD_NAME:
		length = FIELD_WIDTH - DebugLength(text);
		strcat(p, text);
		while (length-- > 0)
			strcat(p, " ");
		strcat(p, ":");
		break;
	case FIELD_VALUE:
		while (p > line && *p != '\n')
			p--;
		if (*p == '\n')
			p++;
		length = DebugLength(p);
		length += DebugLength(text);
		if (gDebugLineWidth != 0 && length > gDebugLineWidth && DebugLength(p) > MIN_LINE_WIDTH - 1)
			strcat(p, "\n                        :");
		strcat(p, " ");
		strcat(p, text);
		break;
	case FIELD_LINE:
		if (p > line && p[-1] != '\n')
			strcat(p, "\n");
		strcat(p, "                        : ");
		strcat(p, text);
		break;
	default: DEBUG_ERROR(580, ("LOGIC ERROR in DEBUG_addField - this type does not exist."));
	}
}
