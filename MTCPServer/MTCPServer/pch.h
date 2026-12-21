#pragma once
#include <winsock2.h>
#include<WS2tcpip.h>
#include <mswsock.h>
#include <windows.h>
#include <vector>
#include <memory>
#include <atomic>
#include <unordered_map>
#include <queue>
#include<string>
#include <format>
#include <iostream>
#include <mstcpip.h>
#include <chrono>
#include<mutex>
#include<fstream>
#include "nlohmann/json.hpp"
#include "DateLogger.h"

#include "TCPSerIOCP.h"

using json = nlohmann::json;
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "mswsock.lib")

namespace Global
{
	std::string format_now_format();
	//void printConsole(std::string log);
	uint64_t get_timestamp_ms();

	extern std::unique_ptr<TCPSerIOCP> iocpSer;
	extern 	DateLogger g_logger;
}
