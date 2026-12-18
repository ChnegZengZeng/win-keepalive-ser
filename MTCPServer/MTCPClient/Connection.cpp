#include"stdafx.h"
#include "Connection.h"

Connection::Connection()
{
	{
		WSADATA wsd;
		if (WSAStartup(MAKEWORD(2, 2), &wsd) != 0)
		{
			throw std::runtime_error("WSAStartup()");
		}
		if (LOBYTE(wsd.wVersion) != 2 || HIBYTE(wsd.wVersion) != 2) {
			throw std::runtime_error("WinSock Version error");
		}
	}
}

Connection::~Connection()
{
	CloseConn();
}

void Connection::CloseConn()
{
	if (curSocket != INVALID_SOCKET) {
		::closesocket(curSocket);
		connValid = false;
	}
}

bool Connection::CreateNewConn()
{
	CloseConn();

	SOCKET sock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (sock == INVALID_SOCKET) {
		throw std::runtime_error("socket create err!");
		return false;
	}
	int timeout = WRITE_TIMEOUT;
	if (::setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, (char*)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
		throw std::runtime_error("setsockopt write err");
	}
	if (::setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
		throw std::runtime_error("setsockopt READ err");
	}
	sockaddr_in serAddr;
	serAddr.sin_family = AF_INET;
	serAddr.sin_port = htons(SERVER_PORT);
	inet_pton(AF_INET, SERVER_IP, &serAddr.sin_addr);
	if (::connect(sock, (sockaddr*)&serAddr, sizeof(serAddr)) == SOCKET_ERROR) {
		throw std::runtime_error("connect err");
	}
	curSocket = sock;
	connValid = true;
	std::cout << "连接成功\n";
	return true;
}

SOCKET Connection::GetConnection()
{
	if (!connValid || curSocket == INVALID_SOCKET) {
		if (!CreateNewConn()) {
			return INVALID_SOCKET;
		}
	}
	return curSocket;
}


bool Connection::IsValid() const
{
	return connValid && curSocket != INVALID_SOCKET;
}

bool Connection::SendLoop(const char *data, uint32_t size)
{
	do
	{
		if (size <= 0) { throw std::logic_error("data size exception"); }
		//发送前获取有效套接字
		if (INVALID_SOCKET == GetConnection()) { 
			std::cout << "套接字无效\n"; throw std::logic_error("conn invalid exception");
		};
		uint32_t sent = ::send(curSocket, data, size, 0);
		if (sent == SOCKET_ERROR) {
			int error = ::WSAGetLastError();
			if (error == WSAETIMEDOUT) { std::cout << "发送超时:" << WRITE_TIMEOUT << "ms" << std::endl; }
			else {
				CloseConn();
			}
		}
		else if(sent == size)
		{
			std::cout << "已发送" << std::endl;
		}
		::Sleep(10000);
	} while (true);

	return false;
}

