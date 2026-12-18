#pragma once
#include "NetServer.h"
#include "IOContext.h"

class ListenSession;

class TCPSerIOCP :
    public NetServer
{
	//禁止外部构造对象
private:
	TCPSerIOCP();
	
	static uint32_t GetCPUProcess();
	static bool InitWinSock();
public:
	//实现NetServer接口
	~TCPSerIOCP() override;

	bool Configure() override;
	bool Init() override;
	bool Start() override;

	static std::unique_ptr<TCPSerIOCP> Create();
	IOContext& GetIOContext();
private:
	//禁止拷贝和移动构造
	TCPSerIOCP(const TCPSerIOCP&) = delete;
	TCPSerIOCP& operator=(const TCPSerIOCP&) = delete;

private:
	IOContext ioctx_;
	//持有一个监听会话对象指针
	std::shared_ptr<ListenSession> listenSession_;

	std::string ip_ = "0.0.0.0";
	uint16_t port_ = 8080;
	size_t maxConnections_ = 50000;
};

