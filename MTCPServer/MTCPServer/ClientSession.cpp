#include "pch.h"
#include "ClientSession.h"
#include "TCPServer.h"
#include "ListenSession.h"
#include "StreamSocket.h"
#include <format>
#include "RWOverlapped.h"

void ClientSession::DoHeartBeat()
{
	HANDLE WaitableTimer = CreateWaitableTimer(NULL, FALSE, NULL);
    if (WaitableTimer == NULL) {
        std::string log(std::format("CreateWaitableTimer failed with error: {}", GetLastError()));
        return;
	}
	//定时器立即启动，每个30秒触发一次
    LARGE_INTEGER dueTime;
    dueTime.QuadPart = -300000000LL; // 30秒的间隔,负值表示立即启动
    if (!SetWaitableTimer(WaitableTimer, &dueTime, 30000, NULL, NULL, FALSE)) {
        std::string log(std::format("SetWaitableTimer failed with error: {}", GetLastError()));
        CloseHandle(WaitableTimer);
        return;
    }
    while (true) {
        DWORD waitResult = WaitForSingleObject(WaitableTimer, INFINITE);
        if (waitResult == WAIT_OBJECT_0) {
            // 定时器触发，执行心跳逻辑
			StreamSocket *streamSockHandle = dynamic_cast<StreamSocket*>(socketHandle_.get());
            std::string log{ Global::format_now_format()};
			log += std::format("心跳检测客户端[{}]", streamSockHandle->RemoteAddrDesc());
            LOGSOUT(log.c_str());
        } else {
            std::string log(std::format("WaitForSingleObject failed with error: {}", GetLastError()));
            LOGSOUT(log.c_str());
			break;
        }
    }
}

ClientSession::ClientSession(SOCKET s, std::shared_ptr<ListenSession> listenner) : AsyncSocketIOSession()
	, listenner_(listenner)
{
	//主要初始化套接字信息
	std::unique_ptr<TCPSocket> sock = std::make_unique<StreamSocket>(s);
	SetSocketHandle(std::move(sock));
}

ClientSession::~ClientSession()
{
}

