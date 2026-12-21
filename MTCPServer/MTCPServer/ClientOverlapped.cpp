#include "pch.h"
#include "ClientOverlapped.h"

ClientOverlapped::ClientOverlapped(OpType type): SocketOverlapped(type)
{
	buffer = std::make_unique<char[]>(8 * 1024);
	wsaBuf.buf = buffer.get();
	wsaBuf.len = 8 * 1024;
	memset(wsaBuf.buf, 0, 8 * 1024);
}
