// TinyXML 2.4 (library by Lee Thomason, zlib licence), the text version without STL; the Print functions are not in the
// game
#pragma once
#include "types.h"
#ifndef TIXML_DIR
#define TIXML_DIR "TinyXML/" // the files of the library itself say "tinyxml/"
#endif
extern "C" void __assert(const char *file, int line, const char *expression);
// assert.h; the numbers are the lines of the original files
#define TIXML_ASSERT(file, line, x) \
	if (x) \
		; \
	else \
		__assert(file, line, #x)

// tinystr.h: the string of its own, used without STL
class TiXmlString {
public: // size 0xC
	char *cstring;
	uint32 allocated;
	uint32 current_length; // without the 0 at the end
	TiXmlString()
	{
		allocated = 0;
		cstring = nil;
		current_length = 0;
	}
	TiXmlString(const char *instring); // 0x2E09D8
	~TiXmlString() { empty_it(); }
	void operator=(const char *content); // 0x2E0A78
	void operator=(const TiXmlString &copy); // 0x2E0B30
	TiXmlString &operator+=(const char *suffix)
	{
		append(suffix);
		return *this;
	}
	TiXmlString &operator+=(char single)
	{
		append(single);
		return *this;
	}
	TiXmlString &operator+=(const TiXmlString &suffix)
	{
		append(suffix);
		return *this;
	}
	const char *c_str() const
	{
		if (allocated)
			return cstring;
		return "";
	}
	uint32 length() const { return allocated ? current_length : 0; }
	bool empty() const { return length() == 0; }
	bool operator==(const TiXmlString &compare) const; // 0x2E0F28
	char &operator[](uint32 index) const
	{
		TIXML_ASSERT(TIXML_DIR "tinystr.h", 153, index < length ());
		return cstring[index];
	}
	enum { npos = 0xFFFFFFFF };
	uint32 find(char tofind, uint32 offset) const; // 0x2E0EA8
	uint32 find(char tofind) const { return find(tofind, 0); }
	void reserve(uint32 size)
	{
		empty_it();
		if (size) {
			allocated = size;
			cstring = new char[size];
			cstring[0] = 0;
			current_length = 0;
		}
	}
	void append(const char *suffix); // 0x2E0D70
	void append(const char *str, int len); // 0x2E0C10
	void append(const TiXmlString &suffix) { append(suffix.c_str()); } // 0x4761C0
	void append(char single) // 0x4761F8
	{
		if (cstring && current_length < allocated - 1) {
			cstring[current_length] = single;
			++current_length;
			cstring[current_length] = 0;
		} else {
			char smallstr[2];
			smallstr[0] = single;
			smallstr[1] = 0;
			append(smallstr);
		}
	}
	static uint32 assign_new_size(uint32 minimum_to_allocate) { return minimum_to_allocate * 2; }
	void empty_it() // 0x476180
	{
		if (cstring)
			delete[] cstring;
		cstring = nil;
		allocated = 0;
		current_length = 0;
	}
};
class TiXmlOutStream : public TiXmlString {
public:
	TiXmlOutStream &operator<<(const char *s)
	{
		append(s);
		return *this;
	}
	TiXmlOutStream &operator<<(const TiXmlString &s)
	{
		append(s.c_str());
		return *this;
	}
};

// tinyxml.h
class TiXmlDocument;
class TiXmlElement;
class TiXmlDeclaration;
class TiXmlParsingData;
struct TiXmlCursor {
	int row, col; // from 0
	TiXmlCursor() { Clear(); }
	void Clear() { row = col = -1; } // 0x476268
};
enum {
	TIXML_NO_ERROR,
	TIXML_ERROR,
	TIXML_ERROR_OPENING_FILE,
	TIXML_ERROR_OUT_OF_MEMORY,
	TIXML_ERROR_PARSING_ELEMENT,
	TIXML_ERROR_FAILED_TO_READ_ELEMENT_NAME,
	TIXML_ERROR_READING_ELEMENT_VALUE,
	TIXML_ERROR_READING_ATTRIBUTES,
	TIXML_ERROR_PARSING_EMPTY,
	TIXML_ERROR_READING_END_TAG,
	TIXML_ERROR_PARSING_UNKNOWN,
	TIXML_ERROR_PARSING_COMMENT,
	TIXML_ERROR_PARSING_DECLARATION,
	TIXML_ERROR_DOCUMENT_EMPTY,
	TIXML_ERROR_EMBEDDED_NULL,
	TIXML_ERROR_STRING_COUNT
};
enum TiXmlEncoding { TIXML_ENCODING_UNKNOWN, TIXML_ENCODING_UTF8, TIXML_ENCODING_LEGACY };

class TiXmlBase {
public: // size 0x10
	TiXmlCursor location; // 0x0, the place in the file
	void *userData; // 0x8
	// 0xC vtable
	TiXmlBase() : userData(nil) {}
	virtual ~TiXmlBase() {} // 0x476278
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding) = 0;
	virtual void StreamOut(TiXmlOutStream *stream) const = 0;
	static bool IsWhiteSpaceCondensed() { return condenseWhiteSpace; }

	static const int utf8ByteTable[256]; // 0x4AA110
	struct StringToBuffer {
		char *buffer;
		StringToBuffer(const TiXmlString &str); // 0x3877F8
		~StringToBuffer(); // 0x387868
	};
	static const char *SkipWhiteSpace(const char *p, TiXmlEncoding encoding); // 0x1E3D28
	static bool IsWhiteSpace(char c); // tinyxmlparser.cpp
	static const char *ReadName(const char *p, TiXmlString *name, TiXmlEncoding encoding); // 0x1E3ED8
	// 0x1E4468
	static const char *ReadText(const char *in, TiXmlString *text, bool ignoreWhiteSpace, const char *endTag,
		bool ignoreCase, TiXmlEncoding encoding);
	static const char *GetEntity(const char *in, char *value, int *length, TiXmlEncoding encoding); // 0x1E4010
	static const char *GetChar(const char *p, char *_value, int *length, TiXmlEncoding encoding)
	{
		TIXML_ASSERT(TIXML_DIR "tinyxml.h", 238, p);
		if (encoding == TIXML_ENCODING_UTF8) {
			*length = utf8ByteTable[*(const unsigned char *)p];
			TIXML_ASSERT(TIXML_DIR "tinyxml.h", 242, *length >= 0 && *length < 5);
		} else
			*length = 1;
		if (*length == 1) {
			if (*p == '&')
				return GetEntity(p, _value, length, encoding);
			*_value = *p;
			return p + 1;
		} else if (*length) {
			strncpy(_value, p, *length);
			return p + *length;
		} else
			return nil; // not valid text
	}
	static void PutString(const TiXmlString &str, TiXmlOutStream *out); // 0x3874A0
	static void PutString(const TiXmlString &str, TiXmlString *out); // 0x3874F8
	static bool StringEqual(const char *p, const char *endTag, bool ignoreCase, TiXmlEncoding encoding); // 0x1E42D0
	static int IsAlpha(unsigned char anyByte, TiXmlEncoding encoding); // 0x1E3A68
	static int IsAlphaNum(unsigned char anyByte, TiXmlEncoding encoding); // 0x1E3A98
	static int ToLower(int v, TiXmlEncoding encoding);
	static void ConvertUTF32ToUTF8(unsigned long input, char *output, int *length); // 0x1E3918
	struct Entity {
		const char *str;
		unsigned int strLength;
		char chr;
	};
	enum { NUM_ENTITY = 5 };
	static Entity entity[NUM_ENTITY]; // 0x486B10
	static bool condenseWhiteSpace; // 0x489160
	static const char *errorString[TIXML_ERROR_STRING_COUNT]; // 0x488330, tinyxmlerror.cpp
};
class TiXmlNode : public TiXmlBase {
public: // size 0x34
	enum NodeType { DOCUMENT, ELEMENT, COMMENT, UNKNOWN, TEXT, DECLARATION };
	TiXmlNode *parent; // 0x10
	NodeType type; // 0x14
	TiXmlNode *firstChild; // 0x18
	TiXmlNode *lastChild; // 0x1C
	TiXmlString value; // 0x20: the name of a tag, or a text
	TiXmlNode *prev, *next; // 0x2C
	TiXmlNode(NodeType _type); // 0x3878B8
	virtual ~TiXmlNode(); // 0x387930
	virtual int Type() const { return type; } // 0x47C3D8
	virtual TiXmlNode *Clone() const = 0;
	void Clear(); // 0x387A20
	const char *Value() const { return value.c_str(); }
	const TiXmlString &SValue() const { return value; }
	void SetValue(const char *_value) { value = _value; }
	TiXmlNode *FirstChild() const { return firstChild; }
	TiXmlNode *FirstChild(const char *value) const; // 0x387AD0
	TiXmlNode *NextSibling() const { return next; }
	TiXmlNode *NextSibling(const char *value) const; // 0x387B50
	TiXmlNode *LinkEndChild(TiXmlNode *addThis); // 0x387A88
	TiXmlElement *FirstChildElement() const; // 0x387BC8
	// the menus call 0x387AD0 and do not test the type
	TiXmlElement *FirstChildElement(const char *name) const { return (TiXmlElement *)FirstChild(name); }
	TiXmlElement *NextSiblingElement(const char *name) const; // 0x387C38
	TiXmlDocument *GetDocument() const; // 0x387CB0
	TiXmlDocument *ToDocument() const { return this && type == DOCUMENT ? (TiXmlDocument *)this : nil; }
	TiXmlElement *ToElement() const { return this && type == ELEMENT ? (TiXmlElement *)this : nil; }
	TiXmlDeclaration *ToDeclaration() const { return this && type == DECLARATION ? (TiXmlDeclaration *)this : nil; }
	void CopyTo(TiXmlNode *target) const; // 0x3879C8
	TiXmlNode *Identify(const char *start, TiXmlEncoding encoding); // 0x1E4B80
};
class TiXmlAttribute : public TiXmlBase {
public: // size 0x34
	TiXmlDocument *document; // 0x10, for the errors
	TiXmlString name; // 0x14
	TiXmlString value; // 0x20
	TiXmlAttribute *prev, *next; // 0x2C
	TiXmlAttribute()
	{
		document = nil;
		prev = next = nil;
	}
	TiXmlAttribute(const char *_name, const char *_value)
	{
		name = _name;
		value = _value;
		document = nil;
		prev = next = nil;
	}
	const char *Name() const { return name.c_str(); }
	const char *Value() const { return value.c_str(); }
	void SetValue(const char *_value) { value = _value; }
	const TiXmlAttribute *Next() const; // 0x388738
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding); // 0x1E56E8
	virtual void StreamOut(TiXmlOutStream *stream) const; // 0x388780
	void SetDocument(TiXmlDocument *doc) { document = doc; }
};
class TiXmlAttributeSet {
public: // a ring
	TiXmlAttribute sentinel;
	TiXmlAttributeSet(); // 0x388D50
	~TiXmlAttributeSet(); // 0x388DC0
	void Add(TiXmlAttribute *attribute); // 0x388E58
	void Remove(TiXmlAttribute *attribute); // 0x388ED8
	TiXmlAttribute *First() const { return sentinel.next == &sentinel ? nil : sentinel.next; }
	TiXmlAttribute *Find(const char *name) const; // 0x388F48
};
class TiXmlElement : public TiXmlNode {
public: // size 0x68
	TiXmlAttributeSet attributeSet; // 0x34
	TiXmlElement(const char *in_value); // 0x387D08
	virtual ~TiXmlElement(); // 0x387D70
	const char *Attribute(const char *name) const; // 0x387E40
	void SetAttribute(const char *name, const char *value); // 0x387EB0
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding); // 0x1E4DA8
	virtual void StreamOut(TiXmlOutStream *stream) const; // 0x387FD8
	virtual TiXmlNode *Clone() const; // 0x388210
	void CopyTo(TiXmlElement *target) const; // 0x388140
	void ClearThis(); // 0x387DC8
	const char *ReadValue(const char *in, TiXmlParsingData *prevData, TiXmlEncoding encoding); // 0x1E5218
};
class TiXmlComment : public TiXmlNode {
public: // size 0x34
	TiXmlComment() : TiXmlNode(COMMENT) {}
	virtual ~TiXmlComment() {} // 0x47C400
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding); // 0x1E55C8
	virtual void StreamOut(TiXmlOutStream *stream) const; // 0x388880
	virtual TiXmlNode *Clone() const; // 0x388910
	void CopyTo(TiXmlComment *target) const; // 0x3888F0
};
class TiXmlText : public TiXmlNode {
public: // size 0x34
	TiXmlText(const char *initValue) : TiXmlNode(TEXT) { SetValue(initValue); }
	virtual ~TiXmlText() {} // 0x476328
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding); // 0x1E5910
	virtual void StreamOut(TiXmlOutStream *stream) const; // 0x388978
	virtual TiXmlNode *Clone() const; // 0x3889B8
	void CopyTo(TiXmlText *target) const; // 0x388998
	bool Blank() const; // 0x1E5DD8
};
class TiXmlDeclaration : public TiXmlNode {
public: // size 0x58
	TiXmlString version; // 0x34
	TiXmlString encoding; // 0x40
	TiXmlString standalone; // 0x4C
	TiXmlDeclaration() : TiXmlNode(DECLARATION) {}
	virtual ~TiXmlDeclaration() {} // 0x47C428
	const char *Encoding() const { return encoding.c_str(); }
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding); // 0x1E59C8
	virtual void StreamOut(TiXmlOutStream *stream) const; // 0x388A48
	virtual TiXmlNode *Clone() const; // 0x388BC0
	void CopyTo(TiXmlDeclaration *target) const; // 0x388B68
};
class TiXmlUnknown : public TiXmlNode {
public: // size 0x34
	TiXmlUnknown() : TiXmlNode(UNKNOWN) {}
	virtual ~TiXmlUnknown() {} // 0x47C4A0
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding); // 0x1E5458
	virtual void StreamOut(TiXmlOutStream *stream) const; // 0x388C58
	virtual TiXmlNode *Clone() const; // 0x388CE8
	void CopyTo(TiXmlUnknown *target) const; // 0x388CC8
};
class TiXmlDocument : public TiXmlNode {
public: // size 0x54
	bool error; // 0x34
	int errorId; // 0x38
	TiXmlString errorDesc; // 0x3C
	int tabsize; // 0x48
	TiXmlCursor errorLocation; // 0x4C
	TiXmlDocument(); // 0x388288
	TiXmlDocument(const char *documentName); // 0x388308
	virtual ~TiXmlDocument() {} // 0x476358
	bool LoadFile(TiXmlEncoding encoding = TIXML_ENCODING_UNKNOWN); // 0x3883A8
	bool LoadFile(const char *filename, TiXmlEncoding encoding); // 0x388428
	virtual const char *Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding); // 0x1E47E0
	TiXmlElement *RootElement() const { return FirstChildElement(); }
	bool Error() const { return error; }
	int TabSize() const { return tabsize; }
	void ClearError()
	{
		error = false;
		errorId = 0;
		errorDesc = "";
		errorLocation.row = errorLocation.col = 0;
	}
	void SetError(int err, const char *errorLocation, TiXmlParsingData *prevData, TiXmlEncoding encoding); // 0x1E4AA0
	virtual void StreamOut(TiXmlOutStream *stream) const; // 0x3886D8
	virtual TiXmlNode *Clone() const; // 0x388680
	void CopyTo(TiXmlDocument *target) const; // 0x3885F0
};
