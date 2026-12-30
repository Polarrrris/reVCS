// Writing and reading of the larger types in the messages of the network game (0x1B1B20 to 0x1B20F3, new in VCS, a
// remainder of the PSP version). Names ours
#include "netped.h"
#include "basestring.h"

void
cNetWriter::Write(const CVector &v)
{
	WriteFloat(v.x);
	WriteFloat(v.y);
	WriteFloat(v.z);
}

void
cNetWriter::Write(const CVector2D &v)
{
	WriteFloat(v.x);
	WriteFloat(v.y);
}

void
cNetWriter::Write(const CRGBA &colour)
{
	WriteUint8(colour.r);
	WriteUint8(colour.g);
	WriteUint8(colour.b);
	WriteUint8(colour.a);
}

void
cNetWriter::Write(const base::cStringT<char> &s) // up to 255 characters
{
	WriteUint8(s.m_length);
	for (const char *p = s.begin(); p != s.end(); ++p)
		WriteUint8(*p);
}

void
cNetReader::Read(CVector &v)
{
	v.x = ReadFloat();
	v.y = ReadFloat();
	v.z = ReadFloat();
}

void
cNetReader::Read(CVector2D &v)
{
	v.x = ReadFloat();
	v.y = ReadFloat();
}

void
cNetReader::Read(base::cStringT<char> &s)
{
	s.resize(ReadUint8(), ' ');
	for (char *p = s.begin(); p != s.end(); ++p)
		*p = ReadUint8();
}

void
cNetReader::Read(CRGBA &colour)
{
	colour.r = ReadUint8();
	colour.g = ReadUint8();
	colour.b = ReadUint8();
	colour.a = ReadUint8();
}
