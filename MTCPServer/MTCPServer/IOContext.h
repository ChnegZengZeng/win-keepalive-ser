#pragma once
#include "IAsyncIOSession.h"
#include <functional>
//基于完成端口的IO调度上下文
class IOContext
{
public:
	using Handler = std::function<void()>;
	IOContext();
	~IOContext();
	bool Init(size_t workerCount = 0);
	void onDestroy();
	//投递普通任务（非IOCP事件）
	void post(Handler handler);
	//注册<套接字,session>到IOCP
	bool attachHandle(HANDLE handle, std::weak_ptr<IAsyncIOSession> AsyncSession);
	// 在 IOCP 上发布一个完成（可用于唤醒或发送用户自定义完成）
	bool post_iocp_status(ULONG_PTR completionKey, DWORD bytes = 0, OVERLAPPED* ov = nullptr);
private:
	void worker_loop();
	void process_task_queue_once();

private:
	HANDLE iocp_;
	std::vector<std::thread> workers_;
	size_t workerCount_;
	std::atomic<bool> running_;

	// 任务队列（post）
	std::mutex queue_mtx_;
	std::condition_variable queue_cv_;
	std::deque<Handler> task_queue_;

	// completion key -> weak_ptr<session>
	std::mutex map_mtx_;
	std::unordered_map<ULONG_PTR, std::weak_ptr<IAsyncIOSession>> session_map_;

};

