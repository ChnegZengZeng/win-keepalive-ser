#pragma once
struct Config
{
	std::string ip_ = "0.0.0.0";
	uint16_t port_ = 8080;
	size_t maxConnections_ = 50000;
	size_t maxPortCnt = 10;
	uint8_t iocp_worker_threads_ = 0;
};

