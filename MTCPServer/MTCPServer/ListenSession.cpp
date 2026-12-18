#include "pch.h"
#include "AcceptOverlapped.h"
#include "ListenSession.h"
#include "AcceptSocket.h"
#include "TCPServer.h"


ListenSession::ListenSession(TCPSerIOCP* parent) : AsyncSocketIOSession()
	, parent_(parent)
{
	//1 创建监听套接字,并构造一个接受套接字对象,最终会成为套接字完成标识的一部分
	SOCKET s = ::WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
	//SetSocketHandle(std::make_unique<AcceptSocket>(s));
	std::unique_ptr<TCPSocket> sock = std::make_unique<AcceptSocket>(s);
	SetSocketHandle(std::move(sock));
}
void ListenSession::SetParent(TCPSerIOCP* parent)
{
	parent_ = parent;
}
//收到客户端连接: 参数一:接收标识，参数二：接收操作的重叠结构，即接收结果；参数三：数据传输字节数
bool ListenSession::OnAcceptCompleted(AcceptOverlapped* ol, DWORD bytesTransferred)
{
	//1 记录首次建立连接时间
    lastActivity_ = get_timestamp_ms();
	//2 保存客户端会话,
	AddClientSession(ol->streamSock_);
	//3 投递下一个
    auto *socket_handle =  static_cast<AcceptSocket*>(socketHandle_.get());
    if (socket_handle) {
        socket_handle->PostAcceptEx();
    }
    return true;
}

void ListenSession::RemoveClient(uint64_t session_id)
{
	std::unique_lock<std::shared_mutex> lock(clientSessionsMTX_);
	clientSessions_.erase(session_id);
}


void ListenSession::AddClientSession(SOCKET clientS)
{
	auto clientSession = std::make_shared<ClientSession>(clientS, shared_from_this());
	std::unique_lock<std::shared_mutex> lock(clientSessionsMTX_);
	uint64_t sid = clientSessions_.size();
	clientSession->SetSessionId(sid);

	//新客户端附加到IOCP上下文
	Global::iocpSer->GetIOContext().attachHandle((HANDLE)(clientSession->GetNativeSocket()), clientSession);
	clientSession->Start();
	//将客户端会话对象移动构建到集合中
	clientSessions_.emplace(sid, clientSession);
}

//void ListenSession::PostAccept()
//{
//    for (int i = 0; i < 1; i++) {
//        SOCKET clientSocket = ::WSASocket(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
//        if (clientSocket == INVALID_SOCKET) {
//            std::string log("new accept socket err!!!");
//            return;
//        }
//        auto &ol = memPool_->AllocOverlapped(PeerOVERLAPPED::Operate::Accept, clientSocket);
//        if (!OrderedMemoryPool::IsValid_PeerOVERLAPPED(ol)) {
//            throw std::runtime_error("alloc Accept PeerOVERLAPPED error");
//        }
//        //printf("new PeerOVERLAPPED {%p}\n", ol);
//
//        DWORD bytesReceived = 0;
//        BOOL ret = lpfnAcceptEx(socket_, ol.Socket(), ol.wsaBuf.buf, 0,
//            sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16, &bytesReceived, &ol.ol);
//        if (ret == FALSE && ::WSAGetLastError() != ERROR_IO_PENDING) {
//            std::string log(std::format("{}", ::WSAGetLastError()));
//            memPool_->ReleaseOverlapped(&ol);
//            throw std::runtime_error("lpfnAcceptEx error");
//        }
//    }
//
//    return;
//}

