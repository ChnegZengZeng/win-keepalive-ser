#include "pch.h"
#if 0
#include "TCPServer.h"
#include<functional>
#include "ListenSession.h"
#include "ClientSession.h"

DWORD TCPServer::CPU_CORE_NUM_ = -1;

std::vector<std::shared_ptr<Session>> TCPServer::sessions_;
TCPServer::TCPServer(): listenSession_(nullptr)
{
}

TCPServer::~TCPServer()
{
	::WSACleanup();
}

bool TCPServer::Initialize()
{
	workerSize_ = GetCPUProcess();
	{
		WSADATA wsd;
		if (WSAStartup(MAKEWORD(2, 2), &wsd) != 0)
		{
			throw std::runtime_error("WSAStartup()");
		}
        if (LOBYTE(wsd.wVersion) != 2 || HIBYTE(wsd.wVersion) != 2) {
            throw std::runtime_error("WinSock Version error");
        }
	}

	listen_ = ::WSASocketW(AF_INET, SOCK_STREAM, 0, NULL, 0, WSA_FLAG_OVERLAPPED);//TCP流式套接字
	if (listen_ == INVALID_SOCKET) {
		int error = ::WSAGetLastError();
		throw std::runtime_error("Failed to create listen_ SOCKET ");
	}
	// 绑定端口
	struct sockaddr_in servAddr;
	servAddr.sin_family = AF_INET;
	servAddr.sin_port = htons(config_.port);
	inet_pton(AF_INET, config_.bind_address.c_str(), &servAddr.sin_addr);

	if (::bind(listen_, (struct sockaddr*)&servAddr, sizeof(servAddr)) < 0)
	{
		throw std::runtime_error(std::format("bind Failed!,{},{}", config_.bind_address, config_.port));
	}
    //可重用套接字
    setSocketOptions();
    //创建完成端口,监听套接字关联到完成端口
    associateIOCP();
    //获取连接管理的扩展函数
    //listenSession_->LoadExtensionFunctions(listen_);
	return true;
}

bool TCPServer::Start()
{
    running_ = true;//开启所有任务开关
    //启动完成处理线程
    for (size_t i = 0; i < 3; i++)
    {
        waitIOCPThreads_.emplace_back(&TCPServer::HandleIOCompletion, this); waitIOCPThreads_[i].detach();
    }
    //启动包处理工作线程。
    //线程创建要立即调用的,不能使用占位参数，必须给出实际参数.所以采用数据包投喂方式
    threads_.emplace(ThreadId::HandleAccept, std::bind(&TCPServer::OnAcceptCompleted, this)); 
    threads_.at(ThreadId::HandleAccept).detach();

    threads_.emplace(ThreadId::HandleRead, std::bind(&TCPServer::OnReadCompleted, this));
    threads_.at(ThreadId::HandleRead).detach();

    threads_.emplace(ThreadId::HandleWrite, std::bind(&TCPServer::OnWriteCompleted, this));
    threads_.at(ThreadId::HandleWrite).detach();
    //启动业务处理线程池
    //启动数据库连接池 
    
    //从监听会话开始启动
    listenSession_->Start();
    //AddSession(std::shared_ptr<ListenSession>(listenSession_));
    //主UI线程消息循环
    while (true) {
        ::Sleep(60 * 1000);
    }
	return true;
}

bool TCPServer::Stop()
{
	return false;
}

void TCPServer::AddSession(std::shared_ptr<Session> session)
{
    sessions_.push_back(session);
    LOGSOUT(std::format("新增session{}:", sessions_.size()).c_str());
    ShowSessions();
    LOGSOUT(std::format("打印session{}结束\n", sessions_.size()).c_str());
}

void TCPServer::ShowSessions()
{
    //for (size_t i = 1; i < sessions_.size(); i++)
    //{
    //    auto session = (ClientSession*)sessions_[i].get();
    //    if (session->Socket() != INVALID_SOCKET) {
    //        LOGSOUT(std::format("{}, ", session->RemoteAddrDesc()).c_str());
    //    }
    //}
}

bool TCPServer::setSocketOptions()
{
    char reuse = 1;
    if (SOCKET_ERROR == setsockopt(listen_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char*>(&reuse), sizeof(reuse))) {
        throw std::runtime_error("SO_REUSEADDR error");
    }
    return true;
}
bool TCPServer::associateIOCP()
{
#if 0
    iocp_ = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
    if (!iocp_) {
        throw std::runtime_error("CreateIoCompletionPort1 error");
    }

	listenSession_ = new ListenSession(listen_);//监听套接字位于0号套接字上
    if (nullptr == ::CreateIoCompletionPort((HANDLE)listen_, iocp_, (ULONG_PTR)listenSession_, 0)) {
        throw std::runtime_error("associate listen_ to IOCP error!");
    }
	return true;
#endif
	return true;
}

