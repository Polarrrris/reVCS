// cVu0Program: a program for vector unit 0. Names ours, see stages.h
#include "vumath.h"
#include "stages.h"
#include "dma.h"

void DmaWait();    // 0x18A120

cVu0Program::cVu0Program(void *start, void *end, uint32 address) : cVuUpload(start, end, address, 1)
{
	this->start = (uint8 *)start;
	this->address = address;
}

void
cVu0Program::Load()
{
	DmaWaitVu0();
	DmaStartChain(list, 0x40);
}

void
cVu0Program::Wait()
{
	DmaWait();
}
