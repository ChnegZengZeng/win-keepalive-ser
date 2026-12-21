#pragma once
#include "OrderedMemoryPool.h"
#include "AsyncSocketIOSession.h"
#include "ClientOverlapped.h"
#include "ClientSocket.h"
#include <mutex>
#include <condition_variable>
#include <chrono>

class AcceptorSession;
class ClientSession : public AsyncSocketIOSession, public std::enable_shared_from_this<ClientSession>
{
	void DoHeartBeat();
public:

	ClientSession(SOCKET s, std::shared_ptr<AcceptorSession> listenner);
	~ClientSession();

	//回调函数
	bool OnReadCompleted(ClientOverlapped* ol, DWORD bytesTransferred);
	bool OnWriteCompleted(ClientOverlapped* ol, DWORD bytesTransferred);

	bool PostRead(size_t count);
	bool PostWrite(size_t count);
	std::weak_ptr<TCPSocket> GetSocketHandle()  override { return socketHandle_; }

public:
	// 通过 Session 继承
	void Start() override;
	bool Stop() override;
	bool DealIOCompleted(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err) override;
	bool OnSessionInvalid(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err) override;
	SOCKET GetNativeSocket() override;
private:
	std::weak_ptr<AcceptorSession> listenner_;
	std::mutex heartbeatMtx_;                       // 保护心跳等待的互斥锁
	std::condition_variable heartbeatCv_;           // 通知心跳线程退出
	std::thread heartbeatThread_;
	std::shared_ptr<ClientSocket> socketHandle_;//套接字对象
};

