// TinyXML: the string class (tinystr.cpp)
#define TIXML_DIR "tinyxml/"
#include "tinyxml.h"

// 0x2E09D8
TiXmlString::TiXmlString(const char *instring)
{
	if (!instring) {
		allocated = 0;
		cstring = nil;
		current_length = 0;
		return;
	}
	uint32 newlen = strlen(instring) + 1;
	char *newstring = new char[newlen];
	memcpy(newstring, instring, newlen);
	allocated = newlen;
	cstring = newstring;
	current_length = newlen - 1;
}

// 0x2E0A78
void
TiXmlString::operator=(const char *content)
{
	if (!content) {
		empty_it();
		return;
	}
	uint32 newlen = strlen(content) + 1;
	char *newstring = new char[newlen];
	memcpy(newstring, content, newlen);
	empty_it();
	allocated = newlen;
	cstring = newstring;
	current_length = newlen - 1;
}

// 0x2E0B30
void
TiXmlString::operator=(const TiXmlString &copy)
{
	if (!copy.length()) {
		empty_it();
		return;
	}
	uint32 newlen = copy.length() + 1;
	char *newstring = new char[newlen];
	memcpy(newstring, copy.c_str(), newlen);
	empty_it();
	allocated = newlen;
	cstring = newstring;
	current_length = newlen - 1;
}

// 0x2E0C10
void
TiXmlString::append(const char *str, int len)
{
	const char *p = str; // strlen could read behind the length
	uint32 size_suffix = 0;
	while (*p && size_suffix < (uint32)len) {
		++p;
		++size_suffix;
	}
	if (!size_suffix)
		return;
	uint32 new_size = length() + size_suffix + 1;
	if (new_size > allocated) {
		uint32 new_alloc = assign_new_size(new_size);
		char *new_string = new char[new_alloc];
		new_string[0] = 0;
		if (allocated && cstring)
			memcpy(new_string, cstring, length());
		memcpy(new_string + length(), str, size_suffix);
		if (allocated && cstring)
			delete[] cstring;
		cstring = new_string;
		allocated = new_alloc;
	} else
		memcpy(cstring + length(), str, size_suffix);
	current_length = new_size - 1;
	cstring[current_length] = 0;
}

// 0x2E0D70
void
TiXmlString::append(const char *suffix)
{
	uint32 new_size = length() + strlen(suffix) + 1;
	if (new_size > allocated) {
		uint32 new_alloc = assign_new_size(new_size);
		char *new_string = new char[new_alloc];
		new_string[0] = 0;
		if (allocated && cstring)
			memcpy(new_string, cstring, 1 + length());
		memcpy(new_string + length(), suffix, strlen(suffix) + 1);
		if (allocated && cstring)
			delete[] cstring;
		cstring = new_string;
		allocated = new_alloc;
	} else
		memcpy(cstring + length(), suffix, strlen(suffix) + 1);
	current_length = new_size - 1;
}

// 0x2E0EA8
uint32
TiXmlString::find(char tofind, uint32 offset) const
{
	if (offset >= length())
		return npos;
	for (char *lookup = cstring + offset; *lookup; lookup++)
		if (*lookup == tofind)
			return lookup - cstring;
	return npos;
}

// 0x2E0F28
bool
TiXmlString::operator==(const TiXmlString &compare) const
{
	if (allocated && compare.allocated) {
		TIXML_ASSERT("tinyxml/tinystr.cpp", 267, cstring);
		TIXML_ASSERT("tinyxml/tinystr.cpp", 268, compare.cstring);
		return strcmp(cstring, compare.cstring) == 0;
	}
	return false;
}
