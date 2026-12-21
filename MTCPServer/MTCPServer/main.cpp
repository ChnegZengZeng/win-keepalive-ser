// MTCPServer.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//
#include "pch.h"
#include <iostream>
#include "IOContext.h"
#include "TCPSerIOCP.h"
//#include "TCPServer.h"
 
int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPWSTR    lpCmdLine,
	_In_ int       nCmdShow)
{

	Global::g_logger.Write("---------------------------------------------main-------------------------------------------------------------");

	Global::iocpSer = std::move(TCPSerIOCP::Create());
	
	Global::iocpSer->Init();
	Global::iocpSer->Start();
	while (true)
	{
		::Sleep(100 * 1000);
	}
}
