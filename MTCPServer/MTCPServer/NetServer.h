#pragma once
struct NetServer
{
	virtual ~NetServer() = default;//纯虚函数接口,停止服务器,释放资源等
	virtual bool Configure() = 0;//配置服务器参数,如监听地址和端口,线程池大小等
	virtual bool Init() = 0;//初始化各个对象,如接收器会话对象,流式套接字会话对象,完成端口对象,线程池对象等
	virtual bool Start() = 0;//启动后台任务,如完成处理线程,包处理线程,业务处理线程等,并且开始监听会话的启动
};

