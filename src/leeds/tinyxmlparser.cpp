// TinyXML: the parser (tinyxmlparser.cpp)
#define TIXML_DIR "tinyxml/"
#include "tinyxml.h"

extern "C" int strncmp(const char *, const char *, size_t);
#ifdef LCS_LIBRW
#include <string.h> // strchr, see types.h
#endif
extern const char _ctype_[]; // ctype.h of newlib: 1 capital letter, 2 small letter, 4 digit, 8 space
#define isalpha(c) ((_ctype_ + 1)[c] & 3)
#define isalnum(c) ((_ctype_ + 1)[c] & 7)
#define isspace(c) ((_ctype_ + 1)[c] & 8)
#define isupper(c) ((_ctype_ + 1)[c] & 1)

// clang-format off
const int TiXmlBase::utf8ByteTable[256] = { // 0x4AA110, length of a character by its first byte
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x00
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x10
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x20
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x30
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x40
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x50
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x60
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x70, the end of ASCII
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x80, 0x80 to 0xC1 cannot be first
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0x90
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0xA0
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0xB0
	1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, // 0xC0
	2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, // 0xD0
	3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, // 0xE0
	4, 4, 4, 4, 4, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 // 0xF0
};
// clang-format on

TiXmlBase::Entity TiXmlBase::entity[NUM_ENTITY] = { // 0x486B10
	{ "&amp;", 5, '&' }, { "&lt;", 4, '<' }, { "&gt;", 4, '>' }, { "&quot;", 6, '\"' }, { "&apos;", 6, '\'' }
};

// The place in the text while it is read
class TiXmlParsingData {
public: // size 0x10
	TiXmlCursor cursor;
	const char *stamp; // 0x8: up to here cursor is right
	int tabsize; // 0xC
	TiXmlParsingData(const char *start, int _tabsize, int row, int col)
	{
		TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 171, start);
		stamp = start;
		tabsize = _tabsize;
		cursor.row = row;
		cursor.col = col;
	}
	void Stamp(const char *now, TiXmlEncoding encoding);
	const TiXmlCursor &Cursor() { return cursor; }
};

inline bool
TiXmlBase::IsWhiteSpace(char c)
{
	return isspace((unsigned char)c) || c == '\n' || c == '\r';
}
inline int
TiXmlBase::ToLower(int v, TiXmlEncoding encoding)
{
	if (encoding == TIXML_ENCODING_UTF8) {
		if (v < 128)
			return isupper(v) ? v - 'A' + 'a' : v;
		return v;
	}
	return isupper(v) ? v - 'A' + 'a' : v;
}

// 0x1E3918
void
TiXmlBase::ConvertUTF32ToUTF8(unsigned long input, char *output, int *length)
{
	const unsigned long BYTE_MASK = 0xBF;
	const unsigned long BYTE_MARK = 0x80;
	const unsigned long FIRST_BYTE_MARK[7] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };

	if (input < 0x80)
		*length = 1;
	else if (input < 0x800)
		*length = 2;
	else if (input < 0x10000)
		*length = 3;
	else if (input < 0x200000)
		*length = 4;
	else {
		*length = 0;
		return;
	}

	output += *length;
	switch (*length) { // each one goes on with the next
	case 4:
		--output;
		*output = (char)((input | BYTE_MARK) & BYTE_MASK);
		input >>= 6;
	case 3:
		--output;
		*output = (char)((input | BYTE_MARK) & BYTE_MASK);
		input >>= 6;
	case 2:
		--output;
		*output = (char)((input | BYTE_MARK) & BYTE_MASK);
		input >>= 6;
	case 1: --output; *output = (char)(input | FIRST_BYTE_MARK[*length]);
	}
}

// 0x1E3A68
int
TiXmlBase::IsAlpha(unsigned char anyByte, TiXmlEncoding encoding)
{
	if (anyByte < 127)
		return isalpha(anyByte);
	return 1; // not ASCII: taken as a letter
}

// 0x1E3A98
int
TiXmlBase::IsAlphaNum(unsigned char anyByte, TiXmlEncoding encoding)
{
	if (anyByte < 127)
		return isalnum(anyByte);
	return 1;
}

