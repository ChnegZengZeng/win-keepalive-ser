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
		OutputDebugString(log.c_str());
	}
	std::unique_ptr<TCPSerIOCP> iocpSer = nullptr;
}
