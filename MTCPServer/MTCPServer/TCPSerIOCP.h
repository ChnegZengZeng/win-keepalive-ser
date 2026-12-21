#pragma once
#include "NetServer.h"
#include "IOContext.h"
#include "Config.h"
#include "IDPool.h"
#include "AsyncSocketIOSession.h"

class AcceptorSession;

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
	const Config& GetConfig() const { return config_; }
private:
	//禁止拷贝和移动构造
	TCPSerIOCP(const TCPSerIOCP&) = delete;
	TCPSerIOCP& operator=(const TCPSerIOCP&) = delete;

private:
	IOContext ioctx_;
	//持有一个监听会话对象指针
	std::unordered_map<uint64_t, std::shared_ptr<AsyncSocketIOSession>> acceptorSessionMap_;
	Config config_;
};

