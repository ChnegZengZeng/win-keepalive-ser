#pragma once
#include "MTCP.h"
#include <memory>

struct TCPSocket;
//套接字完成标识,是通用套接字标识,他标识了绑定IOCP的套接字关联的key信息
class SocketCompletionKey
{
protected:
	std::unique_ptr<TCPSocket> socketHandle_;//绑定套接字时的关联key
public:
	SocketCompletionKey();
	virtual ~SocketCompletionKey();

	bool SetSocketHandle(std::unique_ptr<TCPSocket> socketHandle);
	std::unique_ptr<TCPSocket>& SocketHandle();
	SOCKET GetNativeSocket();
};

