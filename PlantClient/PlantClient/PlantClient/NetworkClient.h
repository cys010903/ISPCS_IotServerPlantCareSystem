#pragma once
#include <afxstr.h>
#include <winsock2.h>

#pragma comment(lib,"ws2_32.lib")

class NetworkClient
{
private:
    SOCKET m_sock;

public:
    NetworkClient();
    ~NetworkClient();

    bool Connect(const CString& ip, int port);
    bool SendCommand(const CString& cmd, CString& response);
    void Close();
};