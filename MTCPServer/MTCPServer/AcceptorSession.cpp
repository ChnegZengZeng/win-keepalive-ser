#include "pch.h"
#include "AcceptorOverlapped.h"
#include "AcceptorSession.h"
#include "ListenSocket.h"
#include <ws2tcpip.h>


AcceptorSession::AcceptorSession(TCPSerIOCP* parent) : AsyncSocketIOSession()
, parent_(parent)
{
	//1 创建监听套接字,并构造一个接受套接字对象,最终会成为套接字完成标识的一部分
	SOCKET s = ::WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
	//SetSocketHandle(std::make_unique<ListenSocket>(s));
	socketHandle_ = std::make_unique<ListenSocket>(s);
}
AcceptorSession::~AcceptorSession()
{
}
void AcceptorSession::SetParent(TCPSerIOCP* parent)
{
	parent_ = parent;
}
//收到客户端连接: 参数一:接收标识，参数二：接收操作的重叠结构，即接收结果；参数三：数据传输字节数
bool AcceptorSession::OnAcceptCompleted(AcceptorOverlapped* ol, DWORD bytesTransferred)
{
	//1 更新接收器会话的最后活动时间戳
    lastActivity_ = Global::get_timestamp_ms();
	auto create_client_session = [&]() -> std::shared_ptr<ClientSession> {
		//创建新客户端会话对象
		auto clientSession = std::make_shared<ClientSession>(ol->streamSock_, shared_from_this());
		auto client_session_id = Global::iocpSer->GetIOContext().AcquireSessionId();
		clientSession->SetSessionId(client_session_id);
		clientSession->SetGroupId(sessionId_);
		//从AcceptEx输出缓冲区中解析客户端远程地址和端口
		std::string remote_addr;
		sockaddr* local_addr = nullptr;
		sockaddr* remote_addr_ptr = nullptr;
		int local_len = 0;
		int remote_len = 0;
		if (socketHandle_ && socketHandle_->GetAcceptExSockaddrs()) {
			socketHandle_->GetAcceptExSockaddrs()(
				ol->addrBuf, 0,
				sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16,
				&local_addr, &local_len, &remote_addr_ptr, &remote_len);
			if (remote_addr_ptr != nullptr && remote_addr_ptr->sa_family == AF_INET) {
				auto* remote_in = reinterpret_cast<sockaddr_in*>(remote_addr_ptr);
				char ip[INET_ADDRSTRLEN]{};
				if (::inet_ntop(AF_INET, &remote_in->sin_addr, ip, sizeof(ip)) != nullptr) {
					remote_addr = std::format("{}:{}", ip, ntohs(remote_in->sin_port));
				}
			}
		}
		{
			//记录日志
			std::string overlappedTp;
			std::string newSocket;
			SOCKET sock = INVALID_SOCKET;
			overlappedTp = "Accept";
			sock = GetNativeSocket();

			newSocket = std::format(",新连接-{}", remote_addr);
			std::string log = std::format("[Accept]会话:{}, 关联套接字-{}, 内存池类型-{}, 序号-{},位置-{},字节数-{};{}",
				GetSessionId(), sock, overlappedTp, ol->data_.seq, ol->data_.poolIdx, bytesTransferred, newSocket);
			Global::g_logger.Write(log);
		}

		auto client_socket_handle = dynamic_cast<ClientSocket*>(clientSession->GetSocketHandle().lock().get());
		//新客户端附加到IOCP上下文
		if (client_socket_handle) {
			client_socket_handle->SetRemoteAddrDesc(remote_addr);
		}

		return clientSession;
	};
	auto client_session = create_client_session();
	//2 保存客户端会话 -> 客户端列表里，以及关联到IOCP上下文
	AddClientSession(client_session);
	//3 接收下个客户端连接请求.
	socketHandle_->PostAcceptEx();
	//4 回收本次AcceptEx的overlapped
	socketHandle_->CleanSocket(ol);
    return true;
}

void AcceptorSession::RemoveClient(uint64_t session_id)
{
	std::unique_lock<std::shared_mutex> lock(clientSessionsMTX_);
	clientSessions_.erase(session_id);
	Global::iocpSer->GetIOContext().ReleaseSessionId(session_id);
}


void AcceptorSession::AddClientSession(std::shared_ptr<ClientSession> client_ptr)
{
	Global::iocpSer->GetIOContext().attachHandle((HANDLE)(client_ptr->GetNativeSocket()), client_ptr);
	//启动客户端会话
	client_ptr->Start();
	//加入客户端活动列表里
	{
		std::unique_lock<std::shared_mutex> lock(clientSessionsMTX_);
		clientSessions_.emplace(client_ptr->GetSessionId(), client_ptr);
	}

}

//void AcceptorSession::PostAccept()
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

