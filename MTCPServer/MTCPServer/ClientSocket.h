#pragma once
#include "TCPSocket.h"
class OrderedMemoryPool;
//读写功能套接字
class ClientSocket : public TCPSocket
{
public:
	ClientSocket(SOCKET s);
	virtual ~ClientSocket() = default;

	bool PostRead();
	bool PostWrite();
	std::string RemoteAddrDesc();
	bool CleanSocket(SocketOverlapped* pol);
	bool SetRemoteAddrDesc(std::string desc) {remoteAddrDesc_ = desc;return true;}
public:
	std::unique_ptr<OrderedMemoryPool> memPoolRead_, memPoolWrite_;//关联的内存池
	std::string remoteAddrDesc_;
};

