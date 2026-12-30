// TinyXML: nodes, elements, attributes, the document (tinyxml.cpp)
#define TIXML_DIR "tinyxml/"
#include "tinyxml.h"
#include "cdfile.h"

extern "C" int sprintf(char *, const char *, ...);

bool TiXmlBase::condenseWhiteSpace = true; // 0x489160

// 0x3874A0
void
TiXmlBase::PutString(const TiXmlString &str, TiXmlOutStream *stream)
{
	TiXmlString buffer;
	PutString(str, &buffer);
	*stream << buffer;
}

// 0x3874F8
void
TiXmlBase::PutString(const TiXmlString &str, TiXmlString *outString)
{
	int i = 0;
	while (i < (int)str.length()) {
		unsigned char c = (unsigned char)str[i];
		if (c == '&' && i < (int)str.length() - 2 && str[i + 1] == '#' && str[i + 2] == 'x') {
			// a character given as a hexadecimal number: copied as it is, up to the semicolon (which the next round
			// takes)
			while (i < (int)str.length() - 1) {
				outString->append(str.c_str() + i, 1);
				++i;
				if (str[i] == ';')
					break;
			}
		} else if (c == '&') {
			outString->append(entity[0].str, entity[0].strLength);
			++i;
		} else if (c == '<') {
			outString->append(entity[1].str, entity[1].strLength);
			++i;
		} else if (c == '>') {
			outString->append(entity[2].str, entity[2].strLength);
			++i;
		} else if (c == '\"') {
			outString->append(entity[3].str, entity[3].strLength);
			++i;
		} else if (c == '\'') {
			outString->append(entity[4].str, entity[4].strLength);
			++i;
		} else if (c < 32) {
			char buf[32];
			sprintf(buf, "&#x%02X;", (unsigned)(c & 0xff));
			outString->append(buf, strlen(buf));
			++i;
		} else {
			*outString += (char)c;
			++i;
		}
	}
}

// 0x3877F8
TiXmlBase::StringToBuffer::StringToBuffer(const TiXmlString &str)
{
	buffer = new char[str.length() + 1];
	if (buffer)
		strcpy(buffer, str.c_str());
}

// 0x387868
TiXmlBase::StringToBuffer::~StringToBuffer() { delete[] buffer; }

// 0x3878B8
TiXmlNode::TiXmlNode(NodeType _type)
{
	parent = nil;
	type = _type;
	firstChild = nil;
	lastChild = nil;
	prev = nil;
	next = nil;
}

// 0x387930
TiXmlNode::~TiXmlNode()
{
	TiXmlNode *node = firstChild;
	TiXmlNode *temp = nil;
	while (node) {
		temp = node;
		node = node->next;
		delete temp;
	}
}

// 0x3879C8
void
TiXmlNode::CopyTo(TiXmlNode *target) const
{
	target->SetValue(value.c_str());
	target->userData = userData;
}

// 0x387A20
void
TiXmlNode::Clear()
{
	TiXmlNode *node = firstChild;
	TiXmlNode *temp = nil;
	while (node) {
		temp = node;
		node = node->next;
		delete temp;
	}
	firstChild = nil;
	lastChild = nil;
}

// 0x387A88
TiXmlNode *
TiXmlNode::LinkEndChild(TiXmlNode *node)
{
	node->parent = this;
	node->prev = lastChild;
	node->next = nil;
	if (lastChild)
		lastChild->next = node;
	else
		firstChild = node;
	lastChild = node;
	return node;
}

// 0x387AD0
TiXmlNode *
TiXmlNode::FirstChild(const char *_value) const
{
	for (TiXmlNode *node = firstChild; node; node = node->next)
		if (node->SValue() == TiXmlString(_value))
			return node;
	return nil;
}

// 0x387B50
TiXmlNode *
TiXmlNode::NextSibling(const char *_value) const
{
	for (TiXmlNode *node = next; node; node = node->next)
		if (node->SValue() == TiXmlString(_value))
			return node;
	return nil;
}

// 0x387BC8
TiXmlElement *
TiXmlNode::FirstChildElement() const
{
	for (TiXmlNode *node = FirstChild(); node; node = node->NextSibling())
		if (node->ToElement())
			return node->ToElement();
	return nil;
}

// 0x387C38
TiXmlElement *
TiXmlNode::NextSiblingElement(const char *_value) const
{
	for (TiXmlNode *node = NextSibling(_value); node; node = node->NextSibling(_value))
		if (node->ToElement())
			return node->ToElement();
	return nil;
}

// 0x387CB0
TiXmlDocument *
TiXmlNode::GetDocument() const
{
	for (const TiXmlNode *node = this; node; node = node->parent)
		if (node->ToDocument())
			return node->ToDocument();
	return nil;
}

// 0x387D08
TiXmlElement::TiXmlElement(const char *_value) : TiXmlNode(ELEMENT)
{
	firstChild = lastChild = nil;
	value = _value;
}

