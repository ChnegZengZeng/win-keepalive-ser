#pragma once
#include "TCPSocket.h"
#include <MSWSock.h>
class OrderedMemoryPool;
//接收套接字的原始操作封装
class AcceptSocket : public TCPSocket
{
public:
    AcceptSocket(SOCKET s);
    virtual ~AcceptSocket() = default;
    //socket操作辅助函数
    bool StartListen(uint16_t port,int backlog = SOMAXCONN);
    bool PostAcceptEx();//请求获得一个流式套接字对象
private:

    bool LoadExtensionFunctions();
public:
    LPFN_ACCEPTEX AcceptEx() { return lpfnAcceptEx; }
    LPFN_GETACCEPTEXSOCKADDRS GetAcceptExSockaddrs() { return lpfnGetAcceptExSockaddrs; }
public:
	uint32_t port_;
	//扩展函数指针
	LPFN_ACCEPTEX lpfnAcceptEx;
	LPFN_GETACCEPTEXSOCKADDRS lpfnGetAcceptExSockaddrs;
	std::unique_ptr<OrderedMemoryPool> memPool_;//关联的内存池
	std::string localAddrDesc_;
};

