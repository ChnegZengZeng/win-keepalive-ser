#pragma once
#include "IAsyncIOSession.h"
#include "AsyncSocketIOSession.h"
#include <functional>
#include "IDPool.h"
#include "Config.h"
//基于完成端口的IO调度上下文
class IOContext
{
public:
	using Handler = std::function<void()>;
	IOContext();
	~IOContext();
	bool Init(Config& config);
	void onDestroy();
	//投递普通任务（非IOCP事件）
	void post(Handler handler);
	//注册<套接字,session>到IOCP
	bool attachHandle(HANDLE handle, std::weak_ptr<IAsyncIOSession> session);
	// 在 IOCP 上发布一个完成（可用于唤醒或发送用户自定义完成）
	bool post_iocp_status(ULONG_PTR completionKey, DWORD bytes = 0, OVERLAPPED* ov = nullptr);
	void RemoveSession(IAsyncIOSession* session);
	uint64_t AcquireSessionId();
	bool  ReleaseSessionId(uint64_t id);
private:
	void worker_loop();

private:
	HANDLE iocp_;
	std::vector<std::thread> workers_;
	size_t workerCount_;
	std::atomic<bool> running_;

	// 任务队列（post）
	std::mutex queue_mtx_;
	std::condition_variable queue_cv_;
	std::deque<Handler> task_queue_;
	// KEY不能存智能指针,不便管理对象,可以通过ID映射到对象,用智能指针管理会话对象,所有会话映射都在这里,包括不同分组的会话
	//weak_ptr对控制块保活,shared_ptr对对象保活,weak_ptr不会增加引用计数,调用lock会拷贝一个新的shared_ptr,增加引用计数,shared_ptr会增加引用计数
	std::mutex session_map_mtx_;
	std::unordered_map<uint64_t, std::weak_ptr<IAsyncIOSession>> session_map_;
	std::unique_ptr<IDPool> sessionIdPool_;//所有会话的ID池,其中acceptro会话在TCPSerIOCP中持有,client会话在AcceptorSession中持有
};

