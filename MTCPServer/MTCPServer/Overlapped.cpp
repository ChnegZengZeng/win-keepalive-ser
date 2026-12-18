#include "pch.h"
#include "Overlapped.h"

Overlapped::Overlapped()
{
	data_.op_ = Unknown;
	memset(&data_.ol_, 0, sizeof(OVERLAPPED));
}

Overlapped::Overlapped(OpType op)
{
	data_.op_ = op;
	memset(&data_.ol_, 0, sizeof(OVERLAPPED));
}
