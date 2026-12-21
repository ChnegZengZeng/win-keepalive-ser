#include "pch.h"
#include "TCPSocket.h"
#include "ListenSocket.h"
#include "OrderedMemoryPool.h"
#include "AcceptorSession.h"
#include "AcceptorOverlapped.h"
//调用基类的拷贝构造,构造基类部分内存
ListenSocket::ListenSocket(SOCKET s) : TCPSocket(TCPSocket::Type::Listen, s)
, memPool_(std::make_unique<OrderedMemoryPool>(SocketOverlapped::OpType::Accept))
, port_(0)
{
}

bool ListenSocket::StartListen(uint16_t port, int backlog)
{
	SOCKET listenS = sock_;
	//1 设置可重用套接字
	int reuse = 1;
	if (SOCKET_ERROR == setsockopt(listenS, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char*>(&reuse), sizeof(reuse))) {
		std::string log{ "SO_REUSEADDR err!!!" };
		return false;
	}
	// 2. 绑定监听套接字和地址,端口
	sockaddr_in local_addr{};
	local_addr.sin_family = AF_INET;
	local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	local_addr.sin_port = htons(port);
	if (::bind(listenS, reinterpret_cast<sockaddr*>(&local_addr), sizeof(local_addr)) == SOCKET_ERROR) {
		std::string log(std::format("bind err!!! {}", WSAGetLastError()));
		return false;
	}
	// 3. 开始监听
	if (::listen(listenS, backlog) == SOCKET_ERROR) {
		std::string log(std::format("listen err!!! {}", WSAGetLastError()));
		return false;
	}
	// 4. 加载AcceptEx等扩展函数指针
	if (!LoadExtensionFunctions()) {
		std::string log{ "load extension functions err!!!" };
		return false;
	}
    return true;
}

bool ListenSocket::PostAcceptEx()
{
	auto listenS = sock_;
    for (int i = 0; i < 1; i++) {
        SOCKET stream_socket = ::WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
        if (stream_socket == INVALID_SOCKET) {
            std::string log("new accept socket err!!!");
            return false;
        }

        auto* ol = dynamic_cast<AcceptorOverlapped*>(memPool_->AllocOverlapped());
		if (nullptr == ol) return false;

		ol->streamSock_ = stream_socket;
        if (!OrderedMemoryPool::IsValidOverlapped(*memPool_, ol)) {
            throw std::runtime_error("alloc Accept PeerOVERLAPPED error");
        }
        //printf("new PeerOVERLAPPED {%p}\n", ol);

        DWORD bytesReceived = 0;
        BOOL ret = lpfnAcceptEx(listenS, ol->streamSock_,
			ol->addrBuf, 0,//缓冲区地址addrBuf，不接收额外数据(0)
            sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16, //本地和远程地址长度
			&bytesReceived, &ol->data_.ol_);//建立连接时接收字节数(和远程地址|本地地址顺序排列在缓冲区, overlapped地址
        if (ret == FALSE && ::WSAGetLastError() != ERROR_IO_PENDING) {
            std::string log(std::format("{}", ::WSAGetLastError()));
            memPool_->ReleaseOverlapped(ol);
            throw std::runtime_error("lpfnAcceptEx error");
        }
    }
	return true;
}

bool ListenSocket::LoadExtensionFunctions()
{
	auto listenS = sock_;
    if (listenS == INVALID_SOCKET) {
        std::string log{ "invalid acceptor socket" };
        return false;
    }
    // 5. 加载AcceptEx扩展函数,异步的带数据的连接接收函数,接收时要自己分配一个SOCKET
    GUID guidAcceptEx = WSAID_ACCEPTEX, guidGetAcceptExSockaddrs = WSAID_GETACCEPTEXSOCKADDRS;
    DWORD dwBytes = 0;

    DWORD bytes;
    if (WSAIoctl(
		listenS,//监听套接字
        SIO_GET_EXTENSION_FUNCTION_POINTER,
        &guidAcceptEx, sizeof(guidAcceptEx),
        &lpfnAcceptEx, sizeof(lpfnAcceptEx),
        &dwBytes, NULL, NULL
    ) == SOCKET_ERROR) {
        throw std::runtime_error(std::format("WSAIoctl for AcceptEx Failed:{}", WSAGetLastError()));
    }

    if (WSAIoctl(listenS,
        SIO_GET_EXTENSION_FUNCTION_POINTER,
        const_cast<GUID*>(&guidGetAcceptExSockaddrs),
        sizeof(guidGetAcceptExSockaddrs),
        &lpfnGetAcceptExSockaddrs,
        sizeof(lpfnGetAcceptExSockaddrs),
        &bytes,
        nullptr,
        nullptr) == SOCKET_ERROR) {
        throw std::runtime_error(std::format("WSAIoctl for GetAcceptExSockaddrs Failed:{}", WSAGetLastError()));
    }
    return true;
}

bool ListenSocket::CleanSocket(SocketOverlapped* pol)
{
	memPool_->ReleaseOverlapped(pol);
	return true;
}
