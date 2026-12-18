#include "pch.h"
#include "TCPSerIOCP.h"
#include "ListenSession.h"

TCPSerIOCP::TCPSerIOCP()
{
}
uint32_t TCPSerIOCP::GetCPUProcess()
{
	SYSTEM_INFO sysInfo;
	GetSystemInfo(&sysInfo);
	return sysInfo.dwNumberOfProcessors;
}

bool TCPSerIOCP::InitWinSock()
{
	std::atomic_bool initialized{ false };
	if (initialized) {
		return true;
	}
	WSADATA wsd;
	if (WSAStartup(MAKEWORD(2, 2), &wsd) != 0)
	{
		std::string errMsg = std::format("WSAStartup() failed with error: {}", WSAGetLastError());
		throw std::logic_error(errMsg);
	}
	if (LOBYTE(wsd.wVersion) != 2 || HIBYTE(wsd.wVersion) != 2) {
		std::string errMsg = std::format("WinSock Version error: expected 2.2, got {}.{}", LOBYTE(wsd.wVersion), HIBYTE(wsd.wVersion));
		throw std::logic_error(errMsg);
	}
	initialized = true;
	return true;
}

TCPSerIOCP::~TCPSerIOCP()
{
}

bool TCPSerIOCP::Configure()
{
	//读取配置文件config.ini，设置服务器参数等
	std::ifstream configFile("config.ini");
	if (!configFile.is_open()) {
		std::cerr << "无法打开配置文件 config.ini" << std::endl;
		return false;
	}
	// 解析配置文件
	//模拟解析到结果
	ip_ = "0,0,0,0";
	port_ = 8080;
	maxConnections_ = 50000;
	return false;
}

bool TCPSerIOCP::Init()
{
	//1 winsock库初始化, 2地址绑定，内存准备等，完成端口和工作线程准备
	//1 winsock库初始化
	if (!InitWinSock()) {
		throw std::logic_error("InitWinSock");
		return false;
	}
	//启动空的iocontext
	if (!ioctx_.Init()) {
		std::string log{ "Failed to start IOContext" };
		throw std::logic_error("ioctx_.Init()");
		return false;
	}
	//创建监听器对象指针并初始化启动监听
	listenSession_ = std::make_unique<ListenSession>();
	//监听会话附着到ioctx;
	ioctx_.attachHandle((HANDLE)listenSession_->GetNativeSocket(), listenSession_);
	return true;
}

bool TCPSerIOCP::Start()
{
	//1 开始监听,投递接收任务
	listenSession_->Start();
	return true;
}

std::unique_ptr<TCPSerIOCP> TCPSerIOCP::Create()
{
	//不要使用 std::make_unique,他会访问私有构造,可以使用裸指针初始化一个unique_ptr,因为成员函数可以访问私有构造，构造出一个裸指针
	return std::unique_ptr<TCPSerIOCP>(new TCPSerIOCP());
}

IOContext& TCPSerIOCP::GetIOContext()
{
	// TODO: 在此处插入 return 语句
	return ioctx_;
}
