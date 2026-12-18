#pragma once
struct IAsyncIOSession
{
	virtual ~IAsyncIOSession() = default;
	virtual void OnIOCompleted(DWORD bytesTransferred, OVERLAPPED* ol, DWORD err) = 0;
};

