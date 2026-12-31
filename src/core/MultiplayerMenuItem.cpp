// CUSTOM_ITEM_MULTIPLAYER (0x42d508-0x42d670): left over from the PSP, shows nothing
#include "tinyxml.h"
#include "tostring.h"
#include "custommenuitems.h"
#include "multiplayer.h"

cMultiplayerMenuItem::cMultiplayerMenuItem() { cMultiplayer::Instance()->OpenMenu(); }

cMultiplayerMenuItem::~cMultiplayerMenuItem() {}

void
cMultiplayerMenuItem::Draw()
{
	cMultiplayer::Instance()->DrawMenu();
}
void
cMultiplayerMenuItem::DrawFocused()
{
	cMultiplayer::Instance()->DrawMenu();
}
void
cMultiplayerMenuItem::Update()
{
	cMultiplayer::Instance()->UpdateMenu();
}
bool
cMultiplayerMenuItem::Load(TiXmlElement *element)
{
	return cMenuItem::Load(element) != 0;
}
