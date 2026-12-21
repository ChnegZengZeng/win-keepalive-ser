#pragma once

#include <vector>
#include <mutex>
#include <optional>
#include <algorithm>

class IDPool {
public:
	explicit IDPool(size_t max_size = 50000) : max_size_(max_size) {
		// 预填充所有ID，避免运行时分配内存
		free_ids_.reserve(max_size_);
		for (size_t i = 0; i < max_size_; ++i) {
			free_ids_.push_back(max_size_ -1 - i);
		}
	}

	// 分配一个ID
	std::optional<size_t> acquire() {
		std::lock_guard<std::mutex> lock(mutex_);
		if (free_ids_.empty()) {
			return std::nullopt; // 池已满
		}
		size_t id = free_ids_.back();
		free_ids_.pop_back();
		return id;
	}
	bool ValidID(size_t id) const {
		return id < max_size_;
	}
	// 回收一个ID
	void release(size_t id) {
		if (id >= max_size_) return; // 非法ID保护
		std::lock_guard<std::mutex> lock(mutex_);
		// 防止重复释放（可选，视业务严谨度而定）
		 if (std::find(free_ids_.begin(), free_ids_.end(), id) == free_ids_.end()) {
			free_ids_.push_back(id);
		 }
	}

private:
	size_t max_size_;
	std::vector<size_t> free_ids_; // 作为栈使用，push_back/pop_back 效率 O(1)
	std::mutex mutex_;
};
