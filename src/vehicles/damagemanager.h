// CDamageManager
#pragma once
#include "types.h"
enum eDoors { DOOR_BONNET, DOOR_BOOT, DOOR_FRONT_LEFT, DOOR_FRONT_RIGHT, DOOR_REAR_LEFT, DOOR_REAR_RIGHT };
enum { ENGINE_STATUS_STEAM1 = 100, ENGINE_STATUS_STEAM2 = 150, ENGINE_STATUS_SMOKE = 200, ENGINE_STATUS_ON_FIRE = 225 };
enum eDoorStatus { DOOR_STATUS_OK, DOOR_STATUS_SMASHED, DOOR_STATUS_SWINGING, DOOR_STATUS_MISSING };
enum ePanelStatus { PANEL_STATUS_OK, PANEL_STATUS_SMASHED1, PANEL_STATUS_SMASHED2, PANEL_STATUS_MISSING };
enum eWheelStatus { WHEEL_STATUS_OK, WHEEL_STATUS_BURST, WHEEL_STATUS_MISSING };
enum eLightStatus { LIGHT_STATUS_OK, LIGHT_STATUS_BROKEN };
enum eLights { VEHLIGHT_FRONT_LEFT, VEHLIGHT_FRONT_RIGHT, VEHLIGHT_REAR_LEFT, VEHLIGHT_REAR_RIGHT };
enum tComponent {
	COMPONENT_DEFAULT,
	COMPONENT_WHEEL_FRONT_LEFT,
	COMPONENT_WHEEL_FRONT_RIGHT,
	COMPONENT_WHEEL_REAR_LEFT,
	COMPONENT_WHEEL_REAR_RIGHT,
	COMPONENT_DOOR_BONNET,
	COMPONENT_DOOR_BOOT,
	COMPONENT_DOOR_FRONT_LEFT,
	COMPONENT_DOOR_FRONT_RIGHT,
	COMPONENT_DOOR_REAR_LEFT,
	COMPONENT_DOOR_REAR_RIGHT,
	COMPONENT_PANEL_FRONT_LEFT,
	COMPONENT_PANEL_FRONT_RIGHT,
	COMPONENT_PANEL_REAR_LEFT,
	COMPONENT_PANEL_REAR_RIGHT,
	COMPONENT_PANEL_WINDSCREEN,
	COMPONENT_BUMPER_FRONT,
	COMPONENT_BUMPER_REAR
};
enum tComponentGroup {
	COMPGROUP_BUMPER,
	COMPGROUP_WHEEL,
	COMPGROUP_DOOR,
	COMPGROUP_BONNET,
	COMPGROUP_BOOT,
	COMPGROUP_PANEL,
	COMPGROUP_DEFAULT
};
class CDamageManager {
public: // size 0x1C ok
	float m_fWheelDamageEffect; // 0x00
	uint8 m_weakDoors;   // 0x04 ok, name ours: 1 the bonnet, 2 the boot: their damage goes one step further
	uint8 m_engineStatus;  // 0x05 ok
	uint8 m_wheelStatus[4];  // 0x06 ok
	uint8 m_doorStatus[6];  // 0x0A ok
	uint32 m_lightStatus;  // 0x10 ok
	uint32 m_panelStatus;  // 0x14 ok
	uint8 unk_18;   // 0x18 ok, 1 after the constructor
	CDamageManager()
	{
		ResetDamageStatus();
		m_fWheelDamageEffect = 0.65f;
		unk_18 = 1;
		m_weakDoors = 0;
	}
	void ResetDamageStatus();
	void FuckCarCompletely();
	bool ApplyDamage(tComponent component, float damage, float unused);
	bool GetComponentGroup(tComponent component, tComponentGroup *componentGroup, uint8 *subComp);
	void SetDoorStatus(int32 door, uint32 status);
	uint32 GetDoorStatus(int32 door);
	bool ProgressDoorDamage(uint8 door);
	void SetPanelStatus(int32 panel, uint32 status);
	int32 GetPanelStatus(int32 panel);
	bool ProgressPanelDamage(uint8 panel);
	void SetLightStatus(eLights light, uint32 status);
	int32 GetLightStatus(eLights light);
	void SetWheelStatus(int32 wheel, uint32 status);
	int32 GetWheelStatus(int32 wheel);
	bool ProgressWheelDamage(uint8 wheel);
	void SetEngineStatus(uint32 status);
	uint32 GetEngineStatus();
	bool ProgressEngineDamage(float unused);
	// The parts of an aeroplane, two bits for each in the word of the panels; names ours. The number is that of the
	// node (ePlaneNodes)
	void SetAeroplaneCompStatus(int32 component, uint32 status); // 0x3F4BC0
	int32 GetAeroplaneCompStatus(int32 component); // 0x3F4BF0
	bool ProgressAeroplaneDamage(uint8 component); // 0x3F4C08
};
