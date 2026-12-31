// Calls to the programs of the second processor (Sony's library)
#pragma once
#include "types.h"
struct sceSifClientData {
	int32 rpc[9];
	void *serve; // 0x24
	int32 unk[2];
};
extern "C" {
void sceSifInitRpc(uint32 mode);
int sceSifBindRpc(sceSifClientData *client, uint32 id, uint32 mode);
int sceSifCallRpc(sceSifClientData *client, uint32 function, uint32 mode, void *send, int sendSize, void *receive,
	int receiveSize, void (*end)(void *), void *endParam);
void sceSifWriteBackDCache(void *start, void *end); // as the table's AddToQueue
}
