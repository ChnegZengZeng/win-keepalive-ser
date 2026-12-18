#include "pch.h"
#include "IOContext.h"
#include "Overlapped.h"

IOContext::IOContext() :iocp_(nullptr)
, running_(false)
{
	SYSTEM_INFO sysInfo;
	GetSystemInfo(&sysInfo);
	workerCount_ = sysInfo.dwNumberOfProcessors;
}

IOContext::~IOContext()
{
	onDestroy();
}
bool IOContext::Init(size_t workerCount)
{
	if (running_.load()) return true;
	workerCount_ = workerCount;

	iocp_ = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
	if (iocp_ == NULL)
	{
		std::string errMsg = std::format("CreateIoCompletionPort failed: {}", ::GetLastError());
		throw std::logic_error("CreateIoCompletionPort");
		return false;
	}
	if (workerCount == 0)
	{
		SYSTEM_INFO sysInfo;
		GetSystemInfo(&sysInfo);
		workerCount_ = sysInfo.dwNumberOfProcessors;
	}

	running_.store(true);
	for (size_t i = 0; i < workerCount_; ++i) {
		workers_.emplace_back([this] { this->worker_loop(); });
	}
	return true;
}

void IOContext::onDestroy()
{
	bool expected = true;
	if (!running_.compare_exchange_strong(expected, false)) {
		// 如果 expected==true -> we set to false; but if it was false, we still need to wake threads
		running_.store(false);
	}
	else {
		// we changed to false by CAS
	}

	// 唤醒所有工作线程：向 IOCP 发出空的 Completion 来唤醒
	for (size_t i = 0; i < workers_.size(); ++i) {
		PostQueuedCompletionStatus(iocp_, 0, 0, nullptr);
	}

	// 也通知任务等待队列
	{
		std::lock_guard<std::mutex> lg(queue_mtx_);
		queue_cv_.notify_all();
	}

	for (auto& t : workers_) {
		if (t.joinable()) t.join();
	}
	workers_.clear();

	if (iocp_) {
		CloseHandle(iocp_);
		iocp_ = nullptr;
	}

	// 清理 session map
	{
		std::lock_guard<std::mutex> lg(map_mtx_);
		session_map_.clear();
	}
}

void IOContext::post(Handler handler)
{
	if (!handler) return;
	{
		std::lock_guard<std::mutex> lg(queue_mtx_);
		task_queue_.push_back(std::move(handler));
	}
	// 使用 IOCP 的机制唤醒一个 worker（也可使用 condition_variable 独立唤醒）
	PostQueuedCompletionStatus(iocp_, 0, 0, nullptr);
}

bool IOContext::attachHandle(HANDLE handle, std::weak_ptr<IAsyncIOSession> asyncSession)
{
	if (!running_ || !iocp_) return false;
	auto session = asyncSession.lock();
	if (!session) return false;
	if (handle == INVALID_HANDLE_VALUE) return false;
	ULONG_PTR key = reinterpret_cast<ULONG_PTR>(session.get());
	//套接字类型何以判定会话类型
	HANDLE h = CreateIoCompletionPort(handle, iocp_, key, 0);
	if (!h) {
		std::cerr << "CreateIoCompletionPort(socket) failed: " << GetLastError() << std::endl;
		throw std::logic_error("CreateIoCompletionPort(handle, iocp_, key, 0)");
		return false;
	}
	{
		std::lock_guard<std::mutex> lg(map_mtx_);
		session_map_[key] = session;
	}
	return true;
}

bool IOContext::post_iocp_status(ULONG_PTR completionKey, DWORD bytes, OVERLAPPED* ov)
{
	if (!iocp_) return false;
	if (!PostQueuedCompletionStatus(iocp_, bytes, completionKey, ov)) {
		std::string errMsg = std::format("PostQueuedCompletionStatus failed: {}", GetLastError());
		return false;
	}
	return true;
}

void IOContext::worker_loop()
{
	while (running_) {
		DWORD bytes = 0;
		ULONG_PTR key = 0;
		LPOVERLAPPED ov = nullptr;
		BOOL ok = GetQueuedCompletionStatus(iocp_, &bytes, &key, &ov, INFINITE);
		DWORD err = ok ? 0 : WSAGetLastError();
		// 优先处理任务队列中的用户任务,这样可以避免在高负载时IO事件过多导致用户任务长时间得不到处理
		process_task_queue_once();

		if (!running_) break;
		// key==0 且 ov==nullptr 表示一个空唤醒（可能用于唤醒线程执行任务）
		if (key == 0 && ov == nullptr) {
			// 仅用于唤醒以处理 task_queue_
			continue;
		}

		// 找到对应会话并派发
		std::shared_ptr<IAsyncIOSession> sess;
		{
			std::lock_guard<std::mutex> lg(map_mtx_);
			auto it = session_map_.find(key);
			if (it != session_map_.end()) {
				sess = it->second.lock();
				if (!sess) {
					// 会话已经被销毁：移除映射
					session_map_.erase(it);
				}
			}
		}
		if (sess) {
			// 调用会话的完成回调（用户需在此处理 overlapped 和错误）
			try {
				sess->OnIOCompleted(bytes, ov, err);
			}
			catch (const std::exception& ex) {
#ifdef _DEBUG
				std::cerr << "Session OnIOCompleted exception: " << ex.what() << std::endl;
#endif
			}
			catch (...) {
#ifdef _DEBUG
				std::cerr << "Session OnIOCompleted unknown exception" << std::endl;
#endif
			}
		}
		else {
			// 未找到会话：可能会话已析构，若 ov 不空需要用户侧处理/释放
			// 如果 ov 不为空且由用户分配，用户需保证能在此情况下安全释放；此处无法处理。
		}
	}
}

void IOContext::process_task_queue_once()
{
	//暂时不处理用户任务，先专注IO事件的处理，后续再完善用户任务的调度机制
#if 0
	IOContext::Handler h;
	{
		std::lock_guard<std::mutex> lg(queue_mtx_);
		if (!task_queue_.empty()) {
			h = std::move(task_queue_.front());
			task_queue_.pop_front();
		}
	}
	if (h) {
		try { h(); }
		catch (...) {
#ifdef _DEBUG
			std::cerr << "IOContext task exception\n";
#endif
		}
	}
#endif
}
