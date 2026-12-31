// CUSTOM_ITEM_CONTROLPAD (0x42db68-0x4300e0): the picture of the pad with the texts for the buttons
#include "custommenuitems.h"
#include "menu.h"
#include "menunames.h"
#include "tinyxml.h"
#include "preferences.h"
#include "render.h"
#include "texlist.h"
#include "text.h"
#include "font.h"
#include "messages.h"
#include "pad.h"

cControlPadMenuItem::cControlPadMenuItem()
	: m_dictionary(""), m_textureName(""), m_texture(nil), m_numConfigs(1), m_config(0)
{
}

sPadPicture &
sPadPicture::operator=(const sPadPicture &other)
{
	config = other.config;
	x = other.x;
	y = other.y;
	width = other.width;
	height = other.height;
	texture = other.texture;
	textureName = other.textureName;
	return *this;
}

cControlPadMenuItem::~cControlPadMenuItem()
{
	if (m_texture)
		m_texture = nil;
	for (uint32 i = 0; i < m_pictures.size(); i++) {
		sPadPicture picture = m_pictures[i]; // a copy: the change is lost
		if (picture.texture)
			picture.texture = nil;
	}
	m_pictures.erase_elements();
	m_texts.erase_elements();
}

void
cControlPadMenuItem::Draw()
{
	SetTextState();
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, m_texture->raster);
	CRect padRect(m_x, m_y, m_x + m_width, m_y + m_height);
	CSprite2d::DrawRect(padRect, CRGBA(255, 255, 255, 255));
	sPadPicture picture = m_pictures[m_config];
	if (picture.texture && picture.texture->raster) {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, picture.texture->raster);
		float left = m_x + picture.x;
		float top = m_y + picture.y;
		CRect rect(left, top, left + picture.width * 0.5f, m_y + picture.y + picture.height);
		CSprite2d::DrawRect(rect, CRGBA(255, 255, 255, 255));
	}
	for (uint32 i = 0; i < m_texts.size(); i++) {
		sPadText text = m_texts[i];
		if (text.config == m_config) {
			uint16 string[256];
			UnicodeStrcpy(string, TheText.Get(text.key));
			CMessages::InsertPlayerControlKeysInString(string);
			float x, y, right, bottom;
			if (text.justify == 0) {
				right = 475.0f;
				CFont::SetJustify(TEXT_LEFT);
				x = m_x + m_width + text.x;
				y = m_y + text.y;
				bottom = y + 10.0f;
			} else if (text.justify == 1) {
				CFont::SetJustify(TEXT_CENTRE);
				x = m_x + text.x;
				y = m_y + text.y;
				right = x + m_width;
				bottom = y + 10.0f;
			} else if (text.justify == 2) {
				CFont::SetJustify(TEXT_RIGHT);
				right = m_x + text.x;
				x = right - CFont::GetLineWidth(string, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true);
				y = m_y + text.y;
				bottom = y + 10.0f;
			}
			cTextRect rect(x, y, right, bottom);
			cColour colour = CFont::GetColour();
			CFont::PrintString(string, x, y, colour, rect, false);
		}
	}
}

void
cControlPadMenuItem::Next()
{
	if (m_config < m_numConfigs - 1)
		m_config++;
	else
		m_config = 0;
	SetValue(m_config);
}

void
cControlPadMenuItem::Previous()
{
	if (m_config == 0)
		m_config = m_numConfigs - 1;
	else
		m_config--;
	SetValue(m_config);
}

void
cControlPadMenuItem::UpdateValue()
{
	uint8 config = 0;
	switch (CPad::GetPad(0)->Mode) {
	case 0:
		if (cPreferences::Instance()->Get2C())
			config = 0;
		else
			config = 4;
		break;
	case 1:
		if (cPreferences::Instance()->Get2C())
			config = 1;
		else
			config = 5;
		break;
	case 2:
		if (cPreferences::Instance()->Get2C())
			config = 2;
		else
			config = 6;
		break;
	case 3:
		if (cPreferences::Instance()->Get2C())
			config = 3;
		else
			config = 7;
		break;
	}
	m_config = config;
}

