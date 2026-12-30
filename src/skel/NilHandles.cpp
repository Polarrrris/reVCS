// Script commands whose handle (ped, vehicle, object) names nothing: the original uses the pointer without a test in
// these commands. The PC would stop there. Here such a command does nothing, gives zeroes as a result, and the log gets
// one line for each script and command. Called at one place, CRunningScript::ProcessOneCommand; every other nil pointer
// still stops the program. The table is read from the machine code of the original (walk of all handlers with GetAt =
// nil); commands that test the pointer themselves are not in it.
#include "skel.h"
#include "pools.h"
#include "script.h"
struct sNilRow {
	int16 command;
	const char *name;
	int8 numParams;
	// kind and number of the parameter: p0 = the first one is a ped, v vehicle, o object; capital letter: the original
	// uses it only in some cases, so the command runs as it is after the line in the log
	const char *handles;
	// "" none, F/T condition false/true, = condition "parameter 2 is 0", one 0 for each value that is stored, N = a
	// handle that names nothing
	const char *result;
};
static const sNilRow aRows[] = {
#include "nilhandles.inc"
};
static struct {
	char script[8];
	int16 command;
} gSaid[256];
static uint32 gNumSaid;

static bool
NamesNothing(char kind, int32 handle)
{
	kind |= 0x20;
	if (kind == 'p')
		return CPools::GetPedPool()->GetAt(handle) == nil;
	if (kind == 'v')
		return CPools::GetVehiclePool()->GetAt(handle) == nil;
	return CPools::GetObjectPool()->GetAt(handle) == nil;
}

static void
Say(CRunningScript *script, const sNilRow &row, const char *handle, uint32 ip)
{
	for (uint32 i = 0; i < gNumSaid; i++)
		if (gSaid[i].command == row.command && strncmp(gSaid[i].script, script->m_abScriptName, 8) == 0)
			return;
	if (gNumSaid < ARRAY_SIZE(gSaid)) {
		memcpy(gSaid[gNumSaid].script, script->m_abScriptName, 8);
		gSaid[gNumSaid++].command = row.command;
	}
	printf("NIL HANDLE: picture %u script %.8s@%u command %03X %s: parameter %d (%s) = %d names nothing, %s\n",
		gNumPictures, script->m_abScriptName, ip, row.command, row.name, handle[1] - '0' + 1,
		(handle[0] | 0x20) == 'p'       ? "ped"
			: (handle[0] | 0x20) == 'v' ? "vehicle"
										: "object",
		ScriptParams[handle[1] - '0'],
		handle[0] & 0x20 ? "command left out" : "command runs all the same (the original does not always use it)");
	fflush(stdout);
}

bool
SkipNilHandle(CRunningScript *script, int32 command) // true: the command is done
{
	static int16 index[1400]; // row + 1
	if (index[0] == 0) {
		index[0] = -1;
		for (uint32 i = 0; i < ARRAY_SIZE(aRows); i++)
			index[aRows[i].command] = i + 1;
	}
	if ((uint32)command >= ARRAY_SIZE(index) || index[command] <= 0)
		return false;
	const sNilRow &row = aRows[index[command] - 1];
	uint32 ip = script->m_nIp; // the parameters are read again by the command itself if it runs
	script->CollectParameters(&ip, row.numParams);
	const char *nothing = nil;
	for (const char *h = row.handles; *h; h += 2)
		// small letters count first
		if (NamesNothing(h[0], ScriptParams[h[1] - '0']) && (nothing == nil || !(nothing[0] & 0x20)))
			nothing = h;
	if (nothing == nil)
		return false;
	Say(script, row, nothing, script->m_nIp - 2);
	if (!(nothing[0] & 0x20))
		return false;
	script->m_nIp = ip;
	int32 n = 0;
	bool isZero = ScriptParams[1] == 0;
	for (const char *r = row.result; *r; r++)
		if (*r == 'F' || *r == 'T' || *r == '=')
			script->UpdateCompareFlag(*r == 'T' || (*r == '=' && isZero));
		else
			ScriptParams[n++] = *r == 'N' ? -1 : 0;
	if (n)
		script->StoreParameters(&script->m_nIp, n);
	return true;
}
