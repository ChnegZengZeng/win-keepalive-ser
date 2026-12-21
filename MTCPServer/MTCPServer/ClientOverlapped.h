#pragma once
#include "SocketOverlapped.h"
//读写操作的重叠结构
class ClientOverlapped : public SocketOverlapped
{
public:
	WSABUF wsaBuf;
	std::unique_ptr<char[]> buffer;//一次性读写完成最多可处理的字节数
public:
	ClientOverlapped(OpType type);
	virtual ~ClientOverlapped()=default;

	bool IsValid() const {
		//已分配,操作类型匹配,且拥有者就是this
		return !data_.IsFree.load() && data_.owner.load() == this
			&& wsaBuf.buf!= nullptr && wsaBuf.len >0;
	}
};

