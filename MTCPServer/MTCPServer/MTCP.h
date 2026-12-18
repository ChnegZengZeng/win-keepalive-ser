#pragma once
//先将共用头文件全部按照一定顺序写上,后续再考虑优化头文件是否包含问题,可以避免很多莫名其妙的编译问题

constexpr int INVALID_INDEX = -1;

struct PeerOVERLAPPED {
	static constexpr int BUFFER_SIZE = 4096;
	friend class OrderedMemoryPool;
public:
	PeerOVERLAPPED();
	~PeerOVERLAPPED() {}
	enum struct Operate
	{
		Accept = 0,
		Read,
		Write,
		Unknown
	};
	SOCKET Socket();//只允许获取副本
	Operate Op();
public:
	OVERLAPPED ol;//此处禁止非内核修改
	WSABUF wsaBuf;//数据缓冲区引用
	uint64_t sequence;//连接缓冲区块的序号
	bool IsFree;
private:
	SOCKET socket_;
	char buffer_[BUFFER_SIZE];
	Operate op_;
	uint64_t size_;

};

void LOGSOUT(const char* data);