// 0x1E3AC8
void
TiXmlParsingData::Stamp(const char *now, TiXmlEncoding encoding)
{
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 186, now);

	if (tabsize < 1)
		return;

	int row = cursor.row;
	int col = cursor.col;
	const char *p = stamp;
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 198, p);

	while (p < now) {
		switch (*p) {
		case 0: return;
		case '\r':
			++row;
			col = 0;
			++p;
			if (*p == '\n')
				++p;
			break;
		case '\n':
			++row;
			col = 0;
			++p;
			if (*p == '\r')
				++p;
			break;
		case '\t':
			++p;
			col = (col / tabsize + 1) * tabsize;
			break;
		case (char)0xEF:
			if (encoding == TIXML_ENCODING_UTF8) {
				if (*(p + 1) && *(p + 2)) {
					// these have no width
					if (*(p + 1) == (char)0xBB && *(p + 2) == (char)0xBF)
						p += 3;
					else if (*(p + 1) == (char)0xBF && *(p + 2) == (char)0xBE)
						p += 3;
					else if (*(p + 1) == (char)0xBF && *(p + 2) == (char)0xBF)
						p += 3;
					else {
						p += 3;
						++col;
					}
				}
			} else {
				++p;
				++col;
			}
			break;
		default:
			if (encoding == TIXML_ENCODING_UTF8) {
				int step = TiXmlBase::utf8ByteTable[*(const unsigned char *)p];
				if (step == 0)
					step = 1;
				p += step;
				++col;
			} else {
				++p;
				++col;
			}
			break;
		}
	}
	cursor.row = row;
	cursor.col = col;
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 292, cursor.row >= -1);
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 293, cursor.col >= -1);
	stamp = p;
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 295, stamp);
}

// 0x1E3D28
const char *
TiXmlBase::SkipWhiteSpace(const char *p, TiXmlEncoding encoding)
{
	if (!p || !*p)
		return nil;
	if (encoding == TIXML_ENCODING_UTF8) {
		while (*p) {
			// the byte order marks of Microsoft
			if (*(p + 0) == (char)0xEF && *(p + 1) == (char)0xBB && *(p + 2) == (char)0xBF) {
				p += 3;
				continue;
			} else if (*(p + 0) == (char)0xEF && *(p + 1) == (char)0xBF && *(p + 2) == (char)0xBE) {
				p += 3;
				continue;
			} else if (*(p + 0) == (char)0xEF && *(p + 1) == (char)0xBF && *(p + 2) == (char)0xBF) {
				p += 3;
				continue;
			}
			if (IsWhiteSpace(*p) || *p == '\n' || *p == '\r')
				++p;
			else
				break;
		}
	} else {
		while (*p && IsWhiteSpace(*p) || *p == '\n' || *p == '\r')
			++p;
	}
	return p;
}

// 0x1E3ED8
const char *
TiXmlBase::ReadName(const char *p, TiXmlString *name, TiXmlEncoding encoding)
{
	*name = "";
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 384, p);

	// starts with a letter or an underscore; then also digits, hyphens, points and colons
	if (p && *p && (IsAlpha((unsigned char)*p, encoding) || *p == '_')) {
		while (
			p && *p && (IsAlphaNum((unsigned char)*p, encoding) || *p == '_' || *p == '-' || *p == '.' || *p == ':')) {
			*name += *p;
			++p;
		}
		return p;
	}
	return nil;
}

