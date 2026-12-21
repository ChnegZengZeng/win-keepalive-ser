#pragma once
#include "AsyncSocketIOSession.h"
#include <WinSock2.h>
#include <shared_mutex>
#include <queue>
#include "TCPSerIOCP.h"
#include "ClientSession.h"
#include "AcceptorOverlapped.h"
#include "IDPool.h"
#include "ListenSocket.h"

class AcceptorSession : public AsyncSocketIOSession, public std::enable_shared_from_this<AcceptorSession>
{
public:
	//构建监听会话,指定接收一个监听套接字，构造一个接收套接字对象,最终会成为套接字完成标识的一部分
	AcceptorSession(TCPSerIOCP* parent = nullptr);
	virtual ~AcceptorSession();

	void SetParent(TCPSerIOCP* parent);
	TCPSerIOCP* GetParent() const { return parent_; }
	////回调->投递更多acceptex
	bool OnAcceptCompleted(AcceptorOverlapped* ol, DWORD bytesTransferred);
	//添加新的客户端会话对象到管理集合中
	void AddClientSession(std::shared_ptr< ClientSession> client_ptr);
	void RemoveClient(uint64_t session_id);
	std::weak_ptr<TCPSocket> GetSocketHandle()  override { return socketHandle_; }
public:
	//生命周期管理
	void Start() override;
	bool Stop() override;
private:
	TCPSerIOCP* parent_;
	//集合锁保护
	std::shared_mutex clientSessionsMTX_;
	//持有一个客户端会话对象指针集合
	std::unordered_map<uint64_t, std::shared_ptr<ClientSession>> clientSessions_;
	std::shared_ptr<ListenSocket> socketHandle_;//套接字对象

	// 通过 AsyncSocketIOSession 继承
	bool DealIOCompleted(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err) override;

	// 通过 AsyncSocketIOSession 继承
	bool OnSessionInvalid(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err) override;
	SOCKET GetNativeSocket() override;
};

