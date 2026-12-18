#pragma once
struct TCPSocket
{
	enum Type { Acceptor = 0, Stream } tp_;
	SOCKET sock_;
	TCPSocket(Type t, SOCKET s);
	virtual ~TCPSocket();
};
