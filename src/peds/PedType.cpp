// The tables of the ped types and their statistics; the names of the two functions are ours
#include "tostring.h"
#include "ped.h"

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CPedType **CPedType::ms_apPedType; // 0x48A038

void
SetPedTypes(CPedType **types)
{
	CPedType::ms_apPedType = types;
} // 0x3DA438

void
unk_2E2A58()
{
}

CPedStats **CPedStats::ms_apPedStats; // 0x4CD320

void
SetPedStats(CPedStats **stats)
{
	CPedStats::ms_apPedStats = stats;
} // 0x3DA460
