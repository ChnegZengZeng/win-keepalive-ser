#pragma once
#if 0
#include "MTCP.h"
#include <thread>
class ClientSession;
class ListenSession;
class TCPServer
{
	friend class ClientSession;
	friend class ListenSession;
	// 连接分组数量
	static constexpr int INVALID_CONN_GROUP = 255;
	static constexpr int MAX_CONN_GROUPS = 16;
	static constexpr int MAX_CONNS = 500000;
public:
	enum class ThreadId
	{
		HandleIOCompletion = 0,
		HandleAccept,
		HandleRead,
		HandleWrite,
	};
	struct Config {
		std::string bind_address = "0.0.0.0";
		uint16_t port = 8080;
		size_t max_connections = 50000;
		size_t worker_threads = std::thread::hardware_concurrency();
		size_t io_threads = std::thread::hardware_concurrency() * 2;
		size_t backlog = 2048;
		//size_t receive_buffer_size = BufferPool::DEFAULT_BUFFER_SIZE;
		//size_t send_buffer_size = BufferPool::DEFAULT_BUFFER_SIZE;
		bool tcp_no_delay = true;//禁用Nagle算法
		bool tcp_keep_alive = true;
		uint32_t keep_alive_time = 120 * 1000;  // 60秒空闲则发出探测包
		uint32_t keep_alive_interval = 3 * 1000;  // 如果探测包没有响应，会每隔3秒发一次探测包。
	};
	struct CompletionMsg {
		Session* session_; //存储完成key用的
		PeerOVERLAPPED* ol_;//存储完成结果用的,内存都有内存池管理
		uint32_t bytesTransferred_;
	};
private:

	SOCKET listen_;
	ListenSession* listenSession_;
	HANDLE iocp_;
	std::atomic_bool running_{false};

	std::unordered_map<ThreadId, std::thread> threads_;
	std::vector<std::thread> waitIOCPThreads_;
	char workerSize_;
	Config config_;
	
	std::mutex acceptQMTX, readQMTX, writeQMTX;
	std::queue<CompletionMsg> acceptMsgQueue_;
	std::queue<CompletionMsg> readMsgQueue_;
	std::queue<CompletionMsg> writeMsgQueue_;

	static std::vector<std::shared_ptr<Session>> sessions_;
public:

	static DWORD CPU_CORE_NUM_;
public:
	TCPServer();
	~TCPServer();

	bool Initialize();//1 winsock库初始化, 2地址绑定，内存准备等，完成端口和工作线程准备
	bool Start();//接收客户端套接字
	bool Stop();//关闭所有套接字,停止投递IO操作，退出循环等待
	void AddSession(std::shared_ptr<Session> session);

	static uint32_t GetCPUProcess() {
		if (CPU_CORE_NUM_ == -1) {
			SYSTEM_INFO SystemInfo;
			GetSystemInfo(&SystemInfo);
			CPU_CORE_NUM_ = SystemInfo.dwNumberOfProcessors;
		}
		return CPU_CORE_NUM_;
	}
	static void ShowSessions();
private:
	bool setSocketOptions();
	bool associateIOCP();

	void HandleIOCompletion();

	void OnAcceptCompleted();
	void OnReadCompleted();
	void OnWriteCompleted();
};
#endif

