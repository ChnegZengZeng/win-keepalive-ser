#pragma once
//数据采集需要单独运行，没有杰助手也能采集，所以需要单独连接到核心端，收到核心端下发的客户下机通知就发送采集结果.其余时间本地轮询.
//需要核心端启用一个数据采集的服务,因为这个数据采集服务的心跳维护成本必须降到5分钟一次，
// 识别身份：连接时应该带上主机名称标识一个连接，核心端通过该连接标识通知客户上机下机通知，上机时开启采集任务，下机时发送采集结果。
// 杰助手改造：杰助手连接时应该带上主机名称标识一个连接，核心端通过该连接标识通知客户机上机下机，客户信息获取到后应该通知前端，然后显示桌面，杰助手窗口。
class Connection
{
	unsigned char READ_TIMEOUT = 2000;
	unsigned char WRITE_TIMEOUT = 500;
	const char* SERVER_IP = "127.0.0.1";
	const int SERVER_PORT = 8080;
	SOCKET curSocket = INVALID_SOCKET;
	std::atomic_bool connValid = false;
public:
	Connection();
	~Connection();
	void CloseConn();
	bool CreateNewConn();
	SOCKET GetConnection();
	bool IsValid()const;
	bool SendLoop(const char *data, uint32_t size);
};

