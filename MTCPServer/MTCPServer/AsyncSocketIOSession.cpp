#include "pch.h"
#include "TCPSocket.h"
#include "AsyncSocketIOSession.h"
#include "SocketOverlapped.h"
#include "AcceptorSession.h"
#include "AcceptorOverlapped.h"

AsyncSocketIOSession::AsyncSocketIOSession() : lastActivity_(Global::get_timestamp_ms())
, state_(SessionState::Closed), groupId_(0), sessionId_(0)
{
}

AsyncSocketIOSession::~AsyncSocketIOSession()
{
}

//此处ov肯定不为nullptr,但是可能由失败的IO操作需要具体会话继续处理，成功的IO也可能存在0字节情况。
bool AsyncSocketIOSession::OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err)
{
	//CONTAINING_RECORD宏的第一个参数是指向OVERLAPPED结构体的指针，
// 第二个参数是包含OVERLAPPED结构体的结构体类型，第三个参数是OVERLAPPED结构体在包含结构体中的成员名称。
//返回值是一个指向包含结构体的指针，通过这个指针可以访问包含结构体中的其他成员。
	SocketOverlapped::OverlappedData* pData = CONTAINING_RECORD(ol, SocketOverlapped::OverlappedData, ol_);
	if (nullptr == pData) return false;
	SocketOverlapped* pOl = pData->owner.load(std::memory_order_acquire);
	if (nullptr == pOl) return false;

	return DealIOCompleted(bytesTransferred, pOl, err);
}

bool AsyncSocketIOSession::IsActive() const
{
	return state_ == SessionState::Active;
}

bool AsyncSocketIOSession::IsClosing() const
{
	return state_ == SessionState::Closing;
}

bool AsyncSocketIOSession::IsClosed() const
{
	return state_ == SessionState::Closed;
}

IAsyncIOSession::SessionType AsyncSocketIOSession::GetSessionType() const
{
	return IAsyncIOSession::SessionType::SocketSession;
}

uint64_t AsyncSocketIOSession::GetSessionId() const
{
	return sessionId_;
}
