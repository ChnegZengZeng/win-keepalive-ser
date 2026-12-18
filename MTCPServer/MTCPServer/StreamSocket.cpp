#include "pch.h"
#include "StreamSocket.h"
#include "OrderedMemoryPool.h"
#include "RWOverlapped.h"

StreamSocket::StreamSocket(SOCKET s) : TCPSocket(TCPSocket::Type::Stream, s)
    , memPoolRead_(std::make_unique<OrderedMemoryPool>(Overlapped::OpType::Read))
    , memPoolWrite_(std::make_unique<OrderedMemoryPool>(Overlapped::OpType::Write))
{
}

bool StreamSocket::PostRead()
{
	auto* pol = memPoolRead_->AllocOverlapped();
	auto* polRW = dynamic_cast<RWOverlapped*>(pol);
	//{
	//	uint64_t seq = polRW->data_.seq;
	//	std::string log{ std::format("投递read-{}", seq) };
	//	Global::printConsole(log);
	//}

	if (!OrderedMemoryPool::IsValidOverlapped(*memPoolRead_, polRW)) {
		throw std::runtime_error("alloc Read PeerOVERLAPPED error");
	}

	DWORD flags = 0, bytesRead = 0;
	int ret = ::WSARecv(sock_, &polRW->wsaBuf, 1, &bytesRead, &flags, &polRW->data_.ol_, NULL);
	if (SOCKET_ERROR == ret && ::WSAGetLastError() != ERROR_IO_PENDING) {
		std::string log(std::format("PostRead err {}", ::WSAGetLastError()));
		memPoolRead_->ReleaseOverlapped(polRW);
		return false;
	}
	return true;
}

bool StreamSocket::PostWrite()
{
	auto* pol = memPoolWrite_->AllocOverlapped();
	auto* polRW = dynamic_cast<RWOverlapped*>(pol);
	if (!OrderedMemoryPool::IsValidOverlapped(*memPoolWrite_, pol)) {
		throw std::runtime_error("alloc Write PeerOVERLAPPED error");
	}
	//写数据
	std::string message("hello world!!");
	memcpy(polRW->wsaBuf.buf, message.c_str(), message.size());
	polRW->wsaBuf.len = (ULONG)message.size();

	DWORD bytesSent = 0;
	int ret = ::WSASend(sock_, &polRW->wsaBuf, 1, &bytesSent, 0, &polRW->data_.ol_, NULL);
	if (ret == SOCKET_ERROR && ::WSAGetLastError() != ERROR_IO_PENDING) {
		std::string log(std::format("PostWrite err {}", ::WSAGetLastError()));
		memPoolWrite_->ReleaseOverlapped(pol);
		return false;
	}
	return true;
}

void StreamSocket::SetRemoteAddr(std::string ip, std::string port)
{
    remoteAddrDesc_ = ip + std::string(":") + port;
}

std::string StreamSocket::RemoteAddrDesc()
{
    // TODO: 在此处插入 return 语句
    return remoteAddrDesc_;
}
