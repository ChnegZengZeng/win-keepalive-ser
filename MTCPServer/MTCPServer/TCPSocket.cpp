#include "pch.h"
#include "TCPSocket.h"

//可能提前销毁,以和iocp解绑
bool TCPSocket::Destroy()
{
	if (sock_ != INVALID_SOCKET && tp_ != Invalid)
	{
		if(::closesocket(sock_) == SOCKET_ERROR) {
			return false;// 处理关闭套接字错误
		}
		tp_ = Invalid;
		sock_ = INVALID_SOCKET;
	}

	return true;
}
TCPSocket::TCPSocket(Type t, SOCKET s) : tp_(t), sock_(s)
{
}

TCPSocket::~TCPSocket()
{
	Destroy();
}


SOCKET TCPSocket::GetNativeSocket()
{
	return sock_;
}

bool TCPSocket::CloseSocket()
{
	Destroy();
	return false;
}
