#pragma once
#include "SocketOverlapped.h"
#include "IAsyncIOSession.h"
#include "TCPSocket.h"
//异步IO套接字会话,也是套接字完成标识
class AsyncSocketIOSession : public IAsyncIOSession
{
public:
	enum SessionState
	{
		Active = 0, Closing, Closed
	};
public:
	AsyncSocketIOSession();
	virtual ~AsyncSocketIOSession();

	void SetSessionId(uint64_t id) { sessionId_ = id; }
	void SetSessionState(SessionState state) { state_ = state; }
	// 通过 IAsyncIOSession 继承
	SessionType GetSessionType() const override final;
	uint64_t GetSessionId() const override final;

	uint64_t GetGroupId() const { return groupId_; }//分组ID和接收器的会话ID一致
	bool SetGroupId(uint64_t group_id) { return groupId_ = group_id; }
	
	bool OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err) override final;
	virtual std::weak_ptr<TCPSocket> GetSocketHandle() = 0;
	virtual SOCKET GetNativeSocket() = 0;
	virtual bool DealIOCompleted(DWORD bytesTransferred, SocketOverlapped* ol, DWORD err) = 0;//具体的IO完成处理逻辑由子类实现
	bool IsActive() const override final;
	bool IsClosing() const override final;
	bool IsClosed() const override final;
protected:
	std::atomic<SessionState> state_{ Closed };//会话状态
	std::atomic<uint64_t> lastActivity_;
	uint64_t sessionId_, groupId_;
};

