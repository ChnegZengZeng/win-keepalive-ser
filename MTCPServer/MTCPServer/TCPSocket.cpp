#include "pch.h"
#include "TCPSocket.h"
TCPSocket::TCPSocket(Type t, SOCKET s) : tp_(t), sock_(s)
{
}

TCPSocket::~TCPSocket()
{
	::closesocket(sock_);
	sock_ = INVALID_SOCKET;
}