// 0x387D70
TiXmlElement::~TiXmlElement() { ClearThis(); }

// 0x387DC8
void
TiXmlElement::ClearThis()
{
	Clear();
	while (attributeSet.First()) {
		TiXmlAttribute *node = attributeSet.First();
		attributeSet.Remove(node);
		delete node;
	}
}

// 0x387E40
const char *
TiXmlElement::Attribute(const char *name) const
{
	const TiXmlAttribute *node = attributeSet.Find(name);
	if (node)
		return node->Value();
	return nil;
}

// 0x387EB0
void
TiXmlElement::SetAttribute(const char *name, const char *_value)
{
	TiXmlAttribute *node = attributeSet.Find(name);
	if (node) {
		node->SetValue(_value);
		return;
	}
	TiXmlAttribute *attrib = new TiXmlAttribute(name, _value);
	if (attrib)
		attributeSet.Add(attrib);
	else {
		TiXmlDocument *document = GetDocument();
		if (document)
			document->SetError(TIXML_ERROR_OUT_OF_MEMORY, nil, nil, TIXML_ENCODING_UNKNOWN);
	}
}

// 0x387FD8
void
TiXmlElement::StreamOut(TiXmlOutStream *stream) const
{
	*stream << "<" << value;
	for (const TiXmlAttribute *attrib = attributeSet.First(); attrib; attrib = attrib->Next()) {
		*stream << " ";
		attrib->StreamOut(stream);
	}
	if (firstChild) {
		*stream << ">";
		for (TiXmlNode *node = firstChild; node; node = node->NextSibling())
			node->StreamOut(stream);
		*stream << "</" << value << ">";
	} else
		*stream << " />";
}

// 0x388140
void
TiXmlElement::CopyTo(TiXmlElement *target) const
{
	TiXmlNode::CopyTo(target);
	for (const TiXmlAttribute *attribute = attributeSet.First(); attribute; attribute = attribute->Next())
		target->SetAttribute(attribute->Name(), attribute->Value());
	for (TiXmlNode *node = firstChild; node; node = node->NextSibling())
		target->LinkEndChild(node->Clone());
}

// 0x388210
TiXmlNode *
TiXmlElement::Clone() const
{
	TiXmlElement *clone = new TiXmlElement(Value());
	if (!clone)
		return nil;
	CopyTo(clone);
	return clone;
}

// 0x388288
TiXmlDocument::TiXmlDocument() : TiXmlNode(DOCUMENT)
{
	tabsize = 4;
	ClearError();
}

// 0x388308
TiXmlDocument::TiXmlDocument(const char *documentName) : TiXmlNode(DOCUMENT)
{
	tabsize = 4;
	value = documentName;
	ClearError();
}

// 0x3883A8
bool
TiXmlDocument::LoadFile(TiXmlEncoding encoding)
{
	StringToBuffer buf(value);
	if (buf.buffer && LoadFile(buf.buffer, encoding))
		return true;
	return false;
}

// 0x388428
bool
TiXmlDocument::LoadFile(const char *filename, TiXmlEncoding encoding)
{
	Clear();
	location.Clear();
	value = filename;
	cUmdFile *file = UmdOpen(value.c_str());
	if (file) {
		long length = UmdGetSize(file);
		if (length == 0) {
			UmdClose(file);
			return false;
		}
		TiXmlString data;
		data.reserve(length + 2);
		char *buf = new char[length + 2];
		UmdRead(file, buf, length);
		//! @bug one too far: the byte behind the text stays as it was
		buf[length + 1] = 0;
		data += buf;
		delete[] buf;
		UmdClose(file);
		Parse(data.c_str(), nil, encoding);
		if (Error())
			return false;
		return true;
	}
	BREAKPOINT();
	SetError(TIXML_ERROR_OPENING_FILE, nil, nil, TIXML_ENCODING_UNKNOWN);
	return false;
}

// 0x3885F0
void
TiXmlDocument::CopyTo(TiXmlDocument *target) const
{
	TiXmlNode::CopyTo(target);
	target->error = error;
	target->errorDesc = errorDesc.c_str();
	for (TiXmlNode *node = firstChild; node; node = node->NextSibling())
		target->LinkEndChild(node->Clone());
}

// 0x388680
TiXmlNode *
TiXmlDocument::Clone() const
{
	TiXmlDocument *clone = new TiXmlDocument();
	if (!clone)
		return nil;
	CopyTo(clone);
	return clone;
}

// 0x3886D8
void
TiXmlDocument::StreamOut(TiXmlOutStream *out) const
{
	for (const TiXmlNode *node = FirstChild(); node; node = node->NextSibling()) {
		node->StreamOut(out);
		// one element at the top is enough
		if (node->ToElement())
			break;
	}
}

