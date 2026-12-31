// TinyXML: the texts of the errors (tinyxmlerror.cpp)
#define TIXML_DIR "tinyxml/"
#include "tinyxml.h"

const char *TiXmlBase::errorString[TIXML_ERROR_STRING_COUNT] = {
	// 0x488330
	"No error",
	"Error",
	"Failed to open file",
	"Memory allocation failed.",
	"Error parsing Element.",
	"Failed to read Element name",
	"Error reading Element value.",
	"Error reading Attributes.",
	"Error: empty tag.",
	"Error reading end tag.",
	"Error parsing Unknown.",
	"Error parsing Comment.",
	"Error parsing Declaration.",
	"Error document empty.",
	"Error null (0) or unexpected EOF found in input stream.",
};

bool
TiXmlDocument::Error() const // 0x2DC040
{
	return error;
}
