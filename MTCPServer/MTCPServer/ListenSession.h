#pragma once
#include "AsyncSocketIOSession.h"
#include <WinSock2.h>
#include <shared_mutex>
#include <queue>
#include "TCPSerIOCP.h"
#include "ClientSession.h"
//监听会话生命周期管理,作为一个接收器完成key,包含一个接受套接字对象,接收套接字有原始监听套接字构建
//它的初始化比较复杂
class AcceptOverlapped;
class ListenSession : public AsyncSocketIOSession, public std::enable_shared_from_this<ListenSession>
{
public:
	//构建监听会话,指定接收一个监听套接字，构造一个接收套接字对象,最终会成为套接字完成标识的一部分
	ListenSession(TCPSerIOCP* parent = nullptr);
	virtual ~ListenSession() {};

	void SetParent(TCPSerIOCP* parent);
	TCPSerIOCP* GetParent() const { return parent_; }
	////回调->投递更多acceptex
	bool OnAcceptCompleted(AcceptOverlapped* ol, DWORD bytesTransferred);
	//添加新的客户端会话对象到管理集合中
	void AddClientSession(SOCKET clientS);
	void RemoveClient(uint64_t session_id);
public:
	//生命周期管理
	void Start() override;
	bool IsActive() const override;
private:
	TCPSerIOCP* parent_;
	//集合锁保护
	std::shared_mutex clientSessionsMTX_;
	//持有一个客户端会话对象指针集合
	std::unordered_map<uint64_t, std::shared_ptr<ClientSession>> clientSessions_;

	//// 通过 AsyncSocketIOSession 继承
	//void OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err) override;

	// 通过 AsyncSocketIOSession 继承
	bool DealIOCompleted(DWORD bytesTransferred, Overlapped* pOl, DWORD err) override;
};

