#include "pch.h"
#include "IOContext.h"

IOContext::IOContext() :iocp_(nullptr)
, running_(false)
{
}

IOContext::~IOContext()
{
	onDestroy();
}
bool IOContext::Init(Config& config)
{
	if (running_.load()) return true;

	workerCount_ = config.iocp_worker_threads_;
	//接收器会话和客户端会话的ID池
	sessionIdPool_ = std::make_unique<IDPool>(config.maxConnections_ + config.maxPortCnt);
	iocp_ = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
	if (iocp_ == NULL)
	{
		std::string errMsg = std::format("CreateIoCompletionPort failed: {}", ::GetLastError());
		throw std::logic_error("CreateIoCompletionPort");
	}
	if (workerCount_ == 0)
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
	session_map_.clear();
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

bool IOContext::attachHandle(HANDLE handle, std::weak_ptr<IAsyncIOSession> session)
{
	if (!running_ || !iocp_) return false;
	if (handle == INVALID_HANDLE_VALUE) return false;
	auto session_ptr = session.lock();
	if (!session_ptr) return false;//对象不存在,无法拿到新的共享指针

	auto session_id = session_ptr->GetSessionId();
	//附加信息是一个会话的裸指针
	HANDLE h = CreateIoCompletionPort(handle, iocp_, session_id, 0);
	if (!h) {
		std::cerr << "CreateIoCompletionPort(socket) failed: " << GetLastError() << std::endl;
		throw std::logic_error("CreateIoCompletionPort(handle, iocp_, key, 0)");
		return false;
	}
	session_map_[session_id] = session;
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
		DWORD err = ok ? 0 : GetLastError();

		//总开关
		if (!running_) break;
		if (!ok) {//IO失败
			if (ov != nullptr)
			{//可以定位到重叠结构,继续传递,由具体会话根据错误码处理.
				Global::g_logger.Write(std::format("GetQueuedCompletionStatus failed transmit: err:{}, key:{}, bytes:{}, running:{}",
					err, key, bytes, running_.load()));
			}
			else {//没有取到完成包,根据错误码立即处理.
				Global::g_logger.Write(std::format(
					"GetQueuedCompletionStatus failed no-packet, err: {}, exit worker", err));
				break;
			}
		}

		if (ok && ov ==nullptr) {
			Global::g_logger.Write("空唤醒,退出工作线程");
			break;
		}
		// 找到对应会话并派发
		std::shared_ptr<IAsyncIOSession> sess;
		uint64_t session_id = key;
		{
			std::lock_guard<std::mutex> lg(session_map_mtx_);

			auto it = session_map_.find(session_id);
			if (it != session_map_.end()) {
				sess = it->second.lock();
				if (sess) {
					//此处ov肯定不为nullptr,但是可能由失败的IO操作需要具体会话根据err继续处理，成功的IO也可能存在0字节情况。
					try {
						if (!sess->OnIOCompleted(bytes, ov, err)) {
							Global::g_logger.Write(std::format("Session OnIOCompleted failed: session_id: {}", session_id));
						}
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
					Global::g_logger.Write(std::format("会话:{}已经不存在,清除引用", session_id));
					session_map_.erase(it);
				}
			}

		}

	}
}

void IOContext::RemoveSession(IAsyncIOSession* session)
{
	session_map_.erase((ULONG_PTR)session);
	//套接字关闭,会话中套接字和IOCP句柄的关联由内核自动取消.
}

uint64_t IOContext::AcquireSessionId()
{
	if(sessionIdPool_) {
		auto id = sessionIdPool_->acquire();
		if (!id.has_value()) {
			throw std::runtime_error("No available session ID");
		}
		return id.value();
	}
	return false;
}

bool IOContext::ReleaseSessionId(uint64_t id)
{
	if (sessionIdPool_) {
		sessionIdPool_->release(id);
		return true;
	}
	return false;
}
