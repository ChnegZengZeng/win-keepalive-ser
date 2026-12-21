#include "pch.h"
#include "SocketOverlapped.h"

SocketOverlapped::SocketOverlapped()
{
	data_.op_ = Unknown;
	memset(&data_.ol_, 0, sizeof(OVERLAPPED));
}

SocketOverlapped::SocketOverlapped(OpType op)
{
	data_.op_ = op;
	memset(&data_.ol_, 0, sizeof(OVERLAPPED));
}
