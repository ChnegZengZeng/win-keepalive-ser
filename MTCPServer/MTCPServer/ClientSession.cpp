#include "pch.h"
#include "ClientSession.h"
#include "AcceptorSession.h"
#include "ClientSocket.h"
#include <format>
#include "ClientOverlapped.h"

void ClientSession::DoHeartBeat()
{
	std::unique_lock<std::mutex> lk(heartbeatMtx_);
	while (IsActive()) {
		// 最多等待30秒；Stop() 置Closing后notify_all会立即唤醒
		const bool stopped = heartbeatCv_.wait_for(lk, std::chrono::seconds(30),
			[this] { return !IsActive(); });
		if (stopped) {
			break;
		}

		// 超时(30秒)未收到停止通知：执行心跳逻辑
		if (socketHandle_) {
			std::string log{ Global::format_now_format() };
			log += std::format("心跳检测客户端[{}]", socketHandle_->RemoteAddrDesc());
			Global::g_logger.Write(log);
            //LOGSOUT(log.c_str());
        } else {
            std::string log(std::format("WaitForSingleObject failed with error: {}", GetLastError()));
            Global::g_logger.Write(log);
            //LOGSOUT(log.c_str());
			continue;
        }
    }
}

ClientSession::ClientSession(SOCKET s, std::shared_ptr<AcceptorSession> listenner) : AsyncSocketIOSession()
	, listenner_(listenner)
{
	//主要初始化套接字信息
	socketHandle_ = std::make_unique<ClientSocket>(s);
	
}

ClientSession::~ClientSession()
{
	Stop();//先停止会话,再析构
}

//bool ClientSession::OnAcceptCompleted(AcceptorSession* AcceptorSession, PeerOVERLAPPED* ol, DWORD bytesTransferred, TCPServer* parent)
//{
//    //剩下的是客户端会话
//    if (!ol || ol->Socket() == INVALID_SOCKET) {
//        std::string log("重叠结果无效或者重叠结果套接字无效");
//        return false;
//    }
//    SOCKET listenS = AcceptorSession->Socket();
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
//    AcceptorSession->GetAcceptExSockaddrs()(ol->wsaBuf.buf, 0,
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

bool ClientSession::OnReadCompleted(ClientOverlapped* ol, DWORD bytesTransferred)
{
	auto* client_socket = dynamic_cast<ClientSocket*>(socketHandle_.get());
	{
		//消费数据
		ol->wsaBuf.len = bytesTransferred;//更新有效数据长度
		std::string data(ol->wsaBuf.buf, ol->wsaBuf.len);
		std::string log{ std::format("[Recv][会话:{}][序号{}][内存池槽位{}]内容:<{}>,字节数: {}, 客户端[{}]", sessionId_, 
			ol->data_.seq, ol->data_.poolIdx, std::string(ol->wsaBuf.buf, ol->wsaBuf.len), bytesTransferred, client_socket->RemoteAddrDesc()) };
		Global::g_logger.Write(log);
		//内存池有新数据,通知解包线程解包,解包线程会将数据放入消息队列,由业务线程处理
		client_socket->memPoolRead_->ReleaseOverlapped(ol);//包处理程序还没开发,先当作以消费掉了,释放内存池槽位,避免内存池满了无法投递IO
	}
	if (IsActive()) {
		client_socket->PostRead();
	}

	return true;
}

