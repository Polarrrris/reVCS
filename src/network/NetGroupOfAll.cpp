// The group of a network game that every other player is in (0x3AA3D8 to 0x3AA5FF, new in VCS, a remainder of the PSP
// version). All names ours
#include "netplayers.h"

cNetGroupOfAll::cNetGroupOfAll(int32 id) : cNetGroup(id) {}

cNetGroupOfAll::~cNetGroupOfAll() {}

void
cNetGroupOfAll::AddPlayers()
{
	if (m_players.size() != cNetOtherPlayers::Instance()->GetNumPlayers() - 1)
		AddMissingPlayers();
}

void
cNetGroupOfAll::AddMissingPlayers()
{
	for (int32 i = 0; i < cNetOtherPlayers::Instance()->GetNumPlayers(); i++) {
		cNetOtherPlayer *player = cNetOtherPlayers::Instance()->Get(i);
		//! GUESS: a check of the debug version, of which the condition was left; which one is not known
		(void)(player != nil && player->GetNumber() != 0);
		if (player->GetNumber() != gNetGame.GetLocalPlayer()->GetNumber() && !HasPlayer(player->GetNumber()))
			AddPlayer(player->GetNumber());
	}
}

void
cNetGroupOfAll::Update(int32 active)
{
	cNetGroup::Update(active);
}

void
cNetGroupOfAll::Receive(int32 player, tNetTime time, cNetReader *reader)
{
	{
		CVector unused; //! GUESS: only the stack shows it
		cNetOtherPlayers::Instance()->Find(player)->SetTime();
	}
}
