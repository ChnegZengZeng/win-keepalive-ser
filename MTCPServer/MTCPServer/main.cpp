// MTCPServer.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//
#include "pch.h"
#include <iostream>
#include "IOContext.h"
#include "TCPSerIOCP.h"
//#include "TCPServer.h"

int main()
{
	Global::iocpSer = std::move(TCPSerIOCP::Create());
	
	Global::iocpSer->Init();
	Global::iocpSer->Start();
	//TCPServer server;
	//server.Initialize();
	//server.Start();
	while (true)
	{
		::Sleep(100 * 1000);
	}
}