bool ClientSession::OnWriteCompleted(ClientOverlapped* ol, DWORD bytesTransferred)
{
	auto* client_socket = dynamic_cast<ClientSocket*>(socketHandle_.get());
	client_socket->memPoolWrite_->ReleaseOverlapped(ol);
	std::string log(std::format("[Send][会话:{}][序号{}][内存池槽位{}]内容:<{}>,字节数: {}, 客户端[{}]", sessionId_, 
		ol->data_.seq, ol->data_.poolIdx, std::string(ol->wsaBuf.buf, ol->wsaBuf.len), bytesTransferred, client_socket->RemoteAddrDesc()));
	Global::g_logger.Write(log);

	if (IsActive()) {
		client_socket->PostWrite();
	}
	return true;
}
//首次投递2个,当完成一个再次投递两个,一次类推,投递次数总是完成的2倍
bool ClientSession::PostRead(size_t count)
{
    for (size_t i = 0; i < count; i++)
    {
		auto* socket_handle = static_cast<ClientSocket*>(socketHandle_.get());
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
		auto* socket_handle = static_cast<ClientSocket*>(socketHandle_.get());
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
	//先置为Active再启动心跳线程，避免心跳线程看到初始的Closed状态而直接退出
	SetSessionState(SessionState::Active);
	heartbeatThread_ = std::thread(&ClientSession::DoHeartBeat, this);
	lastActivity_ = Global::get_timestamp_ms();
	std::string log{ "新连接会话已就绪,可以投递读写" };
}

bool ClientSession::Stop()
{
	//1 进入待关闭状态,不再投递IO,心跳线程也该停止.
	if (!IsActive()) return true;
	{
		//持锁修改状态并通知，避免心跳线程在检查谓词与进入等待之间丢失唤醒
		std::lock_guard<std::mutex> lk(heartbeatMtx_);
		SetSessionState(SessionState::Closing);//此状态无法投递IO，心跳线程也该停止.
		heartbeatCv_.notify_all();
	}
	//2 等待心跳线程退出,未结束任务计数要为0
	if (heartbeatThread_.joinable()) {
		heartbeatThread_.join();
	}
	// 3 关闭套接字,组织投递IO
	socketHandle_->CloseSocket();
	// 4 更新状态为已关闭
	SetSessionState(SessionState::Closed);
	return true;
}


//void ClientSession::OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err)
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
//		std::string errMsg{ "客户端会话不应该收到Accept完成事件" };
//	}
//	break;
//	case Overlapped::OpType::Read:
//	{
//		auto* rwOl = dynamic_cast<ClientOverlapped*>(pOl);
//		OnReadCompleted(rwOl, bytesTransferred);
//	}
//		break;
//	case Overlapped::OpType::Write:
//	{
//		auto* rwOl = dynamic_cast<ClientOverlapped*>(pOl);
//		OnWriteCompleted(rwOl, bytesTransferred);
//	}
//		break;
//	default:
//		break;
//	}
//	return;
//#endif
//}

bool ClientSession::DealIOCompleted(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err)
{
	//IO失败(连接级错误或被取消)视为客户端会话失效，交由会话按错误码清理
	if (err) {
		return OnSessionInvalid(bytesTransferred, pOl, err);
	}
	auto* rwOl = dynamic_cast<ClientOverlapped*>(pOl);
	//客户端正常关闭
	if (bytesTransferred == 0) {//客户端正常关闭.
		return OnSessionInvalid(bytesTransferred, pOl, 0);
	}
	if (nullptr == rwOl) {//无法定位重叠结构,错误包忽略
		Global::g_logger.Write("ClientSession::DealIOCompleted error:无法转换为ClientOverlapped类型,无法定位重叠结构,无法处理IO完成事件,忽略");
		return false;
	}

	//IO正常完成
	switch (pOl->data_.op_)
	{
	case SocketOverlapped::OpType::Read:
	{
		return OnReadCompleted(rwOl, bytesTransferred);
	}
	break;
	case SocketOverlapped::OpType::Write:
	{

		return OnWriteCompleted(rwOl, bytesTransferred);
	}
	break;
	default:
		Global::g_logger.Write("ClientSession::DealIOCompleted error:未知的IO完成类型,无法处理IO完成事件,忽略");
		break;
	}
	return false;
}

bool ClientSession::OnSessionInvalid(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err)
{
	do
	{
		if (err == 9999) {
			Global::g_logger.Write(std::format("客户端[{}]因接收会话无效而断开连接", socketHandle_->RemoteAddrDesc()));
		}
		else if (err == 0) {
			Global::g_logger.Write(std::format("客户端[{}]正常断开连接", socketHandle_->RemoteAddrDesc()));
		}
		else {
			Global::g_logger.Write(std::format("客户端[{}]因错误码{}而断开连接", socketHandle_->RemoteAddrDesc(), err));
		}
		//1 停止自己任务
		if (!Stop()) break;
		//1.2回收Overlapped
		if(!socketHandle_->CleanSocket(pOl)) break;

		//取消IO后，overlapped会标记为无效，实时查看是否所有的在途IO都被取消了,才能移除客户端，否则IOCP映射中的
		//客户端会话会被提前取消，导致无法执行客户端的0字节错误处理。
		if (socketHandle_->memPoolRead_->Empty() && socketHandle_->memPoolWrite_->Empty()) {
			//2 所有挂起的IO取消后,才让监听会话移除当前客户端会话,否则当前客户端会话的重叠机构会提前清除,无法处理后续的0字节错误处理
			if (auto listener = listenner_.lock()) {
				listener->RemoveClient(sessionId_);
			}
			//3 通知io上下文移除当前会话
			Global::iocpSer->GetIOContext().RemoveSession(this);
		}

		return true;
	} while (true);

	return false;
}

SOCKET ClientSession::GetNativeSocket()
{
	return socketHandle_->GetNativeSocket();
}
