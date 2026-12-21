#pragma once
#include "SocketOverlapped.h"

//废弃
struct IAsyncIOSession
{
	enum class SessionType {
		SocketSession = 0, OtherSession
	};
	virtual ~IAsyncIOSession() = default;

	virtual SessionType GetSessionType() const = 0;
	virtual uint64_t GetSessionId() const = 0;
	//会话生命周期
	virtual void Start() = 0;
	virtual bool IsActive() const = 0;
	virtual bool IsClosing() const = 0;
	virtual bool IsClosed() const = 0;
	virtual bool Stop() = 0;
	virtual bool OnSessionInvalid(DWORD bytesTransferred, SocketOverlapped* pOl, DWORD err) = 0;

	virtual bool OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err) = 0;
};