//bool ClientSession::OnAcceptCompleted(ListenSession* listenSession, PeerOVERLAPPED* ol, DWORD bytesTransferred, TCPServer* parent)
//{
//    //剩下的是客户端会话
//    if (!ol || ol->Socket() == INVALID_SOCKET) {
//        std::string log("重叠结果无效或者重叠结果套接字无效");
//        return false;
//    }
//    SOCKET listenS = listenSession->Socket();
//
//    state_ = SessionState::CONNECTED;
//    lastActivity_ = get_timestamp_ms();
//
//    //他自己就是预分配的客户端套接字
//    //将连接套接字与监听套接字关联,特别用于iocp异步接收连接,避免无法获取本地、远程套接字地址，以及系统内存泄露
//    //客户端套接字   --->  监听套接字
//    ::setsockopt(socket_, SOL_SOCKET, SO_UPDATE_ACCEPT_CONTEXT, (char*)&listenS, sizeof(listenS));
//    //禁用Nagle算法,避免不能立即响应
//    if (parent->config_.tcp_no_delay) {
//        int no_delay = 1;
//        setsockopt(socket_, IPPROTO_TCP, TCP_NODELAY,
//            reinterpret_cast<char*>(&no_delay), sizeof(no_delay));
//    }
//    //保活,避免手动创建心跳
//    if (parent->config_.tcp_keep_alive) {
//        struct tcp_keepalive keepalive;
//        keepalive.onoff = 1;
//        keepalive.keepalivetime = parent->config_.keep_alive_time;//空闲时间
//        keepalive.keepaliveinterval = parent->config_.keep_alive_interval;//探测包间隔
//
//        DWORD bytes_returned = 0;
//        WSAIoctl(socket_, SIO_KEEPALIVE_VALS,
//            &keepalive, sizeof(keepalive),
//            nullptr, 0, &bytes_returned, nullptr, nullptr);
//    }
//
//    //获取客户端地址
//    sockaddr_in* local_addr = nullptr;
//    sockaddr_in* remote_addr = nullptr;
//    int local_len = sizeof(sockaddr_in);
//    int remote_len = sizeof(sockaddr_in);
//    //参数一是AcceptEx投递的输出缓冲区地址,这里存放首个数据和本地以及客户端地址.
//    listenSession->GetAcceptExSockaddrs()(ol->wsaBuf.buf, 0,
//        sizeof(sockaddr_in) + 16,
//        sizeof(sockaddr_in) + 16,
//        reinterpret_cast<sockaddr**>(&local_addr),
//        &local_len,
//        reinterpret_cast<sockaddr**>(&remote_addr),
//        &remote_len);
//    char ip_str[INET_ADDRSTRLEN]{0};
//    inet_ntop(AF_INET, &remote_addr->sin_addr, ip_str, sizeof(ip_str));
//
//    //客户端套接字关联到iocp
//    //收到客户端连接，将连接请求的IO上下文(OVERLAPPED)中预分配的套接字,重新构建一个完成标识,代表了后续要关注的IO操作发生在客户端套接字的虚拟信道上,
//    // 绑定到iocp让其监控
//    SetRemoteAddr(ip_str, std::to_string(ntohs(remote_addr->sin_port)));//存储远程地址信息
//
//    HANDLE h = ::CreateIoCompletionPort((HANDLE)socket_, parent->iocp_, (ULONG_PTR)this, 0);//这里应该关联的是连接对象吧
//    if (h) {
//        //新连接的一些管理工作和初始化工作完成后,可以专心投递IO数据了.预先投递2个读写.
//        PostRead();
//        //PostWrite();
//    }else {
//        ::closesocket(socket_);//绑定套接字到完成端口失败了
//        socket_ = INVALID_SOCKET;
//        std::string log(std::format("客户端套接字关联IOCP失败[{}]", RemoteAddrDesc()));
//        return false;
//    }
//    return true;
//}

bool ClientSession::OnReadCompleted(RWOverlapped* ol, DWORD bytesTransferred)
{
	auto* streamSocket = dynamic_cast<StreamSocket*>(socketHandle_.get());
	{
		//消费数据
		ol->wsaBuf.len = bytesTransferred;//更新有效数据长度
		std::string data(ol->wsaBuf.buf, ol->wsaBuf.len);
		uint64_t seq = ol->data_.seq;
		std::string log{ std::format("消费数据-<{},{}>", seq, std::string(ol->wsaBuf.buf, ol->wsaBuf.len)) };
		Global::printConsole(log);
		//回收重叠结构到内存池
		streamSocket->memPoolRead_->ReleaseOverlapped(ol);
	}
	streamSocket->PostRead();
	return true;
}

bool ClientSession::OnWriteCompleted(RWOverlapped* ol, DWORD bytesTransferred)
{
	auto* streamSocket = dynamic_cast<StreamSocket*>(socketHandle_.get());
	streamSocket->memPoolWrite_->ReleaseOverlapped(ol);
	std::string log(std::format("发送数据完成,字节数: {}, 客户端[{}]", bytesTransferred, streamSocket->RemoteAddrDesc()));
	streamSocket->PostWrite();
	return true;
}
//首次投递2个,当完成一个再次投递两个,一次类推,投递次数总是完成的2倍
bool ClientSession::PostRead(size_t count)
{
    for (size_t i = 0; i < count; i++)
    {
		auto* socket_handle = static_cast<StreamSocket*>(socketHandle_.get());
		if (socket_handle) {
			socket_handle->PostRead();
		}
     /*   auto& ol = memPool_->AllocOverlapped(PeerOVERLAPPED::Operate::Read, socket_);
        if (!OrderedMemoryPool::IsValid_PeerOVERLAPPED(ol)) {
            throw std::runtime_error("alloc Read PeerOVERLAPPED error");
        }

        DWORD flags = 0, bytesRead = 0;
        int ret = ::WSARecv(socket_, &ol.wsaBuf, 1, &bytesRead, &flags, &ol.ol, NULL);
        if (SOCKET_ERROR == ret && ::WSAGetLastError() != ERROR_IO_PENDING) {
            std::string log(std::format("PostRead err {}", ::WSAGetLastError()));
            LOGSOUT(log.c_str());
            memPoolRead_->ReleaseOverlapped(&ol);
            return false;
        }*/
    }

    return true;
}