//注意：等待IO完成线程访问内存池是顺序非并发的，但是拿到内存数据后执行任务是可以并发的，不涉及到顺序内存访问的部分都可以并发处理

void TCPServer::HandleIOCompletion()
{
    while (running_)
    {
        DWORD bytes_transferred = 0;
        ULONG_PTR completionKey = NULL;
        LPOVERLAPPED lpOverlapped = nullptr;
        bool ret = ::GetQueuedCompletionStatus(iocp_, &bytes_transferred, &completionKey, &lpOverlapped, INFINITE);
        if (!completionKey) {
            throw std::runtime_error(std::format("socket关联信息已经丢失"));
        }
        if (!ret) { 
            DWORD err = ::GetLastError();
            std::format("[本次]::GetQueuedCompletionStatus err[{}]", err);
            continue; 
        }
        if (!lpOverlapped) {
            std::string log("[本次]收到投递的退出信号,但是还不能立即退出,需要等待所有数据都收完才能退出");
            continue;
        }
        auto key = reinterpret_cast<Session*>(completionKey);
        PeerOVERLAPPED* pOverlapped = CONTAINING_RECORD(lpOverlapped, PeerOVERLAPPED, ol);
        
        CompletionMsg msg;
        msg.session_ = key;
        //禁止在内存池外将裸指针变成智能指针,并且内存池给的只能时裸指针
        msg.ol_ = pOverlapped;
        msg.bytesTransferred_ = bytes_transferred;

        switch (pOverlapped->Op())
        {
            case PeerOVERLAPPED::Operate::Accept:
            {
                std::lock_guard<std::mutex> lock(acceptQMTX);
                acceptMsgQueue_.emplace(msg);
                break;
            }
            case PeerOVERLAPPED::Operate::Read:
            {
                std::lock_guard<std::mutex> lock(readQMTX);
                readMsgQueue_.emplace(msg);
                break;
            }
            case PeerOVERLAPPED::Operate::Write:
            {
                std::lock_guard<std::mutex> lock(writeQMTX);
                writeMsgQueue_.emplace(msg);
                break;
            }

            default:
                LOGSOUT("未知的io操作\n");
                //::closesocket(reinterpret_cast<SocketCompletionKey*>(completionKey)->Socket());
                //throw std::runtime_error("unkown operation");
                break;
        }
    }
}

void TCPServer::OnAcceptCompleted()
{
#if 0
    while (true)
    {
        {
            std::lock_guard<std::mutex> lock(acceptQMTX);
            if (!acceptMsgQueue_.empty()) {
                CompletionMsg msg = acceptMsgQueue_.front();
                auto* listenSession = static_cast<ListenSession*>(msg.session_);
                auto clientSession = std::make_shared<ClientSession>(msg.ol_->Socket());
                //1监听会话投递下一个accept
                listenSession->OnAcceptCompleted(msg.ol_, msg.bytesTransferred_);
                //2客户端会话处理
                if (clientSession->OnAcceptCompleted(listenSession, msg.ol_, msg.bytesTransferred_, this)) {
                    //新连接绑定完成端口成功后需要统计连接信息,投递下一个连接
                    AddSession(clientSession);
                }
                acceptMsgQueue_.pop();
            }
        }
        ::Sleep(100);
    }
#endif
}

void TCPServer::OnReadCompleted()
{
#if 0
    while (true)
    {
        {
            std::lock_guard<std::mutex> lock(readQMTX);
            if (!readMsgQueue_.empty()) {
                CompletionMsg msg = readMsgQueue_.front();
                std::string strMsg(std::format("seq:{}\n", msg.ol_->sequence));
                LOGSOUT(strMsg.c_str());
                auto clientSession = static_cast<ClientSession*>(msg.session_);
                clientSession->OnReadCompleted(msg.ol_, msg.bytesTransferred_);
                readMsgQueue_.pop();
            }
        }
        ::Sleep(100);
    }
#endif
}

void TCPServer::OnWriteCompleted()
{
#if 0
    while (true)
    {
        {
            std::lock_guard<std::mutex> lock(writeQMTX);
            if (!writeMsgQueue_.empty()) {
                CompletionMsg msg = writeMsgQueue_.front();
                auto clientSession = static_cast<ClientSession*>(msg.session_);
                clientSession->OnWriteCompleted(msg.ol_, msg.bytesTransferred_);
                writeMsgQueue_.pop();
            }
        }
        ::Sleep(100);
    }
#endif
}

#endif