// 0x1E4010
const char *
TiXmlBase::GetEntity(const char *p, char *value, int *length, TiXmlEncoding encoding)
{
	TiXmlString ent; // not used
	int i;
	*length = 0;

	if (*(p + 1) && *(p + 1) == '#' && *(p + 2)) {
		unsigned long ucs = 0;
		int delta = 0;
		unsigned int mult = 1;

		if (*(p + 2) == 'x') {
			if (!*(p + 3))
				return nil;
			const char *q = p + 3;
			q = strchr(q, ';');
			if (!q || !*q)
				return nil;
			delta = q - p;
			--q;
			while (*q != 'x') {
				if (*q >= '0' && *q <= '9')
					ucs += mult * (*q - '0');
				else if (*q >= 'a' && *q <= 'f')
					ucs += mult * (*q - 'a' + 10);
				else if (*q >= 'A' && *q <= 'F')
					ucs += mult * (*q - 'A' + 10);
				else
					return nil;
				mult *= 16;
				--q;
			}
		} else {
			if (!*(p + 2))
				return nil;
			const char *q = p + 2;
			q = strchr(q, ';');
			if (!q || !*q)
				return nil;
			delta = q - p;
			--q;
			while (*q != '#') {
				if (*q >= '0' && *q <= '9')
					ucs += mult * (*q - '0');
				else
					return nil;
				mult *= 10;
				--q;
			}
		}
		if (encoding == TIXML_ENCODING_UTF8)
			ConvertUTF32ToUTF8(ucs, value, length);
		else {
			*value = (char)ucs;
			*length = 1;
		}
		return p + delta + 1;
	}

	for (i = 0; i < NUM_ENTITY; ++i) {
		if (strncmp(entity[i].str, p, entity[i].strLength) == 0) {
			TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 492, strlen( entity[i].str ) == entity[i].strLength);
			*value = entity[i].chr;
			*length = 1;
			return p + entity[i].strLength;
		}
	}

	*value = *p; // length stays 0: the sign is left out
	return p + 1;
}

// 0x1E42D0
bool
TiXmlBase::StringEqual(const char *p, const char *tag, bool ignoreCase, TiXmlEncoding encoding)
{
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 510, p);
	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 511, tag);
	if (!p || !*p) {
		TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 514, 0);
		return false;
	}

	const char *q = p;
	if (ignoreCase) {
		while (*q && *tag && ToLower(*q, encoding) == ToLower(*tag, encoding)) {
			++q;
			++tag;
		}
		if (*tag == 0)
			return true;
	} else {
		while (*q && *tag && *q == *tag) {
			++q;
			++tag;
		}
		if (*tag == 0)
			return true;
	}
	return false;
}

// 0x1E4468
const char *
TiXmlBase::ReadText(const char *p, TiXmlString *text, bool trimWhiteSpace, const char *endTag, bool caseInsensitive,
	TiXmlEncoding encoding)
{
	*text = "";
	if (!trimWhiteSpace || !condenseWhiteSpace) {
		// all of it
		while (p && *p && !StringEqual(p, endTag, caseInsensitive, encoding)) {
			int len;
			char cArr[4] = { 0, 0, 0, 0 };
			p = GetChar(p, cArr, &len, encoding);
			text->append(cArr, len);
		}
	} else {
		bool whitespace = false;

		p = SkipWhiteSpace(p, encoding);
		while (p && *p && !StringEqual(p, endTag, caseInsensitive, encoding)) {
			if (*p == '\r' || *p == '\n') {
				whitespace = true;
				++p;
			} else if (IsWhiteSpace(*p)) {
				whitespace = true;
				++p;
			} else {
				// one space for all in front of the next word
				if (whitespace) {
					*text += ' ';
					whitespace = false;
				}
				int len;
				char cArr[4] = { 0, 0, 0, 0 };
				p = GetChar(p, cArr, &len, encoding);
				if (len == 1)
					*text += cArr[0];
				else
					text->append(cArr, len);
			}
		}
	}
	return p + strlen(endTag);
}

