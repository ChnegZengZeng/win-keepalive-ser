#pragma once
#include"MTCP.h"
#include "OrderedMemoryPool.h"
#include "AsyncSocketIOSession.h"
#include "RWOverlapped.h"

class ListenSession;
class ClientSession : public AsyncSocketIOSession, public std::enable_shared_from_this<ClientSession>
{
	//std::string remoteAddrDesc_;
	void DoHeartBeat();
public:
	//std::unique_ptr<OrderedMemoryPool> memPoolRead_, memPoolWrite_;//关联的内存池

	ClientSession(SOCKET s, std::shared_ptr<ListenSession> listenner);
	~ClientSession();

	//bool OnAcceptCompleted(ListenSession* listenSession, PeerOVERLAPPED* ol, DWORD bytesTransferred, TCPServer* parent);
	//回调函数
	bool OnReadCompleted(RWOverlapped* ol, DWORD bytesTransferred);
	bool OnWriteCompleted(RWOverlapped* ol, DWORD bytesTransferred);

	bool PostRead(size_t count);
	bool PostWrite(size_t count);
	//void SetRemoteAddr(std::string ip, std::string port);
	//const std::string& RemoteAddrDesc() { return remoteAddrDesc_; }
public:
	// 通过 Session 继承
	void Start() override;
	bool IsActive() const override;

	//// 通过 AsyncSocketIOSession 继承
	//void OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err) override;

private:
	std::weak_ptr<ListenSession> listenner_;
	// 通过 AsyncSocketIOSession 继承
	bool DealIOCompleted(DWORD bytesTransferred, Overlapped* pOl, DWORD err) override;
	//监听会话是观察者
};

