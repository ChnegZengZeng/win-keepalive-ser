#include "pch.h"
#include "OrderedMemoryPool.h"
#include "AcceptorOverlapped.h"
#include "ClientOverlapped.h"

OrderedMemoryPool::OrderedMemoryPool(OpType op)
    : op_(op)
	, curIdx_(0)
	, seqAlloc_(0)
{
    int blockSize = 0;
    switch (op_)
    {
    case SocketOverlapped::OpType::Accept:
	{
		cacheName_ = "Accept";
		blockSize = MEMORY_ACCEPT_SIZE;
		freeBlocks_.reserve(static_cast<size_t>(blockSize));
		for (int i = 0; i < blockSize; ++i)
		{
			//此处应该按照类型构造
			auto& blockOl = freeBlocks_.emplace_back(std::make_unique<AcceptorOverlapped>());
			blockOl->data_.op_ = op_;
			blockOl->data_.IsFree = true;
			blockOl->data_.owner = blockOl.get();
			blockOl->data_.seq = 0;//包序号这里不是位置
			blockOl->data_.poolIdx = i;
		}
		break;
	}
    case SocketOverlapped::OpType::Read:
	{
		cacheName_ = "Read";
		blockSize = MEMORY_READ_SIZE;
		freeBlocks_.reserve(static_cast<size_t>(blockSize));
		for (int i = 0; i < blockSize; ++i)
		{
			//此处应该按照类型构造
			auto& blockOl = freeBlocks_.emplace_back(std::make_unique<ClientOverlapped>(SocketOverlapped::OpType::Read));
			blockOl->data_.op_ = op_;
			blockOl->data_.IsFree = true;
			blockOl->data_.owner = blockOl.get();
			blockOl->data_.seq = 0;//包序号这里不是位置
			blockOl->data_.poolIdx = i;
		}
		break;
	}
    case SocketOverlapped::OpType::Write:
	{
		cacheName_ = "Write";
		blockSize = MEMORY_WRITE_SIZE;
		freeBlocks_.reserve(static_cast<size_t>(blockSize));
		for (int i = 0; i < blockSize; ++i)
		{
			//此处应该按照类型构造
			auto& blockOl = freeBlocks_.emplace_back(std::make_unique<ClientOverlapped>(SocketOverlapped::OpType::Write));
			blockOl->data_.op_ = op_;
			blockOl->data_.IsFree = true;
			blockOl->data_.owner = blockOl.get();
			blockOl->data_.seq = 0;//包序号这里不是位置
			blockOl->data_.poolIdx = i;
		}
		break;
	}
    default:
        break;
    }
}


bool OrderedMemoryPool::IsValidOverlapped(OrderedMemoryPool& pool, SocketOverlapped* ol)
{
	if (ol == nullptr) return false;
	if (ol->data_.op_ != pool.op_) return false;

    switch (pool.op_)
    {
	case SocketOverlapped::OpType::Accept:
	{
		auto olAccept = dynamic_cast<AcceptorOverlapped*>(ol);
		if (olAccept != nullptr && olAccept->IsValid()) {
			return true;
		}
	}
	break;
	case SocketOverlapped::OpType::Read:
	case SocketOverlapped::OpType::Write:
    {
		auto olRW = dynamic_cast<ClientOverlapped*>(ol);
        if (olRW != nullptr && olRW->IsValid()) {
			return true;
		}
    }
    default:
        break;
    }
    return false;
}

SocketOverlapped* OrderedMemoryPool::AllocOverlapped()
{
    std::lock_guard<std::mutex> lk(mutex_);
    if (freeBlocks_.empty()) return nullptr;

    size_t n = freeBlocks_.size();
    // 从 curIdx_ 开始环形扫描，找到第一个 IsFree
    for (size_t i = 0; i < n; ++i)
    {
        size_t idx = (curIdx_ + i) % n;
        SocketOverlapped* p = freeBlocks_[idx].get();
        if (p->data_.IsFree)
        {
            p->data_.IsFree = false;
			p->data_.seq = seqAlloc_++;//给出当前申请的序号，单调递增
            curIdx_ = (idx + 1) % n; // 下一次从下一个位置开始查找
			{
				uint64_t seq = p->data_.seq;
				std::string log{ std::format("申请缓存,类型<{}>-序号<{}>", cacheName_, seq) };
				Global::g_logger.Write(log);
			}
            return p;
        }
    }
    // 池耗尽
	Global::g_logger.Write("内存池耗尽了");
    return nullptr;
}

void OrderedMemoryPool::ReleaseOverlapped(SocketOverlapped* pol)
{
	if (pol == nullptr) return;
	if (pol->data_.op_ != op_) return ;
    {
        std::lock_guard<std::mutex> memPoolLock(mutex_);
        pol->data_.IsFree = true;

		{
			uint64_t seq = pol->data_.seq;
			std::string log{ std::format("归还缓存,类型<{}>-序号<{}>", cacheName_, seq) };
			Global::g_logger.Write(log);
		}
    }
}

bool OrderedMemoryPool::Empty() const
{
	std::lock_guard<std::mutex> memPoolLock(mutex_);
	for (const auto& block : freeBlocks_)
	{
		if (!block->data_.IsFree)
		{
			return false; // 有未释放的块
		}
	}
	return true; // 所有块都已释放
}
