// The camera of the network game (new in VCS, a remainder of the PSP version): two messages and the Lua functions; see
// netlua.h
#include "formats.h"
#include "notext.h"
#include "netlua.h"
#include "netmessages.h"
#include "camera.h"

static cNetMessageType gNetMsgSetFixedCamera("SETFIXEDCAMERA", 21);
static cNetMessageType gNetMsgRestoreCamera("RESTORECAMERA", 22);

struct tNetFixedCameraMessage : public tNetMessageStart { // size 0x1C
	tNetVector m_pos; // 0x4
	tNetVector m_target; // 0x10
	tNetFixedCameraMessage(const tNetVector &pos, const tNetVector &target)
		: tNetMessageStart(sizeof(tNetFixedCameraMessage), gNetMsgSetFixedCamera), m_pos(pos), m_target(target)
	{
	}
};
struct tNetRestoreCameraMessage : public tNetMessageStart { // size 6
	uint16 m_bJumpCut : 1; // 0x4
	tNetRestoreCameraMessage(bool jumpCut)
		: tNetMessageStart(sizeof(tNetRestoreCameraMessage), gNetMsgRestoreCamera), m_bJumpCut(jumpCut)
	{
	}
};

static int32
CameraFadeIn(lua_State *L)
{
	float time = luaL_checknumber(L, 1);
	if (lua_gettop(L) >= 2) {
		uint32 colour = LuaToColour(L, 2);
		TheCamera.SetFadeColour(colour >> 24, colour >> 16, colour >> 8);
	}
	TheCamera.Fade(time, FADE_IN);
	TheCamera.ProcessFade();
	return 0;
}

static int32
CameraFadeOut(lua_State *L)
{
	float time = luaL_checknumber(L, 1);
	if (lua_gettop(L) >= 2) {
		uint32 colour = LuaToColour(L, 2);
		TheCamera.SetFadeColour(colour >> 24, colour >> 16, colour >> 8);
	}
	TheCamera.Fade(time, FADE_OUT);
	TheCamera.ProcessFade();
	return 0;
}

static int32
IsCameraFading(lua_State *L)
{
	lua_pushboolean(L, TheCamera.GetFadingStatusForScript());
	return 1;
}

static void
ProcessSetFixedCamera(const tNetFixedCameraMessage &message, int32 player, const tNetTime &time, bool b)
{
	TheCamera.SetCamPositionForFixedMode(message.m_pos, CVector(0.0f, 0.0f, 0.0f));
	TheCamera.TakeControlNoEntity(message.m_target, INTERPOLATION, 1);
}

static int32
SetFixedCamera(lua_State *L)
{
	int32 n = lua_gettop(L);
	CVector pos = LuaToVector(L, 1, true);
	CVector target = LuaToVector(L, 2, true);
	tNetFixedCameraMessage message(pos, target);
	if (n >= 3) {
		LuaToPlayer(L, 3);
		return 1;
	}
	ProcessSetFixedCamera(message, 0, tNetTime(), false);
	return 1;
}

static void
ProcessRestoreCamera(const tNetRestoreCameraMessage &message, int32 player, const tNetTime &time, bool b)
{
	if (message.m_bJumpCut)
		TheCamera.RestoreWithJumpCut();
	else
		TheCamera.Restore();
}

static int32
RestoreCamera(lua_State *L)
{
	int32 n = lua_gettop(L);
	tNetRestoreCameraMessage message(lua_tonumber(L, 1) != 0.0f);
	if (n >= 2)
		LuaToPlayer(L, 2);
	ProcessRestoreCamera(message, 0, tNetTime(), false);
	return 1;
}

static const luaL_reg gCameraFunctions[] = {
	// 0x4AAC74
	{ "CameraFadeIn", CameraFadeIn },
	{ "CameraFadeOut", CameraFadeOut },
	{ "IsCameraFading", IsCameraFading },
	{ "SetFixedCamera", SetFixedCamera },
	{ "RestoreCamera", RestoreCamera },
	{ nil, nil },
};