//bool ListenSession::LoadExtensionFunctions(SOCKET listenS_)
//{
//    socket_ = listenS_;
//   // 5. 加载AcceptEx扩展函数,异步的带数据的连接接收函数,接收时要自己分配一个SOCKET
//   GUID guidAcceptEx = WSAID_ACCEPTEX, guidGetAcceptExSockaddrs = WSAID_GETACCEPTEXSOCKADDRS;
//   DWORD dwBytes = 0;
//
//   DWORD bytes;
//   if (WSAIoctl(
//       socket_,//监听套接字
//       SIO_GET_EXTENSION_FUNCTION_POINTER,
//       &guidAcceptEx, sizeof(guidAcceptEx),
//       &lpfnAcceptEx, sizeof(lpfnAcceptEx),
//       &dwBytes, NULL, NULL
//   ) == SOCKET_ERROR) {
//       throw std::runtime_error(std::format("WSAIoctl for AcceptEx Failed:{}", WSAGetLastError()));
//   }
//
//   if (WSAIoctl(socket_,
//       SIO_GET_EXTENSION_FUNCTION_POINTER,
//       const_cast<GUID*>(&guidGetAcceptExSockaddrs),
//       sizeof(guidGetAcceptExSockaddrs),
//       &lpfnGetAcceptExSockaddrs,
//       sizeof(lpfnGetAcceptExSockaddrs),
//       &bytes,
//       nullptr,
//       nullptr) == SOCKET_ERROR) {
//       throw std::runtime_error(std::format("WSAIoctl for GetAcceptExSockaddrs Failed:{}", WSAGetLastError()));
//   }
//   return false;
//
//}

void ListenSession::Start()
{
    auto* acceptSock = static_cast<AcceptSocket*>(socketHandle_.get());
    if (acceptSock) {
        if (!acceptSock->StartListen(12306, 5)) {
            throw std::runtime_error(std::format("listen Failed! : {}", acceptSock->localAddrDesc_));
        }
		std::string log{ "新连接会话已就绪,可以投递accept" };
		acceptSock->PostAcceptEx();
    }
    return;
}

bool ListenSession::IsActive() const
{
    bool result;
    switch (state_)
    {
    case AsyncSocketIOSession::Active:
        result = true;
        break;
    case AsyncSocketIOSession::Closed:
    default:
        result = false;
        break;
    }
    return result;
}

//void ListenSession::OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err)
//{
//#if 0
//	if (err && err != ERROR_NETNAME_DELETED) {
//		std::string log = std::format("ListenSession::OnIOCompleted error: {}", err);
//		return;
//	}
//	//CONTAINING_RECORD宏的第一个参数是指向OVERLAPPED结构体的指针，
//// 第二个参数是包含OVERLAPPED结构体的结构体类型，第三个参数是OVERLAPPED结构体在包含结构体中的成员名称。
////返回值是一个指向包含结构体的指针，通过这个指针可以访问包含结构体中的其他成员。
//	Overlapped::OverlappedData* pData =
//		CONTAINING_RECORD(ol, Overlapped::OverlappedData, ol_);
//
//	// 通过 owner 恢复外层 Overlapped*（而不是直接做 CONTAINING_RECORD 到 Overlapped）
//	Overlapped* pOl = pData->owner.load(std::memory_order_acquire);
//	switch (pOl->data_.op_)
//	{
//	case Overlapped::OpType::Accept:
//	{
//		auto* acceptOl = dynamic_cast<AcceptOverlapped*>(pOl);
//		OnAcceptCompleted(acceptOl, bytesTransferred);
//	}
//	break;
//	case Overlapped::OpType::Read:
//	case Overlapped::OpType::Write:
//	default:
//	{
//		std::string errMsg{ "无效的IO完成" };
//	}
//		break;
//	}
//	return;
//#endif
//}

bool ListenSession::DealIOCompleted(DWORD bytesTransferred, Overlapped* pOl, DWORD err)
{
	switch (pOl->data_.op_)
	{
	case Overlapped::OpType::Accept:
	{
		auto* acceptOl = dynamic_cast<AcceptOverlapped*>(pOl);
		OnAcceptCompleted(acceptOl, bytesTransferred);
	}
	break;
	case Overlapped::OpType::Read:
	case Overlapped::OpType::Write:
	default:
	{
		std::string errMsg{ "接收会话不应该收到读写完成事件" };
	}
	break;
	}
	return false;
}
