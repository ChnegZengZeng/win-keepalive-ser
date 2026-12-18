#include "pch.h"
#include "AcceptOverlapped.h"

AcceptOverlapped::AcceptOverlapped():
	Overlapped(OpType::Accept)
	, streamSock_(INVALID_SOCKET)
{
	memset(addrBuf, 0, sizeof(addrBuf));
}
