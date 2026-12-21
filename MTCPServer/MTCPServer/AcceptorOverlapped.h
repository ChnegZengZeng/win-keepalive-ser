#pragma once
#include "SocketOverlapped.h"
//接受套接字的IO重叠结构
class AcceptorOverlapped : public SocketOverlapped
{
public:
	SOCKET streamSock_;//预分配的客户端流式套接字
	char addrBuf[2 * (sizeof(sockaddr_in6) + 16)];
	
public:
	AcceptorOverlapped();
	virtual ~AcceptorOverlapped() = default;

	bool IsValid() const {
		//已分配,操作类型匹配,且拥有者就是this
		return streamSock_ != INVALID_SOCKET && !data_.IsFree.load() && data_.op_ == OpType::Accept && data_.owner.load() == this;
	}
};