//bool AcceptorSession::LoadExtensionFunctions(SOCKET listenS_)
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

void AcceptorSession::Start()
{
	if(!socketHandle_->StartListen(socketHandle_->port_, SOMAXCONN)) {
        throw std::runtime_error(std::format("listen Failed! : {}", socketHandle_->localAddrDesc_));
    }
	SetSessionState(SessionState::Active);
	socketHandle_->PostAcceptEx();
	std::string log{ std::format("套接字接收器已启动:端口{}:地址{}", socketHandle_->port_, socketHandle_->localAddrDesc_) };
	Global::g_logger.Write(log);
    return;
}

bool AcceptorSession::Stop()
{
	//1 进入待关闭状态,不再投递IO,监听也该停止
	if (!IsActive()) return true;
	SetSessionState(SessionState::Closing);//此状态无法投递IO，心跳线程也该停止.
	//2 其它待结束任务,目前无,需要检查任务数量是否为0
	Global::g_logger.Write("AcceptorSession::Stop");
	// 3 关闭套接字,无法投递IO
	socketHandle_->CloseSocket();//关闭套接字
	// 4 更新状态为已关闭
	SetSessionState(SessionState::Closed);
	return true;
}

//void AcceptorSession::OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err)
//{
//#if 0
//	if (err && err != ERROR_NETNAME_DELETED) {
//		std::string log = std::format("AcceptorSession::OnIOCompleted error: {}", err);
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
//		auto* acceptOl = dynamic_cast<AcceptorOverlapped*>(pOl);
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

bool AcceptorSession::DealIOCompleted(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err)
{
	//监听套接字本身失效/被关闭：接收器会话无法继续接受新连接，按会话失效处理
	if (err == ERROR_OPERATION_ABORTED || err == WSAEINVAL || err == WSAENOTSOCK
		|| err == ERROR_INVALID_HANDLE || !socketHandle_) {
		OnSessionInvalid(bytesTransferred, pOl, err);
		return false;
	}

	if (err) {
		//单次 AcceptEx 失败(如客户端在连接建立前断开)：监听套接字仍可用，
		//回收本次预分配的流式套接字和重叠结构，并重新投递 AcceptEx 继续监听
		auto* failedOl = dynamic_cast<AcceptorOverlapped*>(pOl);
		if (nullptr == failedOl) {
			Global::g_logger.Write("AcceptorSession::DealIOCompleted error:失败的AcceptEx无法转换为AcceptorOverlapped类型,忽略");
			return false;
		}
		if (failedOl->streamSock_ != INVALID_SOCKET) {
			::closesocket(failedOl->streamSock_);
			failedOl->streamSock_ = INVALID_SOCKET;
		}
		Global::g_logger.Write(std::format("AcceptorSession::DealIOCompleted AcceptEx失败,错误码:{},回收本次重叠结构并重新投递", err));
		socketHandle_->CleanSocket(pOl);
		if (IsActive()) {
			try {
				if (!socketHandle_->PostAcceptEx()) {
					Global::g_logger.Write("AcceptorSession::DealIOCompleted 重新投递AcceptEx失败");
				}
			}
			catch (const std::exception& ex) {
				Global::g_logger.Write(std::format("AcceptorSession::DealIOCompleted 重新投递AcceptEx异常: {}", ex.what()));
			}
		}
		return false;
	}

	auto* acceptOl = dynamic_cast<AcceptorOverlapped*>(pOl);
	if (nullptr == acceptOl) {
		Global::g_logger.Write("AcceptorSession::DealIOCompleted error:无法转换为AcceptorOverlapped类型,无法定位重叠结构,无法处理连接完成事件,忽略");
		return false;
	}
	//处理新连接
	return OnAcceptCompleted(acceptOl, bytesTransferred);
}

bool AcceptorSession::OnSessionInvalid(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err)
{
	//1 停止自己任务
	Stop();
	//1.2回收overlapped
	socketHandle_->CleanSocket(pOl);
	//2 清除所有关联的客户端
	for(auto& [sessionId, clientSession] : clientSessions_) {
		if (clientSession) {
			clientSession->OnSessionInvalid(0, nullptr, 9999);//9999代表,接收会话无效了,无条件清除客户端会话
			clientSession->Stop();
		}
		//从io调度器中移除客户端会话,释放客户端会话ID
		Global::iocpSer->GetIOContext().ReleaseSessionId(sessionId);
	}
	{//释放客户端会话集合
		std::lock_guard<std::shared_mutex> lock(clientSessionsMTX_);
		clientSessions_.clear();
	}
	//3 通知io上下文移除当前会话
	if (socketHandle_->memPool_->Empty()) {
		Global::iocpSer->GetIOContext().RemoveSession(this);
	}
	return true;
}

SOCKET AcceptorSession::GetNativeSocket()
{
	return socketHandle_->GetNativeSocket();
}
