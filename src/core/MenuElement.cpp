// What all items of the menu pages have (0x279ab8-0x27a4d0); names ours
#include "tinyxml.h"
#include "menuitem.h"
#include "math_vu.h"
extern "C" int atoi(const char *s);
extern "C" double atof(const char *s);

cMenuElement::cMenuElement() : m_name(""), m_x(0), m_y(0), m_width(0), m_height(0), m_scale(1.0f), m_bVisible(true) {}
cMenuElement::~cMenuElement() {}

// <name>text</name> <position X= Y=/> <visible value=/> <size width= height=/> <scale>1.0</scale>; the names of the
// tags come from a table
bool
cMenuElement::Load(TiXmlElement *element)
{
	TiXmlElement *child = element->FirstChildElement(GetMenuTag(MENUTAG_NAME, 0).c_str());
	m_name = _STL::string(child->FirstChild()->Value());
	child = element->FirstChildElement(GetMenuTag(MENUTAG_POSITION, 0).c_str());
	int32 x, y;
	x = atoi(child->Attribute("X"));
	y = atoi(child->Attribute("Y"));
	m_x = x;
	m_y = y;
	child = element->FirstChildElement(GetMenuTag(MENUTAG_VISIBLE, 0).c_str());
	if (child) {
		x = atoi(child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str()));
		m_bVisible = x != 0;
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_SIZE, 0).c_str());
	x = atoi(child->Attribute(GetMenuTag(MENUTAG_WIDTH, 0).c_str()));
	y = atoi(child->Attribute(GetMenuTag(MENUTAG_HEIGHT, 0).c_str()));
	m_width = x;
	m_height = y;
	child = element->FirstChildElement(GetMenuTag(MENUTAG_SCALE, 0).c_str());
	if (child && child->FirstChild())
		m_scale = FMax(0.0f, FMin(1.0f, atof(child->FirstChild()->Value())));
	return true;
}
