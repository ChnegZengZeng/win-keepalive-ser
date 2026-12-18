#pragma once
#include "TCPSocket.h"
class OrderedMemoryPool;
//读写功能套接字
class StreamSocket : public TCPSocket
{
public:
	StreamSocket(SOCKET s);
	virtual ~StreamSocket() = default;

	bool PostRead();
	bool PostWrite();
	void SetRemoteAddr(std::string ip, std::string port);
	std::string RemoteAddrDesc();
public:
	std::unique_ptr<OrderedMemoryPool> memPoolRead_, memPoolWrite_;//关联的内存池
	std::string remoteAddrDesc_;
};

