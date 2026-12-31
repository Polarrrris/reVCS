// The Lua machine of the network game (new in VCS, a remainder of the PSP version); see netlua.h. Message and Report
// are functions of Lua's own lua.c with another place for the text. Names ours
#include "tostring.h"
#include "netlua.h"

cLuaRunner::cLuaRunner() : m_state(nil) {}

static void
Message(const char *program, const char *text)
{
	if (program)
		cLuaRunner::Instance()->Print(program + base::cStringT<char>(": "));
	cLuaRunner::Instance()->Print(text + base::cStringT<char>("\r\n"));
}

static int32
Report(int32 status)
{
	if (status) {
		const char *text = lua_tostring(cLuaRunner::Instance()->m_state, -1);
		if (text == nil)
			text = "(error with no message)";
		Message("gta3", text);
		lua_pop(cLuaRunner::Instance()->m_state, 1);
	}
	return status;
}

void
cLuaRunner::Run(const base::cStringT<char> &script)
{
	Report(lua_dostring(m_state, script.m_data));
}
