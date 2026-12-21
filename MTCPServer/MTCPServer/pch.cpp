#include "pch.h"

namespace Global
{
    std::string format_now_format() {
        auto tp = std::chrono::system_clock::now();
        return std::format("{:%Y-%m-%d %H:%M:%S}", tp);
    }
	void printConsole(std::string log) {
		static std::mutex mtx;
		std::lock_guard lc(mtx);
		//std::cout << log << std::endl;
		log += "\n";
		std::cout << log;
	}
	uint64_t get_timestamp_ms()
	{
		// 步骤1：获取当前时间点（UTC）
		auto now = std::chrono::system_clock::now();
		// 步骤2：转换为自 Unix 纪元以来的时长
		auto duration = now.time_since_epoch();
		// 步骤3：转换为毫秒数（uint64_t 避免溢出）
		return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
	}



	std::unique_ptr<TCPSerIOCP> iocpSer = nullptr;

	DateLogger g_logger("logs", "server");
}
