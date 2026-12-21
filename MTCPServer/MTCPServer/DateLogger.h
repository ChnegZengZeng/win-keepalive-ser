#pragma once
#include <string>
#include <fstream>
#include <mutex>
#include <chrono>
#include <ctime>
#include <cstdio>
#include <thread>
#include <sstream>
#include <iomanip>

class DateLogger {
public:
	// logDir: 日志目录，末尾不带斜杠，如 "logs"
	// baseName: 文件名前缀，如 "server" -> server_2026-12-19.log
	DateLogger(const std::string& logDir, const std::string& baseName)
		: logDir_(logDir), baseName_(baseName) {
	}

	~DateLogger() {
		std::lock_guard<std::mutex> lk(mtx_);
		if (ofs_.is_open()) ofs_.flush();
	}

	// 写入一条日志（自动加换行，自动加线程ID+时间前缀）
	void Write(const std::string& line) {
		std::lock_guard<std::mutex> lk(mtx_);
		EnsureFile();
		if (!ofs_.is_open()) return;
		std::string prefixed = Prefix() + line;
		ofs_.write(prefixed.data(), static_cast<std::streamsize>(prefixed.size()));
		ofs_.put('\n');
		ofs_.flush();
	}

	// 写入一条日志（不额外加换行，调用方自带；同样会加线程ID+时间前缀）
	void WriteRaw(const std::string& content) {
		std::lock_guard<std::mutex> lk(mtx_);
		EnsureFile();
		if (!ofs_.is_open()) return;
		std::string prefixed = Prefix() + content;
		ofs_.write(prefixed.data(), static_cast<std::streamsize>(prefixed.size()));
	}

	// 手动 flush（可选，析构时会 flush）
	void Flush() {
		std::lock_guard<std::mutex> lk(mtx_);
		if (ofs_.is_open()) ofs_.flush();
	}

private:
	void EnsureFile() {
		std::string today = TodayString();
		if (today == curDate_ && ofs_.is_open()) return; // 快速路径：日期没变

		if (ofs_.is_open()) ofs_.close();
		curDate_ = today;

		std::string path = logDir_ + "/" + baseName_ + "_" + today + ".log";
		ofs_.open(path, std::ios::out | std::ios::app | std::ios::binary);
	}

	// 生成前缀: "[tid] HH:MM:SS.mmm "
	static std::string Prefix() {
		auto now = std::chrono::system_clock::now();
		std::time_t t = std::chrono::system_clock::to_time_t(now);
		auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
			now.time_since_epoch()) % 1000;

		std::tm tm{};
#ifdef _WIN32
		localtime_s(&tm, &t);
#else
		localtime_r(&t, &tm);
#endif

		char timeBuf[32];
		std::snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d:%02d.%03d",
			tm.tm_hour, tm.tm_min, tm.tm_sec, static_cast<int>(ms.count()));

		std::ostringstream oss;
		oss << "[" << std::this_thread::get_id() << "] " << timeBuf << " ";
		return oss.str();
	}

	static std::string TodayString() {
		auto now = std::chrono::system_clock::now();
		std::time_t t = std::chrono::system_clock::to_time_t(now);
		std::tm tm{};
#ifdef _WIN32
		localtime_s(&tm, &t);
#else
		localtime_r(&t, &tm);
#endif
		char buf[16];
		std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
			tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
		return std::string(buf);
	}

	std::string logDir_;
	std::string baseName_;
	std::string curDate_;
	std::ofstream ofs_;
	std::mutex mtx_;
};
