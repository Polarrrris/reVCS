// What the program needs in order to be linked and no group has written yet. Weak: as soon as a group writes one, that one counts. Only for the PC build; read from the machine code (address beside each).
// The second part ends the program with a message (PlatformPending, skel/Kernel.cpp): the network game of the PSP version, of which nothing starts in the PS2 program
#define WEAK __attribute__((weak))
#include "types.h"
#include "stlstring.h"
#include "netped.h"
#include "net2d.h"
#include "ped.h"
#include "train.h"
#include "multiplayer.h"
#include "dmaudio.h"
#include "musicmanager.h"
#include "texlist.h"
extern "C" void PlatformPending(const char *name);

// ctype.h of newlib, which the original's code reads directly (0x4CB270): 1 capital letter, 2 small letter, 4 digit, 8 space, 0x10 punctuation, 0x20 control, 0x40 hexadecimal, 0x80 blank
extern const char _ctype_[257];
const char _ctype_[257] = {
	0,	// EOF
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x28, 0x28, 0x28, 0x28, 0x28, 0x20, 0x20,
	0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
	(char)0x88, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
	0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
	0x10, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x10, 0x10, 0x10, 0x10, 0x10,
	0x10, 0x42, 0x42, 0x42, 0x42, 0x42, 0x42, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
	0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x10, 0x10, 0x10, 0x10, 0x20,
};

namespace _STL {
	WEAK void __stl_throw_length_error(const char *what) { PlatformPending(what); }	// 0x45F180 prints it, then 0x4604F0 ends the program
	template<class T> void _String_base<T>::_M_throw_length_error() const { __stl_throw_length_error("basic_string"); }	// 0x470F88
	template void _String_base<char>::_M_throw_length_error() const;
}
WEAK void *Net2dType() { return (void*)Net2dType; }	// 0x479D68
WEAK void *TextSpriteType() { return (void*)TextSpriteType; }	// 0x478918
WEAK CTrainNode *CTrain::GetNearestTrainNode(CVector pos) { return nil; }	// 0x3A6868, there are no trains
WEAK void cDMAudio::unk_2FAE10(int32 id, int32 time) { MusicManager.SetTrackPosition(id, time); }	// 0x2FAE10

// ---- only in the network game
#define PENDING(name) { PlatformPending(name); }
WEAK cNetGroup *cNetGroups::Find(int32 id) { PENDING("cNetGroups::Find") return nil; }	// 0x21BF50
WEAK void CPed::KillPedWithNetVehicle(CEntity *vehicle, float) PENDING("CPed::KillPedWithNetVehicle")	// 0x214BC0
WEAK void CNetHeli::PreRender() PENDING("CNetHeli::PreRender")
WEAK void CNetBoat::PreRender() PENDING("CNetBoat::PreRender")
WEAK void CNetBicycle::PreRender() PENDING("CNetBicycle::PreRender")
WEAK void CNetAirplane::PreRender() PENDING("CNetAirplane::PreRender")
void CNetBike::PreRender() PENDING("CNetBike::PreRender")	// 0x399FA0; not weak: the table of the class is made in the file with this function