// 0x1E47E0
const char *
TiXmlDocument::Parse(const char *p, TiXmlParsingData *prevData, TiXmlEncoding encoding)
{
	ClearError();

	if (!p || !*p) {
		SetError(TIXML_ERROR_DOCUMENT_EMPTY, nil, nil, TIXML_ENCODING_UNKNOWN);
		return nil;
	}

	location.Clear();
	if (prevData) {
		location.row = prevData->cursor.row;
		location.col = prevData->cursor.col;
	} else {
		location.row = 0;
		location.col = 0;
	}
	TiXmlParsingData data(p, TabSize(), location.row, location.col);
	location = data.Cursor();

	if (encoding == TIXML_ENCODING_UNKNOWN) {
		if (*(p + 0) && *(p + 0) == (char)0xEF && *(p + 1) && *(p + 1) == (char)0xBB && *(p + 2) &&
			*(p + 2) == (char)0xBF)
			encoding = TIXML_ENCODING_UTF8;
	}

	p = SkipWhiteSpace(p, encoding);
	if (!p) {
		SetError(TIXML_ERROR_DOCUMENT_EMPTY, nil, nil, TIXML_ENCODING_UNKNOWN);
		return nil;
	}

	while (p && *p) {
		TiXmlNode *node = Identify(p, encoding);
		if (node) {
			p = node->Parse(p, &data, encoding);
			LinkEndChild(node);
		} else
			break;

		if (encoding == TIXML_ENCODING_UNKNOWN && node->ToDeclaration()) {
			TiXmlDeclaration *dec = node->ToDeclaration();
			const char *enc = dec->Encoding();
			TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 740, enc);

			if (*enc == 0)
				encoding = TIXML_ENCODING_UTF8;
			else if (StringEqual(enc, "UTF-8", true, TIXML_ENCODING_UNKNOWN))
				encoding = TIXML_ENCODING_UTF8;
			else if (StringEqual(enc, "UTF8", true, TIXML_ENCODING_UNKNOWN))
				encoding = TIXML_ENCODING_UTF8;
			else
				encoding = TIXML_ENCODING_LEGACY;
		}

		p = SkipWhiteSpace(p, encoding);
	}
	return p;
}

// 0x1E4AA0
void
TiXmlDocument::SetError(int err, const char *pError, TiXmlParsingData *data, TiXmlEncoding encoding)
{
	// the first error counts
	if (error)
		return;

	TIXML_ASSERT("tinyxml/tinyxmlparser.cpp", 765, err > 0 && err < TIXML_ERROR_STRING_COUNT);
	error = true;
	errorId = err;
	errorDesc = errorString[errorId];

	errorLocation.Clear();
	if (pError && data) {
		data->Stamp(pError, encoding);
		errorLocation = data->Cursor();
	}
}

// 0x1E4B80
TiXmlNode *
TiXmlNode::Identify(const char *p, TiXmlEncoding encoding)
{
	TiXmlNode *returnNode = nil;

	p = SkipWhiteSpace(p, encoding);
	if (!p || !*p || *p != '<')
		return nil;

	TiXmlDocument *doc = GetDocument();
	p = SkipWhiteSpace(p, encoding);
	if (!p || !*p)
		return nil;

	const char *xmlHeader = "<?xml";
	const char *commentHeader = "<!--";
	const char *dtdHeader = "<!";

	if (StringEqual(p, xmlHeader, true, encoding))
		returnNode = new TiXmlDeclaration();
	else if (StringEqual(p, commentHeader, false, encoding))
		returnNode = new TiXmlComment();
	else if (StringEqual(p, dtdHeader, false, encoding))
		returnNode = new TiXmlUnknown();
	else if (IsAlpha(*(p + 1), encoding) || *(p + 1) == '_')
		returnNode = new TiXmlElement("");
	else
		returnNode = new TiXmlUnknown();

	if (returnNode)
		returnNode->parent = this; // so it can report errors
	else if (doc)
		doc->SetError(TIXML_ERROR_OUT_OF_MEMORY, nil, nil, TIXML_ENCODING_UNKNOWN);
	return returnNode;
}

