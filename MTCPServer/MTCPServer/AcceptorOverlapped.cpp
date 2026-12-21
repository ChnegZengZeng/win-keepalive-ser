#include "pch.h"
#include "AcceptorOverlapped.h"

AcceptorOverlapped::AcceptorOverlapped():
	SocketOverlapped(OpType::Accept)
	, streamSock_(INVALID_SOCKET)
{
	memset(addrBuf, 0, sizeof(addrBuf));
}