bool ClientSession::PostWrite(size_t count)
{
	//当使用IO密集型应用,请打开异步写开关
#define USE_ASYNC_WRITE

	for (size_t i = 0; i < count; i++)
	{
#ifdef USE_ASYNC_WRITE
		auto* socket_handle = static_cast<StreamSocket*>(socketHandle_.get());
		if (socket_handle) {
			socket_handle->PostWrite();
		}
#else
		char data[1024]{ "hello world" };
		int sentSize = ::send(GetNativeSocket(), data, 1024, 0);
		if (sentSize <= 0) {
			std::string errMsg{ "发送失败" };
			return false;
		}
#endif
	}
    return true;
}

//void ClientSession::SetRemoteAddr(std::string ip, std::string port)
//{
//    remoteAddrDesc_ = ip + std::string(":") + port;
//}

void ClientSession::Start()
{
	//客户端主动断开检测必须依赖异步读操作
	PostRead(10);
	state_ = SessionState::Active;
	lastActivity_ = get_timestamp_ms();
	std::string log{ "新连接会话已就绪,可以投递读写" };
}

bool ClientSession::IsActive() const
{
	return state_ == SessionState::Active;
}

//void ClientSession::OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err)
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
//		std::string errMsg{ "客户端会话不应该收到Accept完成事件" };
//	}
//	break;
//	case Overlapped::OpType::Read:
//	{
//		auto* rwOl = dynamic_cast<RWOverlapped*>(pOl);
//		OnReadCompleted(rwOl, bytesTransferred);
//	}
//		break;
//	case Overlapped::OpType::Write:
//	{
//		auto* rwOl = dynamic_cast<RWOverlapped*>(pOl);
//		OnWriteCompleted(rwOl, bytesTransferred);
//	}
//		break;
//	default:
//		break;
//	}
//	return;
//#endif
//}

bool ClientSession::DealIOCompleted(DWORD bytesTransferred, Overlapped* pOl, DWORD err)
{
	auto* streamSocket = dynamic_cast<StreamSocket*>(socketHandle_.get());
	//异常断开或其它错误都断开连接
	if (err || bytesTransferred == 0) {//客户端主动断开
		SessionState Old = Active, New = Closed;
		//如果是旧值(Active)就修改为Closed，否则不修改,这里保证只有激活状态会被删除，只在1个线程执行删除本客户端
		if (state_.compare_exchange_strong(Old, New)) {
			if (auto listener = listenner_.lock()) {
				listener->RemoveClient(sessionId_);//让监听会话删除自己,自己永远不要删除自己
			}
		}
		std::string log(std::format("客户端[{}]已断开连接", streamSocket->RemoteAddrDesc()));
		//客户端已经断开，内存池已经准备销毁了，是否归还重叠机构到内存池已经没有意义了，直接返回就行了
		return true;
	}
	if (!IsActive()) {
		std::string errMsg{ "状态不对" };
		return false;
	}

	//IO数据正常完成，处理结果.
	switch (pOl->data_.op_)
	{
	case Overlapped::OpType::Accept:
	{
		std::string errMsg{ "客户端会话不应该收到Accept完成事件" };
	}
	break;
	case Overlapped::OpType::Read:
	{
		auto* rwOl = dynamic_cast<RWOverlapped*>(pOl);
		return OnReadCompleted(rwOl, bytesTransferred);
	}
	break;
	case Overlapped::OpType::Write:
	{
		auto* rwOl = dynamic_cast<RWOverlapped*>(pOl);
		return OnWriteCompleted(rwOl, bytesTransferred);
	}
	break;
	default:
		break;
	}
	return false;
}