// 0x1E4DA8
const char *
TiXmlElement::Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding)
{
	p = SkipWhiteSpace(p, encoding);
	TiXmlDocument *document = GetDocument();

	if (!p || !*p) {
		if (document)
			document->SetError(TIXML_ERROR_PARSING_ELEMENT, nil, nil, encoding);
		return nil;
	}

	if (data) {
		data->Stamp(p, encoding);
		location = data->Cursor();
	}

	if (*p != '<') {
		if (document)
			document->SetError(TIXML_ERROR_PARSING_ELEMENT, p, data, encoding);
		return nil;
	}

	p = SkipWhiteSpace(p + 1, encoding);

	const char *pErr = p;
	p = ReadName(p, &value, encoding);
	if (!p || !*p) {
		if (document)
			document->SetError(TIXML_ERROR_FAILED_TO_READ_ELEMENT_NAME, pErr, data, encoding);
		return nil;
	}

	TiXmlString endTag("</");
	endTag += value;
	endTag += ">";

	// the attributes, up to the end of the tag
	while (p && *p) {
		pErr = p;
		p = SkipWhiteSpace(p, encoding);
		if (!p || !*p) {
			if (document)
				document->SetError(TIXML_ERROR_READING_ATTRIBUTES, pErr, data, encoding);
			return nil;
		}
		if (*p == '/') {
			// an empty tag
			++p;
			if (*p != '>') {
				if (document)
					document->SetError(TIXML_ERROR_PARSING_EMPTY, p, data, encoding);
				return nil;
			}
			return p + 1;
		} else if (*p == '>') {
			// the contents, then the end tag
			++p;
			p = ReadValue(p, data, encoding);
			if (!p || !*p)
				return nil;

			if (StringEqual(p, endTag.c_str(), false, encoding)) {
				p += endTag.length();
				return p;
			} else {
				if (document)
					document->SetError(TIXML_ERROR_READING_END_TAG, p, data, encoding);
				return nil;
			}
		} else {
			TiXmlAttribute *attrib = new TiXmlAttribute();
			if (!attrib) {
				if (document)
					document->SetError(TIXML_ERROR_OUT_OF_MEMORY, pErr, data, encoding);
				return nil;
			}

			attrib->SetDocument(document);
			const char *pErr = p;
			p = attrib->Parse(p, data, encoding);

			if (!p || !*p) {
				if (document)
					document->SetError(TIXML_ERROR_PARSING_ELEMENT, pErr, data, encoding);
				delete attrib;
				return nil;
			}

			// the same name twice
			TiXmlAttribute *node = attributeSet.Find(attrib->Name());
			if (node) {
				node->SetValue(attrib->Value());
				delete attrib;
				return nil;
			}

			attributeSet.Add(attrib);
		}
	}
	return p;
}

// 0x1E5218
const char *
TiXmlElement::ReadValue(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding)
{
	TiXmlDocument *document = GetDocument();

	const char *pWithWhiteSpace = p;
	p = SkipWhiteSpace(p, encoding);
	while (p && *p) {
		if (*p != '<') {
			TiXmlText *textNode = new TiXmlText("");
			if (!textNode) {
				if (document)
					document->SetError(TIXML_ERROR_OUT_OF_MEMORY, nil, nil, encoding);
				return nil;
			}

			if (TiXmlBase::IsWhiteSpaceCondensed())
				p = textNode->Parse(p, data, encoding);
			else
				p = textNode->Parse(pWithWhiteSpace, data, encoding);

			if (!textNode->Blank())
				LinkEndChild(textNode);
			else
				delete textNode;
		} else {
			// a new element or the end tag
			if (StringEqual(p, "</", false, encoding))
				return p;
			else {
				TiXmlNode *node = Identify(p, encoding);
				if (node) {
					p = node->Parse(p, data, encoding);
					LinkEndChild(node);
				} else
					return nil;
			}
		}
		p = SkipWhiteSpace(p, encoding);
	}

	if (!p)
		if (document)
			document->SetError(TIXML_ERROR_READING_ELEMENT_VALUE, nil, nil, encoding);
	return p;
}

// 0x1E5458
const char *
TiXmlUnknown::Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding)
{
	TiXmlDocument *document = GetDocument();
	p = SkipWhiteSpace(p, encoding);

	if (data) {
		data->Stamp(p, encoding);
		location = data->Cursor();
	}
	if (!p || !*p || *p != '<') {
		if (document)
			document->SetError(TIXML_ERROR_PARSING_UNKNOWN, p, data, encoding);
		return nil;
	}
	++p;
	value = "";

	while (p && *p && *p != '>') {
		value += *p;
		++p;
	}

	if (!p)
		if (document)
			document->SetError(TIXML_ERROR_PARSING_UNKNOWN, nil, nil, encoding);
	if (*p == '>')
		return p + 1;
	return p;
}

