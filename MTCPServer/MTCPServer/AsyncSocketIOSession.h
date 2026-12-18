#pragma once
#include "Overlapped.h"
#include "SocketCompletionKey.h"
#include "IAsyncIOSession.h"
//异步IO套接字会话,也是套接字完成标识
class AsyncSocketIOSession : public SocketCompletionKey, public IAsyncIOSession
{
public:
	enum SessionState
	{
		Active = 0, Closed
	};
public:
	AsyncSocketIOSession();
	virtual ~AsyncSocketIOSession() = default;
	uint64_t get_timestamp_ms();
	//会话生命周期
	virtual void Start() = 0;
	virtual bool IsActive() const = 0;

	void SetSessionId(uint64_t id) { sessionId_ = id; }
protected:
	std::atomic<SessionState> state_{ Closed };//会话状态
	std::atomic<uint64_t> lastActivity_;
	uint64_t sessionId_;

	// 通过 IAsyncIOSession 继承
	void OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err) override final;

	virtual bool DealIOCompleted(DWORD bytesTransferred, Overlapped* ol, DWORD err) = 0;//具体的IO完成处理逻辑由子类实现
};

