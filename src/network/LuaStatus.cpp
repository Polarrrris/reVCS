// What a result of the Lua library means (0x265288). Name ours; nothing in the released game calls it
#include "formats.h"
#include "notext.h"
#include "basestring.h"

enum { LUA_OK = 0, LUA_ERRRUN, LUA_ERRFILE, LUA_ERRSYNTAX, LUA_ERRMEM, LUA_ERRERR };

bool
CheckLuaStatus(int32 status, base::cStringT<char> *text)
{
	switch (status) {
	case LUA_OK: return true;
	case LUA_ERRRUN:
		if (text)
			*text = "Lua: Error while running chunk";
		return false;
	case LUA_ERRSYNTAX:
		if (text)
			*text = "Lua: Syntax error during pre-compilation";
		return false;
	case LUA_ERRMEM:
		if (text)
			*text = "Lua: Memory allocation error";
		return false;
	case LUA_ERRERR:
		if (text)
			*text = "Lua: Generic error or an error occurred while running the error handler";
		return false;
	case LUA_ERRFILE:
		if (text)
			*text = "Lua: Error occurred while opening file";
		return false;
	}
	if (text)
		*text = "Lua: Unknown error";
	return false;
}