// 0x1E55C8
const char *
TiXmlComment::Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding)
{
	TiXmlDocument *document = GetDocument();
	value = "";

	p = SkipWhiteSpace(p, encoding);

	if (data) {
		data->Stamp(p, encoding);
		location = data->Cursor();
	}
	const char *startTag = "<!--";
	const char *endTag = "-->";

	if (!StringEqual(p, startTag, false, encoding)) {
		document->SetError(TIXML_ERROR_PARSING_COMMENT, p, data, encoding);
		return nil;
	}
	p += strlen(startTag);
	p = ReadText(p, &value, false, endTag, false, encoding);
	return p;
}

// 0x1E56E8
const char *
TiXmlAttribute::Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding)
{
	p = SkipWhiteSpace(p, encoding);
	if (!p || !*p)
		return nil;

	if (data) {
		data->Stamp(p, encoding);
		location = data->Cursor();
	}

	const char *pErr = p;
	p = ReadName(p, &name, encoding);
	if (!p || !*p) {
		if (document)
			document->SetError(TIXML_ERROR_READING_ATTRIBUTES, pErr, data, encoding);
		return nil;
	}
	p = SkipWhiteSpace(p, encoding);
	if (!p || !*p || *p != '=') {
		if (document)
			document->SetError(TIXML_ERROR_READING_ATTRIBUTES, p, data, encoding);
		return nil;
	}

	++p;
	p = SkipWhiteSpace(p, encoding);
	if (!p || !*p) {
		if (document)
			document->SetError(TIXML_ERROR_READING_ATTRIBUTES, p, data, encoding);
		return nil;
	}

	const char *end;
	if (*p == '\'') {
		++p;
		end = "\'";
		p = ReadText(p, &value, false, end, false, encoding);
	} else if (*p == '"') {
		++p;
		end = "\"";
		p = ReadText(p, &value, false, end, false, encoding);
	} else {
		// without quotes: up to a space or the end of the tag
		value = "";
		while (p && *p && !IsWhiteSpace(*p) && *p != '\n' && *p != '\r' && *p != '/' && *p != '>') {
			value += *p;
			++p;
		}
	}
	return p;
}

// 0x1E5910
const char *
TiXmlText::Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding encoding)
{
	value = "";
	if (data) {
		data->Stamp(p, encoding);
		location = data->Cursor();
	}
	bool ignoreWhite = true;

	const char *end = "<";
	p = ReadText(p, &value, ignoreWhite, end, false, encoding);
	if (p)
		return p - 1; // the '<' stays
	return nil;
}

// 0x1E59C8
const char *
TiXmlDeclaration::Parse(const char *p, TiXmlParsingData *data, TiXmlEncoding _encoding)
{
	p = SkipWhiteSpace(p, _encoding);
	TiXmlDocument *document = GetDocument();
	if (!p || !*p || !StringEqual(p, "<?xml", true, _encoding)) {
		if (document)
			document->SetError(TIXML_ERROR_PARSING_DECLARATION, nil, nil, _encoding);
		return nil;
	}
	if (data) {
		data->Stamp(p, _encoding);
		location = data->Cursor();
	}
	p += 5;

	version = "";
	encoding = "";
	standalone = "";

	while (p && *p) {
		if (*p == '>') {
			++p;
			return p;
		}

		p = SkipWhiteSpace(p, _encoding);
		if (StringEqual(p, "version", true, _encoding)) {
			TiXmlAttribute attrib;
			p = attrib.Parse(p, data, _encoding);
			version = attrib.Value();
		} else if (StringEqual(p, "encoding", true, _encoding)) {
			TiXmlAttribute attrib;
			p = attrib.Parse(p, data, _encoding);
			encoding = attrib.Value();
		} else if (StringEqual(p, "standalone", true, _encoding)) {
			TiXmlAttribute attrib;
			p = attrib.Parse(p, data, _encoding);
			standalone = attrib.Value();
		} else {
			// something else: over it
			while (p && *p && *p != '>' && !IsWhiteSpace(*p))
				++p;
		}
	}
	return nil;
}

// 0x1E5DD8
bool
TiXmlText::Blank() const
{
	for (unsigned int i = 0; i < value.length(); i++)
		if (!IsWhiteSpace(value[i]))
			return false;
	return true;
}
