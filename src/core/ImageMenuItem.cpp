// IMAGE_MENU_ITEM (0x1aad80-0x1ab6a0)
#include "menuitem.h"
#include "render.h"
#include "display.h"
#include "texlist.h"
#include "tinyxml.h"

cImageMenuItem::cImageMenuItem() : m_image(nil), m_dictionary(""), m_texture("") {}

cImageMenuItem::~cImageMenuItem()
{
	if (m_image)
		m_image = nil;
}

void
cImageMenuItem::Draw()
{
	cMenuItem::Draw();
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, m_image->raster);
	CRect rect(m_x, m_y, m_x + m_width, m_y + m_height);
	gGSDevice.SetWrap(1, 1);
	CRGBA colour = m_colour;
	CSprite2d::DrawRect(rect, colour);
}

void
cImageMenuItem::DrawFocused()
{
	cMenuItem::DrawFocused();
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, m_image->raster);
	CRect rect(m_x, m_y, m_x + m_width, m_y + m_height);
	gGSDevice.SetWrap(1, 1);
	CRGBA colour = m_focusColour;
	CSprite2d::DrawRect(rect, colour);
}

void
cImageMenuItem::Next()
{
}
void
cImageMenuItem::Previous()
{
}
void
cImageMenuItem::UpdateValue()
{
}

bool
cImageMenuItem::Load(TiXmlElement *element)
{
	if (!cMenuItem::Load(element))
		return false;
	TiXmlElement *child = element->FirstChildElement(GetMenuTag(0x9E, 0).c_str());
	m_dictionary = child->FirstChild()->Value();
	child = element->FirstChildElement(GetMenuTag(0x9F, 0).c_str());
	m_texture = child->FirstChild()->Value();
	return true;
}

void
cImageMenuItem::LoadTextures()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot(m_dictionary.c_str()));
	m_image = RslTextureRead(m_texture.c_str(), m_texture.c_str());
	CTexListStore::PopCurrentTexList();
}
