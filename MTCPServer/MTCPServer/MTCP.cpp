#include "pch.h"
#include "MTCP.h"

PeerOVERLAPPED::PeerOVERLAPPED(): socket_(INVALID_SOCKET), sequence(INVALID_INDEX)
	, op_(PeerOVERLAPPED::Operate::Unknown), IsFree(true), size_(0)
{
	wsaBuf.buf = buffer_;
	wsaBuf.len = sizeof(buffer_);
	memset(&ol, 0, sizeof(OVERLAPPED));//这个是必须有的,否则投递IO操作必定失败
	memcpy(buffer_, "我是无效字符", sizeof("我是无效字符"));
}
SOCKET PeerOVERLAPPED::Socket() {
	return socket_;
}

PeerOVERLAPPED::Operate PeerOVERLAPPED::Op()
{
	return op_;
}

void LOGSOUT(const char* data) {
	std::mutex logMtx;
	std::lock_guard<std::mutex> logLc(logMtx);
	std::cout << data <<" ";
}
