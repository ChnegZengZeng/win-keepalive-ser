#pragma once
class SocketOverlapped
{
public:
	enum OpType
	{
		Accept = 0, Read, Write, Unknown
	};
public:

	SocketOverlapped();
	SocketOverlapped(OpType op);
	virtual ~SocketOverlapped()=default;

public:
	struct OverlappedData
	{
		OVERLAPPED ol_;
		OpType op_;
		std::atomic<SocketOverlapped*> owner{ nullptr }; // 发布 owner，保证可见性
		std::atomic<bool> IsFree{ true };
		uint64_t seq, poolIdx;
	} data_;
};

