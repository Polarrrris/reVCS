// cDeviceManager (0x144e60-0x145080)
#include "tostring.h"
#include "devicemanager.h"

cDeviceManager::cDeviceManager()
{
	for (int32 i = 0; i < 2; i++)
		m_controllers[i] = new cJoyPad(i);
}

cDeviceManager::~cDeviceManager() { Close(); }

bool
cDeviceManager::Open()
{
	for (int32 i = 0; i < 2; i++)
		if (!m_controllers[i]->Open())
			return false;
	return true;
}

void
cDeviceManager::Close()
{
	for (int32 i = 0; i < 2; i++)
		m_controllers[i]->Close();
}

void
cDeviceManager::Update()
{
	for (int32 i = 0; i < 2; i++)
		m_controllers[i]->Update();
}
