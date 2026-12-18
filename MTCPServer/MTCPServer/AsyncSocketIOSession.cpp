#include "pch.h"
#include "TCPSocket.h"
#include "AsyncSocketIOSession.h"
#include "Overlapped.h"
#include "ListenSession.h"
#include "AcceptOverlapped.h"

AsyncSocketIOSession::AsyncSocketIOSession() : SocketCompletionKey()
, lastActivity_(get_timestamp_ms())
,state_(SessionState::Closed)
{
}

uint64_t AsyncSocketIOSession::get_timestamp_ms()
{
	// 步骤1：获取当前时间点（UTC）
	auto now = std::chrono::system_clock::now();
	// 步骤2：转换为自 Unix 纪元以来的时长
	auto duration = now.time_since_epoch();
	// 步骤3：转换为毫秒数（uint64_t 避免溢出）
	return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}

void AsyncSocketIOSession::OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err)
{
	//切面日志记录,根据套接字类型和重叠结构类型记录日志
	std::string socketTp = (socketHandle_->Type::Acceptor == socketHandle_->tp_) ? "Acceptor" : "Stream";
	std::string newSocket;
	//根据overlapped确定内存池信息
	std::string overlappedTp;
	if (err) {
		std::string log = std::format("AsyncSocketIOSession::OnIOCompleted error: {}", err);
		Global::printConsole(log);
	}
	//CONTAINING_RECORD宏的第一个参数是指向OVERLAPPED结构体的指针，
// 第二个参数是包含OVERLAPPED结构体的结构体类型，第三个参数是OVERLAPPED结构体在包含结构体中的成员名称。
//返回值是一个指向包含结构体的指针，通过这个指针可以访问包含结构体中的其他成员。
	Overlapped::OverlappedData* pData = CONTAINING_RECORD(ol, Overlapped::OverlappedData, ol_);
	Overlapped* pOl = pData->owner.load(std::memory_order_acquire);
	switch (pOl->data_.op_)
	{
	case Overlapped::OpType::Accept:
	{
		overlappedTp = "Accept";
		AcceptOverlapped* acceptOl = dynamic_cast<AcceptOverlapped*>(pOl);
		if (acceptOl != nullptr) {
			newSocket = std::format(",新套接字-{}", acceptOl->streamSock_);
		}
	}
	break;
	case Overlapped::OpType::Read:
	{
		overlappedTp = "Read";
	}
	break;
	case Overlapped::OpType::Write:
	{
		overlappedTp = "Write";
	}
	break;
	default:
		overlappedTp = "Unknown";
		break;
	}

	{
		std::string log = std::format("[IO完成]<套接字-{},类型-{}{}>;重叠结构:<序号-{},所属内存池类型-{},位置-{},字节数-{}>",  
			socketHandle_->sock_, socketTp, newSocket,
			pOl->data_.seq, overlappedTp, pOl->data_.poolIdx, bytesTransferred);
		Global::printConsole(log);
	}
	
	DealIOCompleted(bytesTransferred, pOl, err);
}
