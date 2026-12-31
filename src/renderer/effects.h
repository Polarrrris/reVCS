// 2d effects (lights, steam, sun glare) and what the drawing code of CEntity calls
#pragma once
#include "animblend.h"
#include "effect2d.h"
#include "rgba.h"
#include "clock.h"
#include "timecycle.h"
#include "coronas.h"
#include "shadows.h"
#include "camera.h"
enum {
	LIGHT_ON,
	LIGHT_ON_NIGHT,
	LIGHT_FLICKER,
	LIGHT_FLICKER_NIGHT,
	LIGHT_FLASH1,
	LIGHT_FLASH1_NIGHT,
	LIGHT_FLASH2,
	LIGHT_FLASH2_NIGHT,
	LIGHT_FLASH3,
	LIGHT_FLASH3_NIGHT,
	LIGHT_RANDOM_FLICKER,
	LIGHT_RANDOM_FLICKER_NIGHT,
	LIGHT_SPECIAL,
	LIGHT_BRIDGE_FLASH1,
	LIGHT_BRIDGE_FLASH2
};
enum {
	LIGHTFLAG_LOSCHECK = 1,
	LIGHTFLAG_FOG_NORMAL = 2,
	LIGHTFLAG_FOG_ALWAYS = 4,
	LIGHTFLAG_HIDE_OBJECT = 8,
	LIGHTFLAG_LONG_DIST = 16,
	LIGHTFLAG_FOG = LIGHTFLAG_FOG_NORMAL | LIGHTFLAG_FOG_ALWAYS
};

#include "particleobject.h"
#include "bridge.h"
#include "pointlights.h"
#include "specialfx.h"
#include "pickups.h"
#include "trafficlights.h"
extern RslTexture *gpShadowExplosionTex, *gpShadowPedTex;
#include "occlusion.h"