bool
cControlPadMenuItem::Load(TiXmlElement *element)
{
	if (!cMenuItem::Load(element))
		return false;

	TiXmlElement *child;
	const char *text;
	child = element->FirstChildElement(GetMenuTag(MENUTAG_DICTIONARY, 0).c_str());
	m_dictionary = child->FirstChild()->Value();
	child = element->FirstChildElement(GetMenuTag(MENUTAG_TEXTURE, 0).c_str());
	m_textureName = child->FirstChild()->Value();
	child = element->FirstChildElement(GetMenuTag(MENUTAG_PAD_NUM_CONFIGS, 0).c_str());
	if (child) {
		text = child->Attribute(GetMenuTag(MENUTAG_VALUE, 0).c_str());
		if (text)
			m_numConfigs = atoi(text);
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_PAD_PICTURE, 0).c_str());
	while (child) {
		sPadPicture picture;
		picture.texture = nil;
		text = child->Attribute(GetMenuTag(MENUTAG_PAD_CONFIG, 0).c_str());
		if (text)
			picture.config = atoi(text);
		text = child->Attribute(GetMenuTag(MENUTAG_PAD_TEXTURE, 0).c_str());
		if (text)
			picture.textureName = text;
		text = child->Attribute("x");
		if (text)
			picture.x = atoi(text);
		text = child->Attribute("y");
		if (text)
			picture.y = atoi(text);
		text = child->Attribute(GetMenuTag(MENUTAG_WIDTH, 0).c_str());
		if (text)
			picture.width = atoi(text);
		text = child->Attribute(GetMenuTag(MENUTAG_HEIGHT, 0).c_str());
		if (text)
			picture.height = atoi(text);
		m_pictures.push_back(picture);
		child = child->NextSiblingElement(GetMenuTag(MENUTAG_PAD_PICTURE, 0).c_str());
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_PAD_TEXT, 0).c_str());
	while (child) {
		sPadText line;
		text = child->Attribute(GetMenuTag(MENUTAG_PAD_CONFIG, 0).c_str());
		if (text)
			line.config = atoi(text);
		text = child->Attribute("x");
		if (text)
			line.x = atoi(text);
		text = child->Attribute("y");
		if (text)
			line.y = atoi(text);
		text = child->Attribute(GetMenuTag(MENUTAG_PAD_TEXT_KEY, 0).c_str());
		if (text) {
			//! @bug one too many: the end of the text needs a place too
			if (strlen(text) > 8)
				return false;
			strcpy(line.key, text);
		}
		text = child->Attribute(GetMenuTag(MENUTAG_PAD_TEXT_JUSTIFY, 0).c_str());
		if (text)
			line.justify = atoi(text);
		m_texts.push_back(line);
		child = child->NextSiblingElement(GetMenuTag(MENUTAG_PAD_TEXT, 0).c_str());
	}
	child = element->FirstChildElement(GetMenuTag(MENUTAG_PAD_MARK, 0).c_str());
	while (child) {
		sPadPicture mark;
		mark.texture = nil;
		text = child->Attribute(GetMenuTag(MENUTAG_PAD_TEXTURE, 0).c_str());
		if (text)
			mark.textureName = text;
		text = child->Attribute("x");
		if (text)
			mark.x = atoi(text);
		text = child->Attribute("y");
		if (text)
			mark.y = atoi(text);
		text = child->Attribute(GetMenuTag(MENUTAG_WIDTH, 0).c_str());
		if (text)
			mark.width = atoi(text);
		text = child->Attribute(GetMenuTag(MENUTAG_HEIGHT, 0).c_str());
		if (text)
			mark.height = atoi(text);
		m_mark = mark;
		child = child->NextSiblingElement(GetMenuTag(MENUTAG_PAD_MARK, 0).c_str());
	}
	return true;
}

void
cControlPadMenuItem::LoadTextures()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot(m_dictionary.c_str()));
	m_texture = RslTextureRead(m_textureName.c_str(), m_textureName.c_str());
	for (uint32 i = 0; i < m_pictures.size(); i++)
		m_pictures[i].texture = RslTextureRead(m_pictures[i].textureName.c_str(), m_pictures[i].textureName.c_str());
	CTexListStore::PopCurrentTexList();
}
