#pragma once
#include "WinSock2.h"
struct TCPSocket
{
	enum Type { Listen = 0, Client, Invalid } tp_;
	SOCKET sock_;

	bool Destroy();
	TCPSocket(Type t, SOCKET s);
	virtual ~TCPSocket();

public:

	bool SetSocketHandle(std::unique_ptr<TCPSocket> socketHandle);
	std::unique_ptr<TCPSocket>& SocketHandle();
	SOCKET GetNativeSocket();
	bool CloseSocket();
};