// 0x388738
const TiXmlAttribute *
TiXmlAttribute::Next() const
{
	// the start of the ring has no name and no value
	if (next->value.empty() && next->name.empty())
		return nil;
	return next;
}

// 0x388780
void
TiXmlAttribute::StreamOut(TiXmlOutStream *stream) const
{
	if (value.find('\"') != TiXmlString::npos) {
		PutString(name, stream);
		*stream << "=" << "'";
		PutString(value, stream);
		*stream << "'";
	} else {
		PutString(name, stream);
		*stream << "=" << "\"";
		PutString(value, stream);
		*stream << "\"";
	}
}

// 0x388880
void
TiXmlComment::StreamOut(TiXmlOutStream *stream) const
{
	*stream << "<!--";
	*stream << value;
	*stream << "-->";
}

// 0x3888F0
void
TiXmlComment::CopyTo(TiXmlComment *target) const
{
	TiXmlNode::CopyTo(target);
}

// 0x388910
TiXmlNode *
TiXmlComment::Clone() const
{
	TiXmlComment *clone = new TiXmlComment();
	if (!clone)
		return nil;
	CopyTo(clone);
	return clone;
}

// 0x388978
void
TiXmlText::StreamOut(TiXmlOutStream *stream) const
{
	PutString(value, stream);
}

// 0x388998
void
TiXmlText::CopyTo(TiXmlText *target) const
{
	TiXmlNode::CopyTo(target);
}

// 0x3889B8
TiXmlNode *
TiXmlText::Clone() const
{
	TiXmlText *clone = new TiXmlText("");
	if (!clone)
		return nil;
	CopyTo(clone);
	return clone;
}

// 0x388A48
void
TiXmlDeclaration::StreamOut(TiXmlOutStream *stream) const
{
	*stream << "<?xml ";
	if (!version.empty()) {
		*stream << "version=\"";
		PutString(version, stream);
		*stream << "\" ";
	}
	if (!encoding.empty()) {
		*stream << "encoding=\"";
		PutString(encoding, stream);
		*stream << "\" ";
	}
	if (!standalone.empty()) {
		*stream << "standalone=\"";
		PutString(standalone, stream);
		*stream << "\" ";
	}
	*stream << "?>";
}

// 0x388B68
void
TiXmlDeclaration::CopyTo(TiXmlDeclaration *target) const
{
	TiXmlNode::CopyTo(target);
	target->version = version;
	target->encoding = encoding;
	target->standalone = standalone;
}

// 0x388BC0
TiXmlNode *
TiXmlDeclaration::Clone() const
{
	TiXmlDeclaration *clone = new TiXmlDeclaration();
	if (!clone)
		return nil;
	CopyTo(clone);
	return clone;
}

// 0x388C58
void
TiXmlUnknown::StreamOut(TiXmlOutStream *stream) const
{
	*stream << "<" << value << ">";
}

// 0x388CC8
void
TiXmlUnknown::CopyTo(TiXmlUnknown *target) const
{
	TiXmlNode::CopyTo(target);
}

// 0x388CE8
TiXmlNode *
TiXmlUnknown::Clone() const
{
	TiXmlUnknown *clone = new TiXmlUnknown();
	if (!clone)
		return nil;
	CopyTo(clone);
	return clone;
}

// 0x388D50
TiXmlAttributeSet::TiXmlAttributeSet()
{
	sentinel.next = &sentinel;
	sentinel.prev = &sentinel;
}

// 0x388DC0
TiXmlAttributeSet::~TiXmlAttributeSet()
{
	TIXML_ASSERT("tinyxml/tinyxml.cpp", 1264, sentinel.next == &sentinel);
	TIXML_ASSERT("tinyxml/tinyxml.cpp", 1265, sentinel.prev == &sentinel);
}

// 0x388E58
void
TiXmlAttributeSet::Add(TiXmlAttribute *addMe)
{
	TIXML_ASSERT("tinyxml/tinyxml.cpp", 1271, !Find( addMe->Name() )); // no name twice
	addMe->next = &sentinel;
	addMe->prev = sentinel.prev;
	sentinel.prev->next = addMe;
	sentinel.prev = addMe;
}

// 0x388ED8
void
TiXmlAttributeSet::Remove(TiXmlAttribute *removeMe)
{
	for (TiXmlAttribute *node = sentinel.next; node != &sentinel; node = node->next) {
		if (node == removeMe) {
			node->prev->next = node->next;
			node->next->prev = node->prev;
			node->next = nil;
			node->prev = nil;
			return;
		}
	}
	TIXML_ASSERT("tinyxml/tinyxml.cpp", 1295, 0); // not there
}

// 0x388F48
TiXmlAttribute *
TiXmlAttributeSet::Find(const char *name) const
{
	for (TiXmlAttribute *node = sentinel.next; node != &sentinel; node = node->next)
		if (node->name == TiXmlString(name))
			return node;
	return nil;
}
