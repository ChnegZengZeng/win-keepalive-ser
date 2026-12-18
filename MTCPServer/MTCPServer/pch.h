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
#include "TCPSerIOCP.h"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "mswsock.lib")

namespace Global
{
	std::string format_now_format();
	void printConsole(std::string log);
	extern std::unique_ptr<TCPSerIOCP> iocpSer;
}
