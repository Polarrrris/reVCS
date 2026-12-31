// cShader: calls functions of the stages one after the other. Names ours, see stages.h
#include "vuprogram.h"

cShader::cShader(cStageList *stages) { m_stages = stages; }

cShader::~cShader() {}

sShaderFunction cShader::ms_calls[8]; // 0x64A0A8, size not known
uint32 cShader::ms_numCalls;  // 0x3D9BA4

void
cShader::Begin()
{
	ms_numCalls = 0;
}

void
cShader::AddStage(void *stage)
{
	void *data;
	uint32 function = m_stages->Find(stage, &data);
	if (function != 0xFFFFFFFF) {
		uint32 n = ms_numCalls;
		ms_calls[n].function = function;
		ms_calls[n].data = data;
		ms_numCalls = n + 1;
	}
}

// The functions are stored from the end
void
cShader::End()
{
	m_routine = VU_ADDRESS(gShaderRoutines[ms_numCalls]);
	sShaderFunction *to = (sShaderFunction *)&m_functions[5];
	sShaderFunction *from = &ms_calls[ms_numCalls - 1];
	for (uint32 i = 0; i < ms_numCalls; i++)
		*to-- = *from--;
	vif[1] = VIF_UNPACK(4, &vuDataShader);
	vif[0] = 0x01000101; // STCYCL
	tag = 0x60000004; // DMA: ret with 4 quadwords
}
