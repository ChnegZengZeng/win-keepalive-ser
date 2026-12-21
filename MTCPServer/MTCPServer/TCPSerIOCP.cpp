#include "pch.h"
#include "TCPSerIOCP.h"
#include "AcceptorSession.h"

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
	// 解析配置文件,没有则生成默认json
	json config_json{
		{"ip", "0.0.0.0"},
		{"port", 8080},
		{"maxConnections", 50000},
		{"iocp_worker_threads", 2 }
	};
	//读取配置文件config.json，设置服务器参数等
	std::ifstream configFile("config.json");
	if (!configFile.is_open()) {
		//根据默认的config_json生成配置文件config.json
		std::ofstream outFile("config.json");
		outFile << config_json.dump(4);
		outFile.close();
		return true;
	}
	//读取配置文件内容,解析json
	configFile >> config_json;
	//模拟解析到结果
	config_.ip_ = config_json["ip"];
	config_.port_ = config_json["port"];
	config_.maxConnections_ = config_json["maxConnections"];
	config_.iocp_worker_threads_ = config_json["iocp_worker_threads"];
	return true;
}

bool TCPSerIOCP::Init()
{
	if (!Configure()) {
		throw std::logic_error("Configure");
		return false;
	}
	//1 winsock库初始化
	if (!InitWinSock()) {
		throw std::logic_error("InitWinSock");
		return false;
	}
	//启动空的iocontext
	if (!ioctx_.Init(config_)) {
		std::string log{ "Failed to start IOContext" };
		throw std::logic_error("ioctx_.Init()");
		return false;
	}
	//创建监听器对象指针并初始化启动监听
	auto acceptorSession = std::make_shared<AcceptorSession>();
	auto socket_ptr = acceptorSession->GetSocketHandle().lock();
	auto* listen_socket = dynamic_cast<ListenSocket*>(socket_ptr.get());
	if (listen_socket) {
		listen_socket->SetPort(config_.port_);
		listen_socket->SetLocalAddrDesc(config_.ip_);
	}
	//新值覆盖旧值
	auto acceptor_session_id = Global::iocpSer->GetIOContext().AcquireSessionId();
	auto [it, inserted] = acceptorSessionMap_.insert_or_assign(acceptor_session_id, acceptorSession);
	//监听会话附着到ioctx;
	ioctx_.attachHandle((HANDLE)listen_socket->GetNativeSocket(), acceptorSession);
	return true;
}

bool TCPSerIOCP::Start()
{
	//1 开启所有接收器会话,最开始只有接收器会话对象,没有客户端会话对象,客户端会话对象由接收器创建
	for(auto & pair : acceptorSessionMap_) {
		auto *acceptor_session = dynamic_cast<AcceptorSession*>(pair.second.get());
		if (acceptor_session) {
			acceptor_session->Start();
		}
	}
	Global::g_logger.Write("所有接收器已启动");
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
