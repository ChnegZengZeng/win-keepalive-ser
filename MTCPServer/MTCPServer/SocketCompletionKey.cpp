#include "pch.h"
#include "TCPSocket.h"
#include "SocketCompletionKey.h"

//uint32_t SocketCompletionKey::count_ = 0;
//uint64_t SocketCompletionKey::get_timestamp_ms()
//{
//	// 步骤1：获取当前时间点（UTC）
//	auto now = std::chrono::system_clock::now();
//	// 步骤2：转换为自 Unix 纪元以来的时长
//	auto duration = now.time_since_epoch();
//	// 步骤3：转换为毫秒数（uint64_t 避免溢出）
//	return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
//}
SocketCompletionKey::SocketCompletionKey() : socketHandle_(nullptr)
{
}

SocketCompletionKey::~SocketCompletionKey()
{
}

bool SocketCompletionKey::SetSocketHandle(std::unique_ptr<TCPSocket> socketHandle)
{
	socketHandle_ = std::move(socketHandle);
	return true;
}

std::unique_ptr<TCPSocket>& SocketCompletionKey::SocketHandle()
{
	// TODO: 在此处插入 return 语句
	return socketHandle_;
}

SOCKET SocketCompletionKey::GetNativeSocket()
{
	return socketHandle_->sock_;
}
