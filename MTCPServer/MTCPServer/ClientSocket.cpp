#include "pch.h"
#include "ClientSocket.h"
#include "OrderedMemoryPool.h"
#include "ClientOverlapped.h"

ClientSocket::ClientSocket(SOCKET s) : TCPSocket(TCPSocket::Type::Client, s)
    , memPoolRead_(std::make_unique<OrderedMemoryPool>(SocketOverlapped::OpType::Read))
    , memPoolWrite_(std::make_unique<OrderedMemoryPool>(SocketOverlapped::OpType::Write))
{
}

bool ClientSocket::PostRead()
{
	auto* pol = memPoolRead_->AllocOverlapped();
	if (nullptr == pol) return false;

	auto* polRW = dynamic_cast<ClientOverlapped*>(pol);
	if (nullptr == polRW) return false;
	//{
	//	uint64_t seq = polRW->data_.seq;
	//	std::string log{ std::format("投递read-{}", seq) };
	//	Global::g_logger.Write(log);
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

bool ClientSocket::PostWrite()
{
	auto* pol = memPoolWrite_->AllocOverlapped();
	if (nullptr == pol) return false;

	auto* polRW = dynamic_cast<ClientOverlapped*>(pol);
	if (nullptr == polRW) return false;

	if (!OrderedMemoryPool::IsValidOverlapped(*memPoolWrite_, polRW	)) {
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


std::string ClientSocket::RemoteAddrDesc()
{
    // TODO: 在此处插入 return 语句
    return remoteAddrDesc_;
}

bool ClientSocket::CleanSocket(SocketOverlapped* pol)
{
	memPoolRead_->ReleaseOverlapped(pol);
	return true;
}
