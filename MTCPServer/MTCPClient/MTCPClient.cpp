// MTCPClient.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//
#include"stdafx.h"
#include <iostream>
#include "Connection.h"

int main()
{
    Connection conn;
    conn.GetConnection();
    std::string msg{ "{hello world}" };
    conn.SendLoop(msg.c_str(), msg.size());
    std::cout << "Hello World!\n";
}
