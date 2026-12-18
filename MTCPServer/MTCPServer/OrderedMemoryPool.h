#pragma once
#include <vector>
#include <mutex>
#include "Overlapped.h"
#include <WinSock2.h>
// overapped 内存池：容器持有对象，外部只使用裸指针（不得 delete）
class OrderedMemoryPool
{
public:
    static constexpr int MEMORY_ACCEPT_SIZE = 64,
        MEMORY_READ_SIZE = 256,
        MEMORY_WRITE_SIZE = 128;

    using OpType = typename Overlapped::OpType;

    explicit OrderedMemoryPool(OpType op);
    ~OrderedMemoryPool() = default;

    static bool IsValidOverlapped(OrderedMemoryPool& pool, Overlapped* ol);

    // 外部获得裸指针，必须调用 ReleaseOverlapped 归还
    Overlapped* AllocOverlapped();
    void ReleaseOverlapped(Overlapped* pol);

private:
    OpType op_;
	std::string cacheName_;
    size_t curIdx_; // next search start (环形扫描起点)
	uint64_t seqAlloc_;//申请序号，单调递增
    std::vector<std::unique_ptr<Overlapped>> freeBlocks_; // 池内持有对象，避免 shared_ptr 原子开销
    mutable std::mutex mutex_;
};
