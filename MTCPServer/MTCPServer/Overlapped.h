#pragma once
class Overlapped
{
public:
	enum OpType
	{
		Accept = 0, Read, Write, Unknown
	};
public:

	Overlapped();
	Overlapped(OpType op);
	virtual ~Overlapped()=default;

public:
	struct OverlappedData
	{
		OVERLAPPED ol_;
		OpType op_;
		std::atomic<Overlapped*> owner{ nullptr }; // 发布 owner，保证可见性
		std::atomic<bool> IsFree{ true };
		uint64_t seq, poolIdx;
	} data_;
};

